#include "EfectoRoboto.h"

EfectoRoboto::EfectoRoboto() : Efecto("Roboto") {}

void EfectoRoboto::Preparar()
{
    onda.Init(sampleRate);
    onda.SetWaveform(daisysp::Oscillator::WAVE_SIN);
    onda.SetAmp(1.0f);
}

void EfectoRoboto::Actualizar()
{
    // bajo 20 hz se escucha como un tremolo y no como un sonido metalico
    onda.SetFreq(MapaLog(parametro1, 20.0f, 2000.0f));
}

float EfectoRoboto::Modificar(float muestra)
{
    float mojado = muestra * onda.Process();
    return MezclaSecoMojado(muestra, mojado, parametro2);
}
