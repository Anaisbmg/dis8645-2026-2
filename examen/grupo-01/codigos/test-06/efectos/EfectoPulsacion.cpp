#include "EfectoPulsacion.h"

EfectoPulsacion::EfectoPulsacion() : Efecto("Pulsacion") {}

void EfectoPulsacion::Preparar()
{
    tremolo.Init(sampleRate);
    // onda seno para que el volumen suba y baje suave, sin saltos
    tremolo.SetWaveform(daisysp::Oscillator::WAVE_SIN);
}

void EfectoPulsacion::Actualizar()
{
    // logaritmico para tener mas control en las oscilaciones lentas
    tremolo.SetFreq(MapaLog(parametro1, 0.5f, 15.0f));
    tremolo.SetDepth(parametro2);
}

float EfectoPulsacion::Modificar(float muestra)
{
    return tremolo.Process(muestra);
}
