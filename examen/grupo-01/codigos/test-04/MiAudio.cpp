#include "daisy_pod.h"
#include "daisysp.h"
#include "fatfs.h"
#include "PantallaST7789.h"
#include <math.h>
#include <string.h>

using namespace daisy;
using namespace daisysp;

// ---------------------------------------------------------------------------
// controles del daisy pod
//   sw1 (button1)      -> grabar / detener grabacion. si hay un sonido sin
//                         guardar, primero lo guarda en la sd
//   sw2 (button2)      -> guarda el sonido en la sd con sus efectos. desde
//                         ahi ya no se puede editar
//   switch del encoder -> cambia el efecto a editar
//   giro del encoder   -> sube / baja el valor del efecto seleccionado
//   potenciometro 2    -> volumen
//   led 1              -> parpadea en rojo mientras graba
//   led 2              -> color del efecto seleccionado; el brillo indica
//                         su valor
//   pantalla st7789    -> grabacion, guardado y puntos que se mueven segun
//                         el efecto seleccionado
//     scl -> D8, sda -> D10, cs -> D7, dc -> D11, res -> D12
//     vcc y blk -> 3V3, gnd -> GND
// ---------------------------------------------------------------------------

DaisyPod hw;

// buffer de grabacion: 30 s mono en la sdram (aprox 5,8 MB)
#define SAMPLE_RATE_MAX 48000
#define SEGUNDOS_MAX 30
#define LARGO_MAX (SAMPLE_RATE_MAX * SEGUNDOS_MAX)
float DSY_SDRAM_BSS buffer_grabacion[LARGO_MAX];

volatile size_t largo_grabado = 0; // muestras grabadas
size_t limite_muestras = 0;        // 30 s segun la frecuencia de muestreo real
// posicion fraccionaria. es double porque un float pierde precision
// pasados unos 10 s y desafina la velocidad
double posicion_lectura = 0.0;

// que esta haciendo el programa
enum Modo
{
    MODO_OCUPADO = 0, // guardando o cargando: silencio, controles bloqueados
    MODO_CAPAS,       // suenan superpuestos los sonidos guardados
    MODO_GRABANDO,    // en silencio
    MODO_EDITANDO,    // suena solo el sonido nuevo, con sus efectos
};
volatile int modo = MODO_OCUPADO;

void CambiarModo(int nuevo)
{
    __DMB(); // lo escrito antes debe verse antes que el cambio de modo
    modo = nuevo;
}

// pedidos que el audio le hace al programa principal
enum Pedido
{
    PEDIDO_NINGUNO = 0,
    PEDIDO_GUARDAR,          // sw2
    PEDIDO_GUARDAR_Y_GRABAR, // sw1 con un sonido sin guardar
};
volatile int pedido = PEDIDO_NINGUNO;

enum Aviso
{
    AVISO_NINGUNO = 0,
    AVISO_SIN_SD,
    AVISO_ERROR_SD,
    AVISO_SD_LLENA,
    AVISO_MEMORIA,
    AVISO_VELOCIDAD,
};
const char* const texto_aviso[]
    = {"", "SIN SD", "ERROR SD", "SD LLENA", "MEMORIA LLENA", "VELOCIDAD 0"};
const uint32_t    AVISO_MS     = 1500;
volatile int      aviso        = AVISO_NINGUNO;
volatile uint32_t aviso_inicio = 0;

void MostrarAviso(int cual)
{
    aviso_inicio = System::GetNow();
    aviso        = cual;
}

// ---------------------------------------------------------------------------
// capas: los sonidos guardados, con sus efectos ya aplicados.
// 16 bits estereo, uno tras otro en la sdram (4 min 30 s en total)
// ---------------------------------------------------------------------------
#define CANALES 2
#define SEGUNDOS_CAPAS 270
#define CUADROS_CAPAS ((size_t)SAMPLE_RATE_MAX * SEGUNDOS_CAPAS)
#define SEGUNDOS_MAX_CAPA 60
#define MAX_CAPAS 64
int16_t DSY_SDRAM_BSS memoria_capas[CUADROS_CAPAS * CANALES];

// un cuadro = una muestra izquierda y una derecha
struct Capa
{
    size_t inicio; // en cuadros, dentro de memoria_capas
    size_t largo;  // en cuadros
};
Capa   capas[MAX_CAPAS];
int    num_capas      = 0;
size_t cuadros_usados = 0;
size_t largo_ciclo    = 0; // la capa mas larga
size_t posicion_ciclo = 0;

// agrega la capa escrita a partir de cuadros_usados
void AgregarCapa(size_t largo)
{
    capas[num_capas].inicio = cuadros_usados;
    capas[num_capas].largo  = largo;
    num_capas++;
    cuadros_usados += largo;
    if(largo > largo_ciclo)
        largo_ciclo = largo;
}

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
const int PASO_DETENIDO           = 20; // velocidad 0 %

float ValorEfecto(int efecto)
{
    return (float)pasos[efecto] / (float)pasos_max[efecto];
}

void RestaurarValoresBase()
{
    for(int e = 0; e < NUM_EFECTOS; e++)
        pasos[e] = pasos_base[e];
}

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
    return (float)(pasos[EFECTO_VELOCIDAD] - PASO_DETENIDO) / 20.0f;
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

// ---------------------------------------------------------------------------
// cadena de efectos. la usan el audio (al editar) y el guardado, asi el
// archivo queda igual a lo que se escucha
// ---------------------------------------------------------------------------
struct Parametros
{
    float velocidad, razon, crush, trem_valor, rev_mezcla;
};

Parametros PrepararEfectos()
{
    Parametros p;
    p.velocidad = CalcularVelocidad();
    p.razon     = CalcularRazonPitch();

    // bit crushing: 0 = limpio, 1 = muy sucio
    p.crush = ValorEfecto(EFECTO_BITCRUSH);
    bitcrusher.SetBitcrushFactor(p.crush * 0.85f);
    bitcrusher.SetDownsampleFactor(p.crush * 0.6f);

    // reverb: mezcla 0 a 80 % y cola cada vez mas larga
    float rev_valor = ValorEfecto(EFECTO_REVERB);
    p.rev_mezcla    = rev_valor * 0.8f;
    reverb.SetFeedback(0.6f + rev_valor * 0.37f);

    // tremolo: profundidad 0 a 100 % y velocidad de 2 a 12 hz
    p.trem_valor = ValorEfecto(EFECTO_TREMOLO);
    tremolo.SetDepth(p.trem_valor);
    tremolo.SetFreq(2.0f + p.trem_valor * 10.0f);
    return p;
}

// borra lo que quede del sonido anterior (cola de reverb, etc.).
// solo llamar en MODO_OCUPADO, cuando el audio no usa los efectos
void ReiniciarCadena()
{
    float sample_rate = hw.AudioSampleRate();
    bitcrusher.Init();
    reverb.Init(sample_rate);
    reverb.SetLpFreq(10000.0f);
    tremolo.Init(sample_rate);
    tremolo.SetWaveform(Oscillator::WAVE_SIN);
    memset(pitch_buffer, 0, sizeof(pitch_buffer));
    pitch_escritura = 0;
    pitch_fase      = 0.0f;
}

// lee la grabacion con interpolacion lineal y avanza segun la velocidad
float LeerGrabacion(float velocidad)
{
    size_t total = largo_grabado;
    size_t i0    = (size_t)posicion_lectura;
    if(i0 >= total)
        i0 = total - 1;
    size_t i1   = (i0 + 1) % total;
    float  frac = (float)(posicion_lectura - (double)i0);
    float  muestra
        = buffer_grabacion[i0]
          + (buffer_grabacion[i1] - buffer_grabacion[i0]) * frac;

    double largo = (double)total;
    posicion_lectura += (double)velocidad;
    while(posicion_lectura >= largo)
        posicion_lectura -= largo;
    while(posicion_lectura < 0.0)
        posicion_lectura += largo;
    return muestra;
}

void ProcesarEfectos(float muestra, const Parametros& p, float& izq, float& der)
{
    if(p.razon != 1.0f)
        muestra = ProcesarPitch(muestra, p.razon);
    if(p.crush > 0.0f)
        muestra = bitcrusher.Process(muestra);

    // el tremolo siempre procesa para que su oscilador no salte
    float con_tremolo = tremolo.Process(muestra);
    if(p.trem_valor > 0.0f)
        muestra = con_tremolo;

    // la reverb siempre procesa para que la cola no se corte
    float wet_l, wet_r;
    reverb.Process(muestra, muestra, &wet_l, &wet_r);
    izq = muestra * (1.0f - p.rev_mezcla) + wet_l * p.rev_mezcla;
    der = muestra * (1.0f - p.rev_mezcla) + wet_r * p.rev_mezcla;
}

// ---------------------------------------------------------------------------

// vuelven a sonar los sonidos guardados, desde el inicio del ciclo
void VolverACapas()
{
    largo_grabado  = 0;
    posicion_ciclo = 0;
    RestaurarValoresBase();
    CambiarModo(MODO_CAPAS);
}

void IniciarGrabacion()
{
    // el sonido nuevo empieza de cero y con los efectos en su valor base
    largo_grabado    = 0;
    posicion_lectura = 0.0;
    RestaurarValoresBase();
    CambiarModo(MODO_GRABANDO);
}

void DetenerGrabacion()
{
    posicion_lectura = 0.0;
    // grabaciones menores a 0,1 s se descartan
    if(largo_grabado < (size_t)(hw.AudioSampleRate() * 0.1f))
        VolverACapas();
    else
        CambiarModo(MODO_EDITANDO);
}

// el guardado es lento: se deja pedido y lo hace el programa principal
void PedirGuardado(int cual)
{
    if(pasos[EFECTO_VELOCIDAD] == PASO_DETENIDO)
    {
        // detenido (0 %): no hay nada que guardar
        MostrarAviso(AVISO_VELOCIDAD);
        return;
    }
    CambiarModo(MODO_OCUPADO);
    pedido = cual;
}

void LeerControles()
{
    hw.ProcessAllControls();

    // se leen siempre, para descartar lo que se mueva mientras esta ocupado
    bool sw1   = hw.button1.RisingEdge();
    bool sw2   = hw.button2.RisingEdge();
    bool click = hw.encoder.RisingEdge();
    int  giro  = hw.encoder.Increment();

    if(modo == MODO_OCUPADO)
        return;

    // switch del encoder: siguiente efecto
    if(click)
        efecto_actual = (efecto_actual + 1) % NUM_EFECTOS;

    // giro del encoder: modificar el efecto seleccionado.
    // bloqueado si no hay un sonido nuevo
    if(giro != 0 && modo != MODO_CAPAS)
    {
        int p = pasos[efecto_actual] + giro;
        if(p < 0)
            p = 0;
        if(p > pasos_max[efecto_actual])
            p = pasos_max[efecto_actual];
        pasos[efecto_actual] = p;
    }

    // sw1: grabar / detener
    if(sw1)
    {
        if(modo == MODO_GRABANDO)
            DetenerGrabacion();
        else if(modo == MODO_EDITANDO)
            PedirGuardado(PEDIDO_GUARDAR_Y_GRABAR);
        else
            IniciarGrabacion();
    }
    // sw2: guardar en la sd
    else if(sw2 && modo == MODO_EDITANDO)
    {
        PedirGuardado(PEDIDO_GUARDAR);
    }
}

void AudioCallback(AudioHandle::InputBuffer  in,
                   AudioHandle::OutputBuffer out,
                   size_t                    size)
{
    LeerControles();

    float      volumen = hw.knob2.Value();
    Parametros p       = {};
    if(modo == MODO_EDITANDO || modo == MODO_GRABANDO)
        p = PrepararEfectos();

    for(size_t i = 0; i < size; i++)
    {
        float izq = 0.0f, der = 0.0f;

        if(modo == MODO_GRABANDO)
        {
            // grabar la entrada (mezcla mono de ambos canales)
            buffer_grabacion[largo_grabado] = (in[0][i] + in[1][i]) * 0.5f;
            largo_grabado                   = largo_grabado + 1;
            if(largo_grabado >= limite_muestras)
                DetenerGrabacion(); // limite de 30 s
        }
        else if(modo == MODO_EDITANDO)
        {
            // sonido nuevo en bucle
            ProcesarEfectos(LeerGrabacion(p.velocidad), p, izq, der);
        }
        else if(modo == MODO_CAPAS && num_capas > 0)
        {
            // todas las capas parten juntas. las cortas suenan una vez y
            // esperan a que termine la mas larga
            for(int c = 0; c < num_capas; c++)
            {
                if(posicion_ciclo >= capas[c].largo)
                    continue;
                const int16_t* m
                    = &memoria_capas[(capas[c].inicio + posicion_ciclo)
                                     * CANALES];
                izq += (float)m[0];
                der += (float)m[1];
            }
            izq /= 32768.0f;
            der /= 32768.0f;
            posicion_ciclo++;
            if(posicion_ciclo >= largo_ciclo)
                posicion_ciclo = 0;
        }

        out[0][i] = izq * volumen;
        out[1][i] = der * volumen;
    }
}

void ActualizarLeds()
{
    // led 1: parpadeo rojo mientras graba (4 veces por segundo)
    if(modo == MODO_GRABANDO && (System::GetNow() / 125) % 2 == 0)
        hw.led1.Set(1.0f, 0.0f, 0.0f);
    else
        hw.led1.Set(0.0f, 0.0f, 0.0f);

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

// ---------------------------------------------------------------------------
// pantalla tft st7789 1.54" (240 x 240)
//   sin grabar -> grilla de puntos. cada efecto los mueve a su manera y
//                 la intensidad depende solo del efecto seleccionado
//   grabando   -> circulo rojo, cuenta regresiva y barra de tiempo restante
//   ocupado    -> GUARDANDO o CARGANDO con barra de avance
//   aviso      -> texto por 1,5 s
// ---------------------------------------------------------------------------
PantallaST7789 pantalla;
uint16_t DSY_SDRAM_BSS buffer_pantalla[PANTALLA_ANCHO * PANTALLA_ALTO];

const uint16_t COLOR_NEGRO  = Color565(0, 0, 0);
const uint16_t COLOR_BLANCO = Color565(255, 255, 255);
const uint16_t COLOR_ROJO   = Color565(255, 0, 0);
const uint16_t COLOR_GRIS   = Color565(60, 60, 60);

// mismos colores que el led 2
const uint16_t color_efecto[NUM_EFECTOS] = {
    Color565(255, 0, 0),   // velocidad
    Color565(0, 255, 0),   // pitch
    Color565(0, 0, 255),   // bitcrush
    Color565(255, 0, 255), // reverb
    Color565(255, 255, 0), // tremolo
};

#define PUNTOS_LADO 8
#define NUM_PUNTOS (PUNTOS_LADO * PUNTOS_LADO)
const int PUNTO_RADIO      = 4;
const int PUNTO_RADIO_MAX  = 8; // en el punto mas grande del tremolo
const int PUNTO_SEPARACION = 28;
const int PUNTO_MARGEN
    = (PANTALLA_ANCHO - (PUNTOS_LADO - 1) * PUNTO_SEPARACION) / 2;
const uint32_t CUADRO_MS = 33; // aprox 30 cuadros por segundo

struct Punto
{
    float casa_x, casa_y; // lugar en la grilla
    float x, y, radio;
    float salto_x, salto_y;        // desplazamiento actual del bitcrush
    int   dib_x, dib_y, dib_radio; // lo ultimo que se dibujo
};
Punto puntos[NUM_PUNTOS];

void IniciarPuntos()
{
    for(int i = 0; i < NUM_PUNTOS; i++)
    {
        Punto& p = puntos[i];
        p.casa_x = p.x = PUNTO_MARGEN + (i % PUNTOS_LADO) * PUNTO_SEPARACION;
        p.casa_y = p.y = PUNTO_MARGEN + (i / PUNTOS_LADO) * PUNTO_SEPARACION;
        p.radio        = PUNTO_RADIO;
        p.salto_x = p.salto_y = 0.0f;
        p.dib_x               = (int)(p.x + 0.5f);
        p.dib_y               = (int)(p.y + 0.5f);
        p.dib_radio           = PUNTO_RADIO;
    }
}

// azar entre -1 y 1
float Azar()
{
    static uint32_t s = 2463534242u;
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return (float)(s >> 8) / 8388608.0f - 1.0f;
}

// cuanto se aleja un efecto de su valor base: 0 = sin editar, 1 = extremo.
// en velocidad y pitch, subir o bajar cuenta igual
float EdicionEfecto(int efecto)
{
    int diferencia = pasos[efecto] - pasos_base[efecto];
    if(diferencia > 0)
        return (float)diferencia
               / (float)(pasos_max[efecto] - pasos_base[efecto]);
    if(diferencia < 0)
        return (float)-diferencia / (float)pasos_base[efecto];
    return 0.0f;
}

// da la vuelta por el otro borde, conservando la separacion de la grilla
float DarVuelta(float pos)
{
    const float periodo = PUNTOS_LADO * PUNTO_SEPARACION;
    const float minimo  = (PANTALLA_ANCHO - periodo) * 0.5f;
    while(pos >= minimo + periodo)
        pos -= periodo;
    while(pos < minimo)
        pos += periodo;
    return pos;
}

// mueve los puntos segun el efecto seleccionado. dt en segundos
void MoverPuntos(int efecto, float dt)
{
    static float fase        = 0.0f; // avance de las ondas, en radianes
    static float tiempo_paso = 0.0f; // para los tirones del bitcrush

    // 0 = sin editar, 1 = extremo. la raiz hace que los primeros cambios
    // ya se noten
    const float e = sqrtf(EdicionEfecto(efecto));

    bool  salta   = false;
    float celda   = 1.0f;
    float despl_x = 0.0f, despl_y = 0.0f;

    switch(efecto)
    {
        case EFECTO_VELOCIDAD:
            // avance proporcional a la velocidad. negativa = izquierda
            despl_x = CalcularVelocidad() * 120.0f * dt;
            break;
        case EFECTO_PITCH:
            // agudo sube, grave baja. la vibracion va de 2 a 10 hz
            despl_y = -(float)(pasos[EFECTO_PITCH] - pasos_base[EFECTO_PITCH])
                      / (float)pasos_base[EFECTO_PITCH] * 180.0f * dt;
            fase += TWOPI_F * (2.0f + 8.0f * e) * dt;
            break;
        case EFECTO_BITCRUSH:
            // saltos de 4 a 10 por segundo, en celdas de 8 a 32 pixeles
            celda = 8.0f + 24.0f * e;
            tiempo_paso += dt;
            if(tiempo_paso >= 0.25f - 0.15f * e)
            {
                tiempo_paso = 0.0f;
                salta       = true;
            }
            break;
        case EFECTO_REVERB: fase += TWOPI_F * (0.5f + 1.0f * e) * dt; break;
        case EFECTO_TREMOLO:
            // misma frecuencia que el tremolo del audio
            fase += TWOPI_F * (2.0f + 10.0f * ValorEfecto(EFECTO_TREMOLO)) * dt;
            break;
    }
    while(fase >= TWOPI_F)
        fase -= TWOPI_F;

    const float centro = PANTALLA_ANCHO * 0.5f;
    for(int i = 0; i < NUM_PUNTOS; i++)
    {
        Punto& p = puntos[i];

        // por defecto: volver a la grilla con el tamano normal
        float destino_x = p.casa_x, destino_y = p.casa_y;
        float destino_radio = PUNTO_RADIO;
        bool  libre_x = false, libre_y = false, directo = false;

        if(e > 0.0f)
        {
            switch(efecto)
            {
                case EFECTO_VELOCIDAD:
                    p.x     = DarVuelta(p.x + despl_x);
                    libre_x = true;
                    break;
                case EFECTO_PITCH:
                    p.y       = DarVuelta(p.y + despl_y);
                    libre_y   = true;
                    destino_x = p.casa_x + (2.0f + 6.0f * e) * sinf(fase + i);
                    break;
                case EFECTO_BITCRUSH:
                    if(salta)
                    {
                        p.salto_x = Azar() * 70.0f * e;
                        p.salto_y = Azar() * 70.0f * e;
                    }
                    destino_x = (floorf((p.casa_x + p.salto_x) / celda) + 0.5f)
                                * celda;
                    destino_y = (floorf((p.casa_y + p.salto_y) / celda) + 0.5f)
                                * celda;
                    directo = true;
                    break;
                case EFECTO_REVERB:
                {
                    // ondas que se alejan del centro
                    float dx     = p.casa_x - centro;
                    float dy     = p.casa_y - centro;
                    float radial = sqrtf(dx * dx + dy * dy);
                    float onda   = 18.0f * e * sinf(radial * 0.06f - fase);
                    destino_x += dx / radial * onda;
                    destino_y += dy / radial * onda;
                    break;
                }
                case EFECTO_TREMOLO:
                    destino_radio = PUNTO_RADIO * (1.0f + e * sinf(fase));
                    p.radio       = destino_radio;
                    break;
            }
        }

        float suave = directo ? 1.0f : 0.4f;
        if(!libre_x)
            p.x += (destino_x - p.x) * suave;
        if(!libre_y)
            p.y += (destino_y - p.y) * suave;
        p.radio += (destino_radio - p.radio) * 0.4f;

        // los puntos siempre quedan dentro de la pantalla
        p.x     = fclamp(p.x, PUNTO_RADIO, PANTALLA_ANCHO - 1 - PUNTO_RADIO);
        p.y     = fclamp(p.y, PUNTO_RADIO, PANTALLA_ALTO - 1 - PUNTO_RADIO);
        p.radio = fclamp(p.radio, 1.0f, PUNTO_RADIO_MAX);
    }
}

void DibujarPuntos(bool todo, float dt)
{
    static int efecto_dibujado = -1;
    int        efecto          = efecto_actual;
    bool       redibujar       = todo || efecto != efecto_dibujado;
    efecto_dibujado            = efecto;

    int previo_x[NUM_PUNTOS], previo_y[NUM_PUNTOS], previo_radio[NUM_PUNTOS];

    // 1) borrar los puntos anteriores del buffer y mover
    for(int i = 0; i < NUM_PUNTOS; i++)
    {
        const Punto& p  = puntos[i];
        previo_x[i]     = p.dib_x;
        previo_y[i]     = p.dib_y;
        previo_radio[i] = p.dib_radio;
        pantalla.Circulo(p.dib_x, p.dib_y, p.dib_radio, COLOR_NEGRO);
    }
    MoverPuntos(efecto, dt);

    // 2) dibujar todos en su lugar nuevo
    for(int i = 0; i < NUM_PUNTOS; i++)
    {
        Punto& p    = puntos[i];
        p.dib_x     = (int)(p.x + 0.5f);
        p.dib_y     = (int)(p.y + 0.5f);
        p.dib_radio = (int)(p.radio + 0.5f);
        pantalla.Circulo(p.dib_x, p.dib_y, p.dib_radio, color_efecto[efecto]);
    }

    if(todo)
    {
        pantalla.EnviarTodo();
        return;
    }

    // 3) enviar solo lo que cambio
    for(int i = 0; i < NUM_PUNTOS; i++)
    {
        const Punto& p = puntos[i];
        int          x = previo_x[i], y = previo_y[i], r = previo_radio[i];
        bool cambio = p.dib_x != x || p.dib_y != y || p.dib_radio != r;
        if(!cambio && !redibujar)
            continue;

        int x0 = DSY_MIN(x - r, p.dib_x - p.dib_radio);
        int y0 = DSY_MIN(y - r, p.dib_y - p.dib_radio);
        int x1 = DSY_MAX(x + r, p.dib_x + p.dib_radio);
        int y1 = DSY_MAX(y + r, p.dib_y + p.dib_radio);
        if(x1 - x0 <= 3 * PUNTO_RADIO_MAX && y1 - y0 <= 3 * PUNTO_RADIO_MAX)
        {
            // se movio poco: un solo rectangulo con lo viejo y lo nuevo
            pantalla.Enviar(x0, y0, x1 - x0 + 1, y1 - y0 + 1);
        }
        else
        {
            pantalla.Enviar(x - r, y - r, 2 * r + 1, 2 * r + 1);
            r = p.dib_radio;
            pantalla.Enviar(p.dib_x - r, p.dib_y - r, 2 * r + 1, 2 * r + 1);
        }
    }
}

void DibujarGrabacion(bool todo)
{
    static int  segundos_dibujados = -1;
    static int  barra_dibujada     = -1;
    static bool circulo_dibujado   = false;

    const int BARRA_X = 20, BARRA_Y = 205, BARRA_ANCHO = 200, BARRA_ALTO = 14;

    size_t grabadas = largo_grabado;
    if(grabadas > limite_muestras)
        grabadas = limite_muestras;
    float restante = (float)(limite_muestras - grabadas);
    int   segundos = (int)(restante / hw.AudioSampleRate() + 0.5f);
    int   barra    = (int)(BARRA_ANCHO * restante / (float)limite_muestras);
    bool  circulo  = (System::GetNow() / 500) % 2 == 0;

    if(todo)
    {
        pantalla.Limpiar();
        pantalla.Texto(70, 28, "GRABANDO", Font_16x26, 1, COLOR_BLANCO);
    }

    if(todo || circulo != circulo_dibujado)
    {
        pantalla.Circulo(44, 40, 12, circulo ? COLOR_ROJO : COLOR_NEGRO);
        if(!todo)
            pantalla.Enviar(32, 28, 25, 25);
        circulo_dibujado = circulo;
    }

    if(todo || segundos != segundos_dibujados)
    {
        char texto[3];
        texto[0] = '0' + segundos / 10;
        texto[1] = '0' + segundos % 10;
        texto[2] = 0;
        pantalla.Rectangulo(56, 80, 128, 104, COLOR_NEGRO);
        pantalla.Texto(56, 80, texto, Font_16x26, 4, COLOR_BLANCO);
        if(!todo)
            pantalla.Enviar(56, 80, 128, 104);
        segundos_dibujados = segundos;
    }

    if(todo || barra != barra_dibujada)
    {
        pantalla.Rectangulo(
            BARRA_X, BARRA_Y, BARRA_ANCHO, BARRA_ALTO, COLOR_GRIS);
        pantalla.Rectangulo(BARRA_X, BARRA_Y, barra, BARRA_ALTO, COLOR_ROJO);
        if(!todo)
            pantalla.Enviar(BARRA_X, BARRA_Y, BARRA_ANCHO, BARRA_ALTO);
        barra_dibujada = barra;
    }

    if(todo)
        pantalla.EnviarTodo();
}

void TextoCentrado(int y, const char* texto)
{
    int ancho = (int)strlen(texto) * Font_16x26.FontWidth;
    pantalla.Texto(
        (PANTALLA_ANCHO - ancho) / 2, y, texto, Font_16x26, 1, COLOR_BLANCO);
}

enum Vista
{
    VISTA_NINGUNA = 0,
    VISTA_PUNTOS,
    VISTA_GRABACION,
    VISTA_AVANCE,
    VISTA_AVISO,
};
int  vista_actual = VISTA_NINGUNA;
bool hay_pantalla = false;

void ServicioLeds();

void DibujarAviso(int cual)
{
    pantalla.Limpiar();
    TextoCentrado(107, texto_aviso[cual]);
    pantalla.EnviarTodo();
    vista_actual = VISTA_AVISO;
}

// se llama seguido mientras guarda o carga. avance: 0 a 1
void MostrarAvance(const char* texto, float avance)
{
    static int barra_dibujada = -1;
    ServicioLeds();
    if(!hay_pantalla)
        return;

    const int BARRA_X = 20, BARRA_Y = 140, BARRA_ANCHO = 200, BARRA_ALTO = 14;
    int       barra = (int)(BARRA_ANCHO * fclamp(avance, 0.0f, 1.0f));
    bool      todo  = vista_actual != VISTA_AVANCE;
    // de a 4 pixeles, para no demorar el guardado
    if(!todo && barra / 4 == barra_dibujada / 4)
        return;

    if(todo)
    {
        pantalla.Limpiar();
        TextoCentrado(90, texto);
    }
    pantalla.Rectangulo(BARRA_X, BARRA_Y, BARRA_ANCHO, BARRA_ALTO, COLOR_GRIS);
    pantalla.Rectangulo(BARRA_X, BARRA_Y, barra, BARRA_ALTO, COLOR_BLANCO);
    if(todo)
        pantalla.EnviarTodo();
    else
        pantalla.Enviar(BARRA_X, BARRA_Y, BARRA_ANCHO, BARRA_ALTO);
    barra_dibujada = barra;
    vista_actual   = VISTA_AVANCE;
}

void ActualizarPantalla()
{
    static uint32_t ultimo_cuadro  = 0;
    static int      aviso_dibujado = AVISO_NINGUNO;

    uint32_t ahora = System::GetNow();
    int      cual  = aviso;
    // resta con signo: el audio pudo fijar un aviso justo despues de "ahora"
    if(cual != AVISO_NINGUNO
       && (int32_t)(ahora - aviso_inicio) >= (int32_t)AVISO_MS)
    {
        aviso = AVISO_NINGUNO;
        cual  = AVISO_NINGUNO;
    }

    int vista = VISTA_PUNTOS;
    if(modo == MODO_GRABANDO)
        vista = VISTA_GRABACION;
    else if(cual != AVISO_NINGUNO)
        vista = VISTA_AVISO;

    bool todo = vista != vista_actual
                || (vista == VISTA_AVISO && cual != aviso_dibujado);
    if(!todo && ahora - ultimo_cuadro < CUADRO_MS)
        return;
    float dt      = fclamp((ahora - ultimo_cuadro) * 0.001f, 0.0f, 0.1f);
    ultimo_cuadro = ahora;
    vista_actual  = vista;

    if(vista == VISTA_GRABACION)
    {
        DibujarGrabacion(todo);
    }
    else if(vista == VISTA_AVISO)
    {
        aviso_dibujado = cual;
        if(todo)
            DibujarAviso(cual);
    }
    else
    {
        if(todo)
            pantalla.Limpiar();
        DibujarPuntos(todo, dt);
    }
}

// actualiza los leds cada 5 ms. tambien se llama mientras se envia la
// imagen, para que el brillo de los leds no se altere
void ServicioLeds()
{
    static uint32_t ultimo = 0;
    uint32_t        ahora  = System::GetNow();
    if(ahora - ultimo >= 5)
    {
        ultimo = ahora;
        ActualizarLeds();
    }
}

// ---------------------------------------------------------------------------
// memoria sd (fat32). cada sonido es un archivo wav: SON001.WAV, SON002.WAV...
// todo esto se ejecuta en el programa principal, en MODO_OCUPADO
// ---------------------------------------------------------------------------
#define NUM_MAX_ARCHIVO 999
#define TROZO_SD 16384
#define CABECERA_WAV 512 // los datos parten alineados a un sector

// alineados a 32 bytes y sin compartir lineas de cache con otras variables,
// porque la sd los lee y escribe directamente por dma
struct alignas(32) MemoriaSd
{
    uint8_t        trozo[TROZO_SD];
    FatFSInterface fatfs;
    alignas(32) FIL archivo;
};
MemoriaSd sd;

SdmmcHandler sdmmc;
FILINFO      info_archivo;
DIR          carpeta;
uint8_t      numero_usado[NUM_MAX_ARCHIVO + 1];
extern SD_HandleTypeDef hsd1; // definido en libDaisy (sdmmc.cpp)

// monta la tarjeta desde cero, asi se puede poner o cambiar sin reiniciar
int MontarSd()
{
    static bool enlazada = false;
    if(enlazada)
    {
        f_mount(nullptr, sd.fatfs.GetSDPath(), 0);
        sd.fatfs.DeInit();
    }
    if(hsd1.State != HAL_SD_STATE_RESET)
        HAL_SD_DeInit(&hsd1);

    SdmmcHandler::Config cfg;
    cfg.Defaults();
    cfg.speed = SdmmcHandler::Speed::STANDARD;
    sdmmc.Init(cfg);
    sd.fatfs.Init(FatFSInterface::Config::MEDIA_SD);
    enlazada = true;

    FRESULT r = f_mount(&sd.fatfs.GetSDFileSystem(), sd.fatfs.GetSDPath(), 1);
    if(r == FR_OK)
        return AVISO_NINGUNO;
    // FR_NO_FILESYSTEM: hay tarjeta, pero no esta en fat32
    return r == FR_NO_FILESYSTEM ? AVISO_ERROR_SD : AVISO_SIN_SD;
}

char Mayuscula(char c)
{
    return (c >= 'a' && c <= 'z') ? c - 32 : c;
}

// "SON007.WAV" -> 7. devuelve 0 si el nombre es de otro archivo
int NumeroDeArchivo(const char* nombre)
{
    const char* molde = "SON###.WAV";
    int         n     = 0;
    if(strlen(nombre) != strlen(molde))
        return 0;
    for(int i = 0; molde[i]; i++)
    {
        char c = Mayuscula(nombre[i]);
        if(molde[i] == '#')
        {
            if(c < '0' || c > '9')
                return 0;
            n = n * 10 + (c - '0');
        }
        else if(c != molde[i])
            return 0;
    }
    return n;
}

void NombreDeArchivo(int n, char* nombre)
{
    strcpy(nombre, "SON000.WAV");
    nombre[3] = '0' + n / 100;
    nombre[4] = '0' + (n / 10) % 10;
    nombre[5] = '0' + n % 10;
}

// marca que numeros existen en la tarjeta
bool BuscarArchivos(int& mayor)
{
    mayor = 0;
    memset(numero_usado, 0, sizeof(numero_usado));
    if(f_opendir(&carpeta, sd.fatfs.GetSDPath()) != FR_OK)
        return false;
    while(true)
    {
        if(f_readdir(&carpeta, &info_archivo) != FR_OK)
        {
            f_closedir(&carpeta);
            return false;
        }
        if(info_archivo.fname[0] == 0)
            break;
        int n = NumeroDeArchivo(info_archivo.fname);
        if(n > 0)
        {
            // una carpeta con ese nombre ocupa el numero, pero no se carga
            numero_usado[n] = (info_archivo.fattrib & AM_DIR) ? 0 : 1;
            mayor           = DSY_MAX(mayor, n);
        }
    }
    f_closedir(&carpeta);
    return true;
}

void Poner32(uint8_t* destino, uint32_t valor)
{
    memcpy(destino, &valor, 4);
}

void Poner16(uint8_t* destino, uint16_t valor)
{
    memcpy(destino, &valor, 2);
}

uint32_t Sacar32(const uint8_t* origen)
{
    uint32_t valor;
    memcpy(&valor, origen, 4);
    return valor;
}

uint16_t Sacar16(const uint8_t* origen)
{
    uint16_t valor;
    memcpy(&valor, origen, 2);
    return valor;
}

uint32_t FrecuenciaWav()
{
    return (uint32_t)(hw.AudioSampleRate() + 0.5f);
}

void CabeceraWav(uint8_t* c, uint32_t bytes)
{
    memset(c, 0, CABECERA_WAV);
    memcpy(c, "RIFF", 4);
    Poner32(c + 4, CABECERA_WAV - 8 + bytes);
    memcpy(c + 8, "WAVEfmt ", 8);
    Poner32(c + 16, 16);
    Poner16(c + 20, 1); // pcm
    Poner16(c + 22, CANALES);
    Poner32(c + 24, FrecuenciaWav());
    Poner32(c + 28, FrecuenciaWav() * CANALES * 2);
    Poner16(c + 32, CANALES * 2);
    Poner16(c + 34, 16);
    // relleno para que los datos partan en el byte 512
    memcpy(c + 36, "JUNK", 4);
    Poner32(c + 40, CABECERA_WAV - 44 - 8);
    memcpy(c + CABECERA_WAV - 8, "data", 4);
    Poner32(c + CABECERA_WAV - 4, bytes);
}

// aplica los efectos a una vuelta completa de la grabacion y la deja al final
// de memoria_capas. devuelve cuantos cuadros ocupa, 0 si no caben
size_t AplicarEfectos()
{
    const float  sample_rate = hw.AudioSampleRate();
    const size_t libres      = CUADROS_CAPAS - cuadros_usados;
    const size_t maximo      = (size_t)(sample_rate * SEGUNDOS_MAX_CAPA);

    ReiniciarCadena();
    const Parametros p = PrepararEfectos();

    // una vuelta: la grabacion completa a la velocidad elegida
    size_t vuelta = (size_t)ceilf((float)largo_grabado / fabsf(p.velocidad));
    if(vuelta > maximo)
        vuelta = maximo;
    if(num_capas >= MAX_CAPAS || vuelta > libres)
        return 0;

    posicion_lectura = p.velocidad < 0.0f ? (double)largo_grabado - 1.0 : 0.0;

    // la cola existe si hay reverb, o por el retardo del pitch. termina
    // cuando pasa 0,1 s bajo -70 db
    const bool   con_cola = p.rev_mezcla > 0.0f || p.razon != 1.0f;
    const float  umbral   = 0.0003f;
    const size_t silencio = (size_t)(sample_rate * 0.1f);
    const size_t tope     = con_cola ? maximo : vuelta;

    int16_t* destino = &memoria_capas[cuadros_usados * CANALES];
    size_t   n = 0, callados = 0;
    while(n < tope)
    {
        if(n >= libres)
            return 0; // la cola no cabe
        float muestra = n < vuelta ? LeerGrabacion(p.velocidad) : 0.0f;
        float izq, der;
        ProcesarEfectos(muestra, p, izq, der);
        int16_t* d = &destino[n * CANALES];
        d[0]       = (int16_t)(fclamp(izq, -1.0f, 1.0f) * 32767.0f);
        d[1]       = (int16_t)(fclamp(der, -1.0f, 1.0f) * 32767.0f);
        n++;

        if(n > vuelta)
        {
            if(fabsf(izq) < umbral && fabsf(der) < umbral)
                callados++;
            else
                callados = 0;
            if(callados >= silencio)
            {
                n -= callados;
                break;
            }
        }
        // la primera mitad de la barra es el calculo, la segunda la escritura
        if(n % 2048 == 0)
            MostrarAvance(
                "GUARDANDO",
                0.5f * fclamp((float)n / (float)vuelta, 0.0f, 1.0f));
    }
    return n;
}

int EscribirWav(size_t cuadros)
{
    int mayor;
    if(!BuscarArchivos(mayor))
        return AVISO_ERROR_SD;
    if(mayor >= NUM_MAX_ARCHIVO)
        return AVISO_SD_LLENA;

    char nombre[16];
    NombreDeArchivo(mayor + 1, nombre);
    FRESULT r = f_open(&sd.archivo, nombre, FA_WRITE | FA_CREATE_NEW);
    if(r == FR_DENIED)
        return AVISO_SD_LLENA;
    if(r != FR_OK)
        return AVISO_ERROR_SD;

    const uint8_t* datos
        = (const uint8_t*)&memoria_capas[cuadros_usados * CANALES];
    const size_t total     = cuadros * CANALES * sizeof(int16_t);
    int          resultado = AVISO_NINGUNO;

    UINT escritos = 0;
    CabeceraWav(sd.trozo, total);
    r = f_write(&sd.archivo, sd.trozo, CABECERA_WAV, &escritos);
    if(r != FR_OK)
        resultado = AVISO_ERROR_SD;
    else if(escritos < CABECERA_WAV)
        resultado = AVISO_SD_LLENA;

    for(size_t i = 0; i < total && resultado == AVISO_NINGUNO; i += TROZO_SD)
    {
        UINT n = total - i < TROZO_SD ? total - i : TROZO_SD;
        memcpy(sd.trozo, datos + i, n);
        r = f_write(&sd.archivo, sd.trozo, n, &escritos);
        if(r != FR_OK)
            resultado = AVISO_ERROR_SD;
        else if(escritos < n)
            resultado = AVISO_SD_LLENA;
        MostrarAvance("GUARDANDO", 0.5f + 0.5f * (float)(i + n) / (float)total);
    }

    if(f_close(&sd.archivo) != FR_OK && resultado == AVISO_NINGUNO)
        resultado = AVISO_ERROR_SD;
    if(resultado != AVISO_NINGUNO)
        f_unlink(nombre); // no dejar archivos a medias
    return resultado;
}

// guarda el sonido en edicion y lo suma a las capas
int GuardarSonido()
{
    MostrarAvance("GUARDANDO", 0.0f);
    int resultado = MontarSd();
    if(resultado != AVISO_NINGUNO)
        return resultado;

    size_t cuadros = AplicarEfectos();
    if(cuadros == 0)
        return AVISO_MEMORIA;

    resultado = EscribirWav(cuadros);
    if(resultado == AVISO_NINGUNO)
        AgregarCapa(cuadros);
    return resultado;
}

// carga un archivo como capa. los que no sean wav pcm de 16 bits estereo a la
// frecuencia del daisy se ignoran
int CargarWav(int numero)
{
    char nombre[16];
    NombreDeArchivo(numero, nombre);
    if(f_open(&sd.archivo, nombre, FA_READ) != FR_OK)
        return AVISO_ERROR_SD;

    // buscar los bloques "fmt " y "data"
    uint8_t* c          = sd.trozo;
    UINT     leidos     = 0;
    uint32_t bytes      = 0;
    bool     formato_ok = false;
    bool     ok         = f_read(&sd.archivo, c, 12, &leidos) == FR_OK
              && leidos == 12 && memcmp(c, "RIFF", 4) == 0
              && memcmp(c + 8, "WAVE", 4) == 0;
    while(ok)
    {
        ok = f_read(&sd.archivo, c, 8, &leidos) == FR_OK && leidos == 8;
        if(!ok)
            break;
        uint32_t largo = Sacar32(c + 4);
        uint32_t aqui  = f_tell(&sd.archivo);
        uint32_t resto = f_size(&sd.archivo) - aqui;
        if(memcmp(c, "data", 4) == 0)
        {
            bytes = largo < resto ? largo : resto;
            break;
        }
        if(memcmp(c, "fmt ", 4) == 0)
        {
            ok = largo >= 16 && f_read(&sd.archivo, c, 16, &leidos) == FR_OK
                 && leidos == 16;
            formato_ok = ok && Sacar16(c) == 1 && Sacar16(c + 2) == CANALES
                         && Sacar32(c + 4) == FrecuenciaWav()
                         && Sacar16(c + 14) == 16;
        }
        // los bloques ocupan siempre una cantidad par de bytes
        ok = ok && largo < resto
             && f_lseek(&sd.archivo, aqui + largo + (largo & 1)) == FR_OK;
    }

    size_t cuadros = bytes / (CANALES * sizeof(int16_t));
    if(!ok || !formato_ok || cuadros == 0)
    {
        f_close(&sd.archivo);
        return AVISO_NINGUNO; // no es un sonido valido
    }
    if(num_capas >= MAX_CAPAS || cuadros > CUADROS_CAPAS - cuadros_usados)
    {
        f_close(&sd.archivo);
        return AVISO_MEMORIA;
    }

    uint8_t*     destino = (uint8_t*)&memoria_capas[cuadros_usados * CANALES];
    const size_t total   = cuadros * CANALES * sizeof(int16_t);
    int          resultado = AVISO_NINGUNO;
    for(size_t i = 0; i < total && resultado == AVISO_NINGUNO; i += TROZO_SD)
    {
        UINT n = total - i < TROZO_SD ? total - i : TROZO_SD;
        if(f_read(&sd.archivo, sd.trozo, n, &leidos) != FR_OK || leidos != n)
            resultado = AVISO_ERROR_SD;
        else
            memcpy(destino + i, sd.trozo, n);
        ServicioLeds();
    }
    f_close(&sd.archivo);
    if(resultado == AVISO_NINGUNO)
        AgregarCapa(cuadros);
    return resultado;
}

// al encender: carga todos los sonidos que haya en la tarjeta
void CargarSonidos()
{
    MostrarAvance("CARGANDO", 0.0f);
    int resultado = MontarSd();
    if(resultado == AVISO_NINGUNO)
    {
        int mayor;
        if(!BuscarArchivos(mayor))
            resultado = AVISO_ERROR_SD;
        for(int n = 1; resultado != AVISO_ERROR_SD && n <= mayor; n++)
        {
            if(!numero_usado[n])
                continue;
            int r = CargarWav(n);
            if(r != AVISO_NINGUNO)
                resultado = r;
            MostrarAvance("CARGANDO", (float)n / (float)mayor);
        }
    }
    if(resultado != AVISO_NINGUNO)
        MostrarAviso(resultado);
    VolverACapas();
}

// hace lo que pidieron sw1 o sw2
void AtenderPedido()
{
    int cual = pedido;
    if(cual == PEDIDO_NINGUNO)
        return;
    pedido = PEDIDO_NINGUNO;
    aviso  = AVISO_NINGUNO;

    int resultado = GuardarSonido();
    ReiniciarCadena();
    if(resultado != AVISO_NINGUNO)
        MostrarAviso(resultado);

    if(resultado == AVISO_NINGUNO && cual == PEDIDO_GUARDAR)
    {
        VolverACapas();
    }
    else if(cual == PEDIDO_GUARDAR_Y_GRABAR && resultado != AVISO_MEMORIA)
    {
        // si fallo la sd se graba igual y el sonido sin guardar se pierde.
        // antes se espera para que se alcance a leer el aviso
        if(resultado != AVISO_NINGUNO)
        {
            if(hay_pantalla)
                DibujarAviso(resultado);
            while(System::GetNow() - aviso_inicio < AVISO_MS)
                ServicioLeds();
            aviso = AVISO_NINGUNO;
        }
        IniciarGrabacion();
    }
    else
    {
        // no se pudo guardar: se conserva el sonido y su edicion
        posicion_lectura = 0.0;
        CambiarModo(MODO_EDITANDO);
    }
}

int main(void)
{
    hw.Init();
    hw.SetAudioBlockSize(4);
    float sample_rate = hw.AudioSampleRate();

    limite_muestras = (size_t)(sample_rate * SEGUNDOS_MAX);
    if(limite_muestras > LARGO_MAX)
        limite_muestras = LARGO_MAX;

    ReiniciarCadena();

    hw.StartAdc();
    hw.StartAudio(AudioCallback);

    // pantalla: si falla la configuracion, el audio funciona igual
    IniciarPuntos();
    hay_pantalla = pantalla.Init(seed::D8,  // scl
                                 seed::D10, // sda
                                 seed::D7,  // cs
                                 seed::D11, // dc
                                 seed::D12, // res
                                 buffer_pantalla,
                                 ServicioLeds);

    CargarSonidos();

    while(1)
    {
        ServicioLeds();
        AtenderPedido();
        if(hay_pantalla)
            ActualizarPantalla();
        System::Delay(1);
    }
}
