// =============================================================
//  EfectoTono.h  -  posicion 4, color azul
// =============================================================
//  pitching: sube o baja que tan agudo o grave suena el audio, sin
//  cambiar su duracion
//    perilla 1 -> -12 a +12 semitonos, en semitonos enteros (al centro
//                 no hay cambio)
//    perilla 2 -> mezcla seco / mojado (0 a 1)
//
//  no se usa el PitchShifter de daisysp porque baja mal el tono (ver la
//  revision v04 del readme). se usa el cambio de tono propio de test-04:
//  dos lecturas de un buffer que se cruzan suavemente
// =============================================================
#pragma once
#include "Efecto.h"

// 4096 muestras = 85 ms a 48 khz. alcanza para la ventana de 2048
constexpr int TONO_LARGO_BUFFER = 4096;

class EfectoTono : public Efecto
{
  public:
    float buffer[TONO_LARGO_BUFFER];
    int   posicionEscritura;
    float fase;
    float ventana; // muestras que dura cada lectura antes de cruzarse

    int   semitonos;
    float razon; // 2 = una octava arriba, 0,5 = una octava abajo

    EfectoTono();

    float Modificar(float muestra) override;
    bool  SigueSonando() override;
    void  Preparar() override;
    void  Actualizar() override;

    float LeerBuffer(float retardo);
};
