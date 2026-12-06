// =============================================================
//  EfectoTriturador.h  -  posicion 6, color celeste
// =============================================================
//  bit crushing: baja la calidad del audio hasta volverlo aspero
//    perilla 1 -> menos bits (0 = limpio, 1 = muy sucio)
//    perilla 2 -> menos muestras por segundo (0 = limpio, 0,95 = maximo)
// =============================================================
#pragma once
#include "Efecto.h"

class EfectoTriturador : public Efecto
{
  public:
    daisysp::Decimator decimator;

    EfectoTriturador();

    float Modificar(float muestra) override;
    void  Preparar() override;
    void  Actualizar() override;
};
