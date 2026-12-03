// Posición 8 — Ring Modulator: multiplica el audio por una onda seno
//   Perilla 1: frecuencia portadora  20 Hz a 2000 Hz (log)
//   Perilla 2: mezcla Dry/Wet        0 a 1
#pragma once
#include "../Efecto.h"

class EfectoRingMod : public Efecto
{
  public:
    EfectoRingMod() : Efecto("Ring Mod") {}

    float Procesar(float x) override
    {
        float mojado = x * osc.Process();
        return MezclaDryWet(x, mojado, parametro2);
    }

  protected:
    void Preparar() override
    {
        osc.Init(sampleRate);
        osc.SetWaveform(daisysp::Oscillator::WAVE_SIN);
        osc.SetAmp(1.0f);
    }

    void Actualizar() override
    {
        osc.SetFreq(MapaLog(parametro1, 20.0f, 2000.0f));
    }

  private:
    daisysp::Oscillator osc;
};
