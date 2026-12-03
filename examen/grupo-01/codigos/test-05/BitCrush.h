// Posición 7 — Bit Crushing: sonido "digital" / roto
//   Perilla 1: bitcrush (resolución)   0 (limpio) a 1 (máx)
//   Perilla 2: downsample (submuestreo) 0 (limpio) a 0.95 (máx)
#pragma once
#include "../Efecto.h"

class EfectoBitCrush : public Efecto
{
  public:
    EfectoBitCrush() : Efecto("Bit Crush") {}

    float Procesar(float x) override { return deci.Process(x); }

  protected:
    void Preparar() override { deci.Init(); }

    void Actualizar() override
    {
        deci.SetBitcrushFactor(parametro1);
        deci.SetDownsampleFactor(MapaLineal(parametro2, 0.0f, 0.95f));
    }

  private:
    daisysp::Decimator deci;
};
