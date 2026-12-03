// Posición 4 — Pitching: cambia la altura del sonido
//   Perilla 1: semitonos  -12 a +12 (lineal, al centro = sin cambio)
//   Perilla 2: mezcla Dry/Wet 0 a 1
//
//   El PitchShifter ocupa mucha memoria: quien crea el efecto le pasa
//   un PitchShifter guardado en la SDRAM (ver ModoEditar.cpp).
#pragma once
#include "../Efecto.h"

class EfectoPitch : public Efecto
{
  public:
    explicit EfectoPitch(daisysp::PitchShifter* memoria)
    : Efecto("Pitching"), ps(memoria)
    {
    }

    float Procesar(float x) override
    {
        float entrada = x;
        float mojado  = ps->Process(entrada);
        return MezclaDryWet(x, mojado, parametro2);
    }

    bool TieneCola() override { return true; } // tiene un pequeño retardo

  protected:
    void Preparar() override { ps->Init(sampleRate); }

    void Actualizar() override
    {
        ps->SetTransposition(MapaLineal(parametro1, -12.0f, 12.0f));
    }

  private:
    daisysp::PitchShifter* ps;
};
