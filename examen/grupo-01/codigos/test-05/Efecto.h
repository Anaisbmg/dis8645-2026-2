// =============================================================
//  Efecto.h  —  Clase base ("molde") de todos los efectos
// =============================================================
//  Cada efecto real hereda de esta clase y rellena:
//    Preparar()   -> inicia/limpia sus objetos de DaisySP
//    Actualizar() -> traduce parametro1/parametro2 (0..1) a valores reales
//    Procesar()   -> transforma 1 muestra de audio
//  Opcionales:
//    Velocidad()  -> velocidad de lectura del audio (1 = normal)
//    TieneCola()  -> true si el efecto sigue sonando después del audio
//
//  Solo depende de DaisySP (no del hardware), así se puede usar en
//  cualquier otro proyecto con Daisy.
// =============================================================
#pragma once
#include "daisysp.h"
#include <cmath>

// ---------- Ayudantes: convierten una perilla (0..1) a un rango ----------

// Lineal: recorre el rango en pasos iguales.
inline float MapaLineal(float perilla, float min, float max)
{
    return min + perilla * (max - min);
}

// Logarítmico: más detalle en los valores bajos (como escucha el oído).
// min y max deben ser mayores que 0.
inline float MapaLog(float perilla, float min, float max)
{
    return min * powf(max / min, perilla);
}

// Dry/Wet: 0 = solo sonido original, 1 = solo sonido con efecto.
inline float MezclaDryWet(float seco, float mojado, float mezcla)
{
    return seco * (1.0f - mezcla) + mojado * mezcla;
}

// =============================================================
class Efecto
{
  public:
    const char* nombre;
    float       parametro1 = 0.0f; // perilla 1 (0..1)
    float       parametro2 = 0.0f; // perilla 2 (0..1)

    explicit Efecto(const char* n) : nombre(n) {}

    // 1 vez al encender.
    void Iniciar(float sr)
    {
        sampleRate = sr;
        Reiniciar();
    }

    // Borra lo que quede sonando (ej: cola de reverb) y vuelve a
    // aplicar los parámetros actuales.
    void Reiniciar()
    {
        Preparar();
        Actualizar();
    }

    // Cada vez que se leen las perillas.
    void CambiarParametros(float p1, float p2)
    {
        parametro1 = p1;
        parametro2 = p2;
        Actualizar();
    }

    // 1 muestra entra, 1 muestra sale. Sin efecto: sale igual.
    virtual float Procesar(float entrada) { return entrada; }

    // Velocidad de lectura del audio. Solo "Velocidad" la cambia.
    virtual float Velocidad() { return 1.0f; }

    // ¿Sigue sonando cuando el audio termina? (reverb, pitch)
    virtual bool TieneCola() { return false; }

  protected:
    float sampleRate = 48000.0f;

    virtual void Preparar() {}
    virtual void Actualizar() {}
};
