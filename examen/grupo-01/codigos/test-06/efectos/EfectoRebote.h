// =============================================================
//  EfectoRebote.h  -  posicion 3, color morado
// =============================================================
//  reverb: simula los rebotes del lugar donde suena el audio
//    perilla 1 -> tamano del lugar (feedback 0,30 a 0,97)
//    perilla 2 -> mezcla seco / mojado (0 a 1)
//
//  usa ReverbSc de daisysp-lgpl, por eso el makefile necesita
//  USE_DAISYSP_LGPL = 1. la reverb ocupa mucha memoria, entonces quien
//  crea el efecto le entrega una guardada en la sdram (ver ModoEditar.cpp)
// =============================================================
#pragma once
#include "Efecto.h"

class EfectoRebote : public Efecto
{
  public:
    daisysp::ReverbSc* reverb;

    explicit EfectoRebote(daisysp::ReverbSc* memoriaReverb);

    float Modificar(float muestra) override;
    bool  SigueSonando() override;
    void  Preparar() override;
    void  Actualizar() override;
};
