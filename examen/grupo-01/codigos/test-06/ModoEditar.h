// =============================================================
//  ModoEditar.h  -  modo editar
// =============================================================
//  el audio recien grabado suena en bucle. el encoder recorre 9
//  posiciones (neutro + 8 efectos) y las 2 perillas del pod cambian los
//  2 parametros del efecto en que se esta. guardarEdicion (boton del
//  encoder) aplica el efecto al audio para siempre. si se gira a otro
//  efecto sin presionarlo, los cambios se pierden
//
//  donde se llama:
//    al encender                 -> Iniciar()
//    en el programa principal    -> Actualizar()
//    en el audio (callback)      -> Entrar(), LeerControles(),
//                                   SiguienteMuestra()
// =============================================================
#pragma once
#include "efectos/Efecto.h"
#include "ajustes.h"
#include <cstddef>
#include <cstdint>

class ModoEditar
{
  public:
    float sampleRate;

    // se usan dos espacios de memoria: el audio que suena (audioBase) y
    // otro donde se escribe el audio con el efecto aplicado. al terminar
    // se intercambian, asi nunca se lee y escribe en el mismo lugar.
    // son int16_t (no float) para ocupar la mitad de memoria
    int16_t* audioBase;
    int16_t* audioTrabajo;
    size_t largo;

    Efecto* efectos[CANTIDAD_POSICIONES];
    int     posicion; // 0 a 8 (0 = neutro)
    Efecto* efectoActual;

    // double: un float pierde precision pasados unos 10 s de audio y la
    // velocidad desafina
    double posicionLectura;

    // mientras esta ocupado el audio queda en silencio y los controles
    // bloqueados, porque el programa principal esta cambiando el audio
    volatile bool ocupado;
    volatile bool pedirGuardarEdicion;

    // lo que se guarda junto al audio para dibujarlo en la pantalla:
    // un bit por cada efecto aplicado (bit 1 = ascenso, bit 2 = rebote...)
    uint16_t efectosUsados;
    int      ultimoEfecto; // posicion del ultimo efecto aplicado

    // sube en 1 cada vez que se aplica un efecto. la pantalla y las
    // lucecitas lo comparan con el valor anterior para mostrar "guardado"
    volatile int cantidadGuardados;

    // true si al aplicar un efecto el audio paso de 24 s y se corto
    bool audioCortado;

    void Iniciar(float sampleRateNuevo);

    // el sonido ya se grabo directo en audioBase (ver Grabar). solo se
    // vuelve al estado inicial: neutro, sin efectos guardados. como no
    // copia nada es rapido y se puede llamar desde el audio
    void Entrar(size_t largoSonido);

    // giroEncoder: -1, 0 o +1. guardarEdicion: true solo al presionar.
    // perilla1 y perilla2: 0 a 1
    void LeerControles(int   giroEncoder,
                       bool  guardarEdicion,
                       float perilla1,
                       float perilla2);

    float SiguienteMuestra();

    // hace en el programa principal el trabajo pesado de guardarEdicion
    void Actualizar();

    void   Seleccionar(int nuevaPosicion);
    size_t AplicarEfecto(Efecto* efecto);
    float  LeerAudio(double posicionAudio);
};
