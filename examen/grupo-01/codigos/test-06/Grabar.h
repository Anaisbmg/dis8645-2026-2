// =============================================================
//  Grabar.h  -  modo grabar
// =============================================================
//  guarda lo que entra por el jack de audio del pod, hasta 6 segundos.
//  se corta antes con una segunda pulsacion de botonGrabar, siempre que
//  haya pasado medio segundo (modo grabar del readme)
//
//  no tiene memoria propia: graba directo en la memoria del modo editar
//  (audioBase). asi se ahorra 1 copia del sonido y el tiempo de copiarlo
//
//  donde se llama:
//    al encender         -> Iniciar()
//    en el audio         -> Empezar(), AgregarMuestra(), PuedeTerminar()
//    en la pantalla      -> SegundosRestantes()
// =============================================================
#pragma once
#include <cstddef>
#include <cstdint>

class Grabar
{
  public:
    int16_t* sonido; // donde se graba (el audioBase de ModoEditar)
    size_t   largo;  // muestras grabadas hasta ahora
    float    sampleRate;

    void Iniciar(float sampleRateNuevo);

    // parte una grabacion nueva desde cero en "destino"
    void Empezar(int16_t* destino);

    // guarda una muestra. devuelve true cuando se llego a los 6 segundos
    bool AgregarMuestra(float muestra);

    // true si ya paso el tiempo minimo y se puede cortar con el boton
    bool PuedeTerminar();

    // para la cuenta regresiva de la pantalla (6 a 0)
    float SegundosRestantes();
};
