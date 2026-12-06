// =============================================================
//  EfectoRoboto.h  -  posicion 7, color naranjo
// =============================================================
//  ring modulator: multiplica el audio por una onda seno, lo que lo
//  vuelve metalico o robotico
//    perilla 1 -> frecuencia de la onda (20 hz a 2000 hz)
//    perilla 2 -> mezcla seco / mojado (0 a 1)
// =============================================================
#pragma once
#include "Efecto.h"

class EfectoRoboto : public Efecto
{
  public:
    daisysp::Oscillator onda;

    EfectoRoboto();

    float Modificar(float muestra) override;
    void  Preparar() override;
    void  Actualizar() override;
};
