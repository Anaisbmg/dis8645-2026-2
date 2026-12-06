// =============================================================
//  Efecto.h  -  clase base ("molde") de todos los efectos
// =============================================================
//  cada efecto hereda de esta clase y cambia solo lo que necesita:
//    Preparar()   -> inicia o limpia sus objetos de daisysp
//    Actualizar() -> pasa parametro1 y parametro2 (0 a 1) a valores reales
//    Modificar()  -> transforma una muestra de audio
//  opcionales:
//    Velocidad()    -> a que velocidad se lee el audio (1 = normal)
//    SigueSonando() -> true si el efecto suena despues de que el audio
//                      termina (por ejemplo el rebote)
//
//  asi agregar un efecto nuevo no obliga a tocar el resto del programa.
//  solo depende de daisysp (no del pod), para poder usarlo en otro proyecto
// =============================================================
#pragma once
#include "daisysp.h"

// ---------- ayudantes para pasar una perilla (0 a 1) a un rango ----------

// lineal: recorre el rango en pasos iguales
float MapaLineal(float perilla, float minimo, float maximo);

// logaritmico: mas detalle en los valores bajos, porque el oido escucha
// los tiempos y las frecuencias de esa forma. minimo y maximo deben ser
// mayores que 0
float MapaLog(float perilla, float minimo, float maximo);

// mezcla el sonido sin efecto (seco) con el sonido con efecto (mojado).
// mezcla 0 = solo seco, 1 = solo mojado
float MezclaSecoMojado(float seco, float mojado, float mezcla);

// =============================================================
class Efecto
{
  public:
    // nombre que aparece arriba a la derecha de la pantalla
    const char* nombre;

    // valor de cada perilla del pod, de 0 a 1
    float parametro1;
    float parametro2;

    float sampleRate;

    // donde va la lectura del audio y cuanto dura, en muestras.
    // los necesita ascenso para saber si esta al inicio o al final
    double posicionAudio;
    double largoAudio;

    explicit Efecto(const char* nombreEnPantalla);

    // una vez al encender
    void Iniciar(float sampleRateNuevo);

    // borra lo que quede sonando (por ejemplo la cola del rebote) y vuelve
    // a aplicar los parametros actuales
    void Reiniciar();

    // se llama cada vez que se leen las perillas. solo recalcula si la
    // perilla se movio, porque algunos calculos (powf) son pesados
    void CambiarParametros(float perilla1, float perilla2);

    // una muestra entra y una sale. sin efecto (neutro) sale igual
    virtual float Modificar(float muestra);

    // velocidad de lectura del audio. solo velocidad la cambia
    virtual float Velocidad();

    // si es true, al aplicar el efecto se sigue grabando su cola
    virtual bool SigueSonando();

    virtual void Preparar();
    virtual void Actualizar();
};
