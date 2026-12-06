// =============================================================
//  EfectoFiltro.h  -  posicion 9, color rosado
// =============================================================
//  pasa altos y pasa bajos en serie (como en test-05)
//    perilla 1 -> corte del pasa altos (20 hz a 5000 hz): quita graves
//    perilla 2 -> corte del pasa bajos (200 hz a 14000 hz): quita agudos
//
//  con la perilla 1 a la izquierda y la 2 a la derecha el audio suena
//  casi igual que el original
// =============================================================
#pragma once
#include "Efecto.h"

class EfectoFiltro : public Efecto
{
  public:
    daisysp::Svf pasaAltos;
    daisysp::Svf pasaBajos;

    EfectoFiltro();

    float Modificar(float muestra) override;
    void  Preparar() override;
    void  Actualizar() override;
};
