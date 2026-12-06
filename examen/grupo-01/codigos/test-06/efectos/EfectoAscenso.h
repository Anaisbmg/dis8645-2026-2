// =============================================================
//  EfectoAscenso.h  -  posicion 2, color verde
// =============================================================
//  junta attack y release (tabla "modificadores de sonido" del readme):
//    perilla 1 -> attack: cuanto tarda el audio en aparecer desde el
//                 silencio al inicio de cada vuelta (0,005 s a 3 s)
//    perilla 2 -> release: cuanto tarda en apagarse antes de terminar
//                 cada vuelta (0,005 s a 3 s)
// =============================================================
#pragma once
#include "Efecto.h"

class EfectoAscenso : public Efecto
{
  public:
    // tiempos en segundos, ya calculados desde las perillas
    float segundosAttack;
    float segundosRelease;

    EfectoAscenso();

    float Modificar(float muestra) override;
    void  Actualizar() override;
};
