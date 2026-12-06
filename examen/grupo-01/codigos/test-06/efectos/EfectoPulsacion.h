// =============================================================
//  EfectoPulsacion.h  -  posicion 5, color amarillo
// =============================================================
//  tremolo: el volumen sube y baja de forma repetida
//    perilla 1 -> rapidez de la oscilacion (0,5 hz a 15 hz)
//    perilla 2 -> profundidad (0 = no cambia, 1 = llega al silencio)
// =============================================================
#pragma once
#include "Efecto.h"

class EfectoPulsacion : public Efecto
{
  public:
    daisysp::Tremolo tremolo;

    EfectoPulsacion();

    float Modificar(float muestra) override;
    void  Preparar() override;
    void  Actualizar() override;
};
