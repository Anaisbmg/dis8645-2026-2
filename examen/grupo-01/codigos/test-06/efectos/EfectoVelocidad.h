// =============================================================
//  EfectoVelocidad.h  -  posicion 8, color blanco
// =============================================================
//  lee el audio mas lento o mas rapido, como una cinta: al ir mas rapido
//  tambien suena mas agudo (tabla "modificadores de sonido" del readme)
//    perilla 1 -> velocidad. de 0,45 a 0,55 es normal (1x), hacia la
//                 izquierda llega a 0,25x y hacia la derecha a 2x
//    perilla 2 -> inercia: que tan rapido llega a la velocidad pedida
//                 (izquierda = lento, derecha = inmediato)
//
//  ya no se corrige el tono con PitchShifter, porque fallaba (revision
//  v04 del readme) y el grupo acepto que cambie como una cinta
// =============================================================
#pragma once
#include "Efecto.h"

class EfectoVelocidad : public Efecto
{
  public:
    float velocidadPedida;
    float velocidadActual;
    float inercia;

    EfectoVelocidad();

    float Velocidad() override;
    void  Preparar() override;
    void  Actualizar() override;
};
