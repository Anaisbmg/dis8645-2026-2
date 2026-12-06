// =============================================================
//  Lucecitas.h  -  los 2 leds rgb del pod (seccion luces del readme)
// =============================================================
//    led 1 -> sobre botonGrabar (sw1)
//    led 2 -> sobre botonReproducir (sw2)
//
//  presentacion -> los dos en verde, suben y bajan lento una sola vez
//  neutro       -> los dos parpadean en verde (botones disponibles).
//                  led 1 se apaga si la mezcla esta llena (60/60) y led 2
//                  si todavia no hay audios. mientras suena la mezcla,
//                  led 2 queda fijo
//  grabando     -> led 1 rojo fijo hasta que termina la grabacion
//  editando     -> led 1 del color del efecto. al presionar guardarEdicion
//                  se apaga un instante (parpadea una vez)
//  guardando    -> led 1 alterna los colores de los efectos usados, igual
//                  que la pantalla
//
//  se llama desde el audio (cada 1 ms), porque los leds del pod se
//  encienden con pwm por software y necesitan actualizarse muy seguido
// =============================================================
#pragma once
#include "daisy_pod.h"
#include "ajustes.h"
#include "Mezcla.h"
#include "ModoEditar.h"

class Lucecitas
{
  public:
    daisy::DaisyPod* pod;
    uint32_t         inicio; // cuando se encendio, en milisegundos
    int              guardadosVistos;
    uint32_t         momentoConfirmacion;

    void Iniciar(daisy::DaisyPod* podNuevo);
    void Actualizar(int estado, Mezcla& mezcla, ModoEditar& modoEditar);
    void Encender(daisy::RgbLed& led, const ColorEfecto& color, float brillo);
};
