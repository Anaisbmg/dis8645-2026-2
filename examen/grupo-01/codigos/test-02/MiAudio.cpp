#include "daisy_pod.h"
#include "daisysp.h"
#include <math.h>

using namespace daisy;
using namespace daisysp;

// ---------------------------------------------------------------------------
// controles del daisy pod
//   sw1 (button1)      -> grabar / detener grabacion (borra el audio anterior)
//   sw2 (button2)      -> restaura todos los efectos a sus valores base
//   switch del encoder -> cambia el efecto a editar
//   giro del encoder   -> sube / baja el valor del efecto seleccionado
//   potenciometro 2    -> volumen
//   led 1              -> parpadea en rojo mientras graba
//   led 2              -> color del efecto seleccionado; el brillo indica
//                         su valor. destella blanco al restaurar
// ---------------------------------------------------------------------------

DaisyPod hw;

// buffer de grabacion: 30 s mono en la sdram (aprox 5,8 MB)
#define SAMPLE_RATE_MAX 48000
#define SEGUNDOS_MAX 30
#define LARGO_MAX (SAMPLE_RATE_MAX * SEGUNDOS_MAX)
float DSY_SDRAM_BSS buffer_grabacion[LARGO_MAX];

size_t largo_grabado   = 0;     // muestras grabadas
size_t limite_muestras = 0;     // 30 s segun la frecuencia de muestreo real
bool   grabando        = false;
float  posicion_lectura = 0.0f; // posicion fraccionaria (permite velocidad negativa)

// ---------------------------------------------------------------------------
// efectos
// ---------------------------------------------------------------------------
enum Efecto
{
    EFECTO_VELOCIDAD = 0, // led rojo
    EFECTO_PITCH,         // led verde
    EFECTO_BITCRUSH,      // led azul
    EFECTO_REVERB,        // led morado
    EFECTO_TREMOLO,       // led amarillo
    NUM_EFECTOS
};

int efecto_actual = EFECTO_VELOCIDAD;

// cada efecto se edita en pasos enteros con el encoder (1 clic = 1 paso).
// el valor normalizado es pasos / pasos_max (0.0 a 1.0)
//   velocidad: 60 pasos de 5 %  (-100 % a 200 %), base 40 = 100 %
//   pitch:     92 pasos de 1 semitono (100 a 20.000 hz), base 46 = sin cambio
//   bitcrush, reverb, tremolo: 50 pasos, base 0 = sin efecto
const int pasos_max[NUM_EFECTOS]  = {60, 92, 50, 50, 50};
const int pasos_base[NUM_EFECTOS] = {40, 46, 0, 0, 0};
int       pasos[NUM_EFECTOS]      = {40, 46, 0, 0, 0};

float ValorEfecto(int efecto)
{
    return (float)pasos[efecto] / (float)pasos_max[efecto];
}

void RestaurarValoresBase()
{
    for(int e = 0; e < NUM_EFECTOS; e++)
        pasos[e] = pasos_base[e];
}

uint32_t tiempo_restaurado = 0; // para el destello del led 2

Decimator bitcrusher;
ReverbSc  reverb;
Tremolo   tremolo;

// ---------------------------------------------------------------------------
// pitch shifter propio (dos lecturas con crossfade sobre una linea de delay)
// permite razones grandes, necesarias para el rango 100 a 20.000 hz
// ---------------------------------------------------------------------------
#define PITCH_BUFFER 4096
float pitch_buffer[PITCH_BUFFER];
size_t pitch_escritura = 0;
float  pitch_fase      = 0.0f;
const float PITCH_VENTANA = 2048.0f; // ~43 ms a 48 khz

float LeerPitchBuffer(float retardo)
{
    float pos = (float)pitch_escritura - retardo;
    while(pos < 0.0f)
        pos += PITCH_BUFFER;
    size_t i0   = (size_t)pos;
    float  frac = pos - (float)i0;
    size_t i1   = (i0 + 1) % PITCH_BUFFER;
    i0 %= PITCH_BUFFER;
    return pitch_buffer[i0] + (pitch_buffer[i1] - pitch_buffer[i0]) * frac;
}

float ProcesarPitch(float entrada, float razon)
{
    pitch_buffer[pitch_escritura] = entrada;

    // la fase avanza segun cuanto se desplaza la altura
    pitch_fase += (1.0f - razon) / PITCH_VENTANA;
    pitch_fase -= floorf(pitch_fase);

    float fase_b = pitch_fase + 0.5f;
    fase_b -= floorf(fase_b);

    float a = LeerPitchBuffer(pitch_fase * PITCH_VENTANA + 1.0f);
    float b = LeerPitchBuffer(fase_b * PITCH_VENTANA + 1.0f);

    // ventanas seno para el crossfade (suman potencia constante)
    float ga = sinf(PI_F * pitch_fase);
    float gb = sinf(PI_F * fase_b);

    pitch_escritura = (pitch_escritura + 1) % PITCH_BUFFER;
    return a * ga + b * gb;
}

// ---------------------------------------------------------------------------
// conversion de los pasos de cada efecto a su parametro
// ---------------------------------------------------------------------------

// velocidad: -100 % a 200 %, 0 = detenido (paso 20), 100 % = paso 40
float CalcularVelocidad()
{
    return -1.0f + 3.0f * ValorEfecto(EFECTO_VELOCIDAD);
}

// pitch: 100 hz a 20.000 hz, un semitono por paso.
// la referencia (sin cambio) es el centro geometrico del rango (~1414 hz),
// la razon de transposicion es frecuencia / referencia
const float PITCH_MIN = 100.0f;
const float PITCH_MAX = 20000.0f;
float CalcularRazonPitch()
{
    int semitonos = pasos[EFECTO_PITCH] - pasos_base[EFECTO_PITCH];
    if(semitonos == 0)
        return 1.0f;
    float referencia = sqrtf(PITCH_MIN * PITCH_MAX);
    float frecuencia = referencia * powf(2.0f, semitonos / 12.0f);
    frecuencia       = fclamp(frecuencia, PITCH_MIN, PITCH_MAX);
    return frecuencia / referencia;
}

// ---------------------------------------------------------------------------

void IniciarGrabacion()
{
    // borrar el audio anterior y empezar de cero
    largo_grabado    = 0;
    posicion_lectura = 0.0f;
    grabando         = true;
}

void DetenerGrabacion()
{
    grabando = false;
    // grabaciones menores a 0,1 s se descartan
    if(largo_grabado < (size_t)(hw.AudioSampleRate() * 0.1f))
        largo_grabado = 0;
    posicion_lectura = 0.0f;
}

void LeerControles()
{
    hw.ProcessAllControls();

    // sw1: grabar / detener
    if(hw.button1.RisingEdge())
    {
        if(grabando)
            DetenerGrabacion();
        else
            IniciarGrabacion();
    }

    // sw2: restaurar valores base
    if(hw.button2.RisingEdge())
    {
        RestaurarValoresBase();
        tiempo_restaurado = System::GetNow();
    }

    // switch del encoder: siguiente efecto
    if(hw.encoder.RisingEdge())
        efecto_actual = (efecto_actual + 1) % NUM_EFECTOS;

    // giro del encoder: modificar el efecto seleccionado
    int giro = hw.encoder.Increment();
    if(giro != 0)
    {
        int p = pasos[efecto_actual] + giro;
        if(p < 0)
            p = 0;
        if(p > pasos_max[efecto_actual])
            p = pasos_max[efecto_actual];
        pasos[efecto_actual] = p;
    }
}

void AudioCallback(AudioHandle::InputBuffer  in,
                   AudioHandle::OutputBuffer out,
                   size_t                    size)
{
    LeerControles();

    float volumen   = hw.knob2.Value();
    float velocidad = CalcularVelocidad();
    float razon     = CalcularRazonPitch();

    // bit crushing: 0 = limpio, 1 = muy sucio
    float crush = ValorEfecto(EFECTO_BITCRUSH);
    bitcrusher.SetBitcrushFactor(crush * 0.85f);
    bitcrusher.SetDownsampleFactor(crush * 0.6f);

    // reverb: mezcla 0 a 80 % y cola cada vez mas larga
    float rev_valor  = ValorEfecto(EFECTO_REVERB);
    float rev_mezcla = rev_valor * 0.8f;
    reverb.SetFeedback(0.6f + rev_valor * 0.37f);

    // tremolo: profundidad 0 a 100 % y velocidad de 2 a 12 hz
    float trem_valor = ValorEfecto(EFECTO_TREMOLO);
    tremolo.SetDepth(trem_valor);
    tremolo.SetFreq(2.0f + trem_valor * 10.0f);

    for(size_t i = 0; i < size; i++)
    {
        float muestra = 0.0f;

        if(grabando)
        {
            // grabar la entrada (mezcla mono de ambos canales)
            buffer_grabacion[largo_grabado++] = (in[0][i] + in[1][i]) * 0.5f;
            if(largo_grabado >= limite_muestras)
                DetenerGrabacion(); // limite de 30 s
        }
        else if(largo_grabado > 0)
        {
            // reproduccion en bucle con interpolacion lineal
            float  largo = (float)largo_grabado;
            size_t i0    = (size_t)posicion_lectura;
            size_t i1    = (i0 + 1) % largo_grabado;
            float  frac  = posicion_lectura - (float)i0;
            muestra = buffer_grabacion[i0]
                      + (buffer_grabacion[i1] - buffer_grabacion[i0]) * frac;

            posicion_lectura += velocidad;
            while(posicion_lectura >= largo)
                posicion_lectura -= largo;
            while(posicion_lectura < 0.0f)
                posicion_lectura += largo;

            // cadena de efectos
            if(razon != 1.0f)
                muestra = ProcesarPitch(muestra, razon);
            if(crush > 0.0f)
                muestra = bitcrusher.Process(muestra);
        }

        // el tremolo siempre procesa para que su oscilador no salte
        float con_tremolo = tremolo.Process(muestra);
        if(trem_valor > 0.0f)
            muestra = con_tremolo;

        // la reverb siempre procesa para que la cola no se corte
        float wet_l, wet_r;
        reverb.Process(muestra, muestra, &wet_l, &wet_r);
        float sal_l = muestra * (1.0f - rev_mezcla) + wet_l * rev_mezcla;
        float sal_r = muestra * (1.0f - rev_mezcla) + wet_r * rev_mezcla;

        out[0][i] = sal_l * volumen;
        out[1][i] = sal_r * volumen;
    }
}

void ActualizarLeds()
{
    // led 1: parpadeo rojo mientras graba (4 veces por segundo)
    if(grabando && (System::GetNow() / 125) % 2 == 0)
        hw.led1.Set(1.0f, 0.0f, 0.0f);
    else
        hw.led1.Set(0.0f, 0.0f, 0.0f);

    // led 2: destello blanco por 300 ms al restaurar con sw2
    if(System::GetNow() - tiempo_restaurado < 300 && tiempo_restaurado != 0)
    {
        hw.led2.Set(1.0f, 1.0f, 1.0f);
        hw.UpdateLeds();
        return;
    }

    // led 2: color del efecto seleccionado, brillo segun su valor
    // (minimo 15 % para que siempre se vea el color)
    float b = 0.15f + 0.85f * ValorEfecto(efecto_actual);
    switch(efecto_actual)
    {
        case EFECTO_VELOCIDAD: hw.led2.Set(b, 0.0f, 0.0f); break; // rojo
        case EFECTO_PITCH: hw.led2.Set(0.0f, b, 0.0f); break;     // verde
        case EFECTO_BITCRUSH: hw.led2.Set(0.0f, 0.0f, b); break;  // azul
        case EFECTO_REVERB: hw.led2.Set(b, 0.0f, b); break;       // morado
        case EFECTO_TREMOLO: hw.led2.Set(b, b, 0.0f); break;      // amarillo
    }
    hw.UpdateLeds();
}

int main(void)
{
    hw.Init();
    hw.SetAudioBlockSize(4);
    float sample_rate = hw.AudioSampleRate();

    limite_muestras = (size_t)(sample_rate * SEGUNDOS_MAX);
    if(limite_muestras > LARGO_MAX)
        limite_muestras = LARGO_MAX;

    bitcrusher.Init();
    reverb.Init(sample_rate);
    reverb.SetLpFreq(10000.0f);
    tremolo.Init(sample_rate);
    tremolo.SetWaveform(Oscillator::WAVE_SIN);

    hw.StartAdc();
    hw.StartAudio(AudioCallback);

    while(1)
    {
        ActualizarLeds();
        System::Delay(5);
    }
}
