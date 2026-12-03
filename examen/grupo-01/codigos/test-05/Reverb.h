// Posición 5 — Reverb (ReverbSc, de DaisySP-LGPL)
//   Perilla 1: feedback / tamaño  0.30 a 0.97 (lineal)
//   Perilla 2: mezcla Dry/Wet     0 a 1
//
//   Necesita USE_DAISYSP_LGPL = 1 en el Makefile.
//   Ocupa mucha memoria: se le pasa un ReverbSc guardado en la SDRAM.
#pragma once
#include "../Efecto.h"

class EfectoReverb : public Efecto
{
  public:
    explicit EfectoReverb(daisysp::ReverbSc* memoria)
    : Efecto("Reverb"), rev(memoria)
    {
    }

    float Procesar(float x) override
    {
        float izq, der;
        rev->Process(x, x, &izq, &der); // es estéreo; usamos un lado
        return MezclaDryWet(x, izq, parametro2);
    }

    bool TieneCola() override { return true; }

  protected:
    void Preparar() override
    {
        rev->Init(sampleRate);
        rev->SetLpFreq(10000.0f);
    }

    void Actualizar() override
    {
        rev->SetFeedback(MapaLineal(parametro1, 0.30f, 0.97f));
    }

  private:
    daisysp::ReverbSc* rev;
};
