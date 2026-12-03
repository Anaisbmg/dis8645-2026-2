// =============================================================
//  ModoEditar.h  —  El modo Editar completo
// =============================================================
//  Dónde se llama cada función:
//
//  AL ENCENDER
//    editar.Iniciar(sampleRate)
//
//  EN EL PROGRAMA PRINCIPAL (while)
//    editar.Entrar(audio, largo)    -> al llegar un audio nuevo
//    editar.Actualizar()            -> siempre (hace el guardado pesado)
//    editar.QuiereGuardarEnMezcla() -> ¿apretaron el botón del modo?
//    editar.Audio() / editar.Largo()-> el audio final para la mezcla
//    editar.HayTextoNuevo()         -> ¿hay algo nuevo para la pantalla?
//
//  EN EL CALLBACK DE AUDIO
//    editar.LeerControles(...)      -> 1 vez por bloque
//    editar.SiguienteMuestra()      -> 1 vez por muestra
// =============================================================
#pragma once
#include "Efecto.h"
#include <cstddef>

// Duración máxima del audio, en segundos.
// Se puede cambiar al compilar (ej: en el Makefile "C_DEFS += -DSEGUNDOS_MAX=60").
#ifndef SEGUNDOS_MAX
#define SEGUNDOS_MAX 6
#endif

constexpr size_t MAX_MUESTRAS        = 48000 * SEGUNDOS_MAX; // mono a 48 kHz
constexpr int    CANTIDAD_POSICIONES = 9;         // limpio + 8 efectos

class ModoEditar
{
  public:
    void Iniciar(float sampleRate);

    // Copia el audio y parte en posición 1 ("Limpio"), sin efectos.
    void Entrar(const float* audio, size_t largo);

    // giroEncoder: -1, 0 o +1. Botones: true solo al presionar.
    // perilla1 y perilla2: 0..1
    void LeerControles(int   giroEncoder,
                       bool  botonEncoder,
                       bool  botonModo,
                       float perilla1,
                       float perilla2);

    float SiguienteMuestra();

    void Actualizar();
    bool QuiereGuardarEnMezcla();

    bool         EstaOcupado() const { return ocupado; }
    const float* Audio() const { return audioBase; }
    size_t       Largo() const { return largo; }
    int          Posicion() const { return posicion; }
    const char*  NombreEfecto() const;
    float        Parametro1() const;
    float        Parametro2() const;

    bool        HayTextoNuevo();
    const char* TextoPantalla() const { return textoPantalla; }

  private:
    void   Seleccionar(int nuevaPosicion);
    size_t Renderizar(Efecto* efecto);
    float  LeerAudio(double pos) const;
    void   Mostrar(const char* texto);

    float  sampleRate   = 48000.0f;
    float* audioBase    = nullptr; // audio actual (con lo ya guardado)
    float* audioTrabajo = nullptr; // aquí se escribe al guardar
    size_t largo        = 0;

    int     posicion     = 0; // 0..8  (0 = Limpio)
    Efecto* efectoActual = nullptr;
    double  posLectura   = 0.0; // double: un float desafina en audios largos

    volatile bool ocupado             = false; // guardando: silencio
    volatile bool pedirGuardarEdicion = false;
    volatile bool pedirMezcla         = false;
    volatile bool textoNuevo          = false;
    const char*   textoPantalla       = "";
};
