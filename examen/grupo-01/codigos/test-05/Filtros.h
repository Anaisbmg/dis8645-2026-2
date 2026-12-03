// Posición 2 — Filtros: pasa altos + pasa bajos en serie (resonancia 0.7)
//   Perilla 1: corte pasa altos  20 Hz a 5000 Hz  (log)
//   Perilla 2: corte pasa bajos  200 Hz a 16000 Hz (log)
#pragma once
#include "../Efecto.h"

class EfectoFiltros : public Efecto
{
  public:
    EfectoFiltros() : Efecto("Filtros") {}

    float Procesar(float x) override
    {
        pasaAltos.Process(x);
        pasaBajos.Process(pasaAltos.High());
        return pasaBajos.Low();
    }

  protected:
    void Preparar() override
    {
        pasaAltos.Init(sampleRate);
        pasaBajos.Init(sampleRate);
        pasaAltos.SetRes(0.7f);
        pasaBajos.SetRes(0.7f);
    }

    void Actualizar() override
    {
        pasaAltos.SetFreq(MapaLog(parametro1, 20.0f, 5000.0f));
        pasaBajos.SetFreq(MapaLog(parametro2, 200.0f, 16000.0f));
    }

  private:
    daisysp::Svf pasaAltos, pasaBajos;
};
