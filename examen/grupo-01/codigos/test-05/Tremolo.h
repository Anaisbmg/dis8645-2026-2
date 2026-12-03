// Posición 6 — Trémolo: el volumen tiembla
//   Perilla 1: velocidad    0.5 Hz a 15 Hz (log)
//   Perilla 2: profundidad  0 a 1
#pragma once
#include "../Efecto.h"

class EfectoTremolo : public Efecto
{
  public:
    EfectoTremolo() : Efecto("Tremolo") {}

    float Procesar(float x) override { return trem.Process(x); }

  protected:
    void Preparar() override
    {
        trem.Init(sampleRate);
        trem.SetWaveform(daisysp::Oscillator::WAVE_SIN);
    }

    void Actualizar() override
    {
        trem.SetFreq(MapaLog(parametro1, 0.5f, 15.0f));
        trem.SetDepth(parametro2);
    }

  private:
    daisysp::Tremolo trem;
};
