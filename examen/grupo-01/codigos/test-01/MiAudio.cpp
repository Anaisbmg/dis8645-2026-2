#include "daisy_pod.h"
#include "daisysp.h"

using namespace daisy;
using namespace daisysp;

DaisyPod hw;
Oscillator osc;
Parameter param_freq;

// orden de ondas: 0 = cuadrada, 1 = triangular, 2 = sinusoidal, 3 = sierra
const uint8_t formas_onda[4] = {
    Oscillator::WAVE_POLYBLEP_SQUARE,
    Oscillator::WAVE_POLYBLEP_TRI,
    Oscillator::WAVE_SIN,
    Oscillator::WAVE_POLYBLEP_SAW
};

int indice_onda = 0;

void AudioCallback(AudioHandle::InputBuffer in,
                   AudioHandle::OutputBuffer out,
                   size_t size)
{
    hw.ProcessAllControls();

    // cambiar tipo de onda al presionar boton 1
    if(hw.button1.RisingEdge())
    {
        indice_onda = (indice_onda + 1) % 4;
        osc.SetWaveform(formas_onda[indice_onda]);
    }

    // leer potenciometro 1 (volumen 0.0 a 1.0) y potenciometro 2 (frecuencia logaritmica)
    float volumen = hw.knob1.Value();
    float frecuencia = param_freq.Process();

    osc.SetFreq(frecuencia);
    osc.SetAmp(volumen);

    // generar audio en ambos canales (estereo)
    for(size_t i = 0; i < size; i++)
    {
        float muestra = osc.Process();
        out[0][i] = muestra;
        out[1][i] = muestra;
    }
}

int main(void)
{
    // inicializar hardware y frecuencia de muestreo
    hw.Init();
    hw.SetAudioBlockSize(4);
    float sample_rate = hw.AudioSampleRate();

    // inicializar oscilador con la primera onda (cuadrada)
    osc.Init(sample_rate);
    osc.SetWaveform(formas_onda[indice_onda]);

    // configurar pot 2 entre 100 hz y 10000 hz con curva logaritmica
    param_freq.Init(hw.knob2, 100.0f, 10000.0f, Parameter::LOGARITHMIC);

    // iniciar lectura de controles y motor de audio
    hw.StartAdc();
    hw.StartAudio(AudioCallback);

    // actualizar color del led 1 segun la onda activa
    while(1)
    {
        switch(indice_onda)
        {
            case 0: // cuadrada -> verde
                hw.led1.Set(0.0f, 1.0f, 0.0f);
                break;
            case 1: // triangular -> rojo
                hw.led1.Set(1.0f, 0.0f, 0.0f);
                break;
            case 2: // sinusoidal -> azul
                hw.led1.Set(0.0f, 0.0f, 1.0f);
                break;
            case 3: // diente de sierra -> amarillo
                hw.led1.Set(1.0f, 1.0f, 0.0f);
                break;
        }
        hw.UpdateLeds();
    }
}