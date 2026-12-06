#include "Efecto.h"
#include <cmath>

float MapaLineal(float perilla, float minimo, float maximo)
{
    return minimo + perilla * (maximo - minimo);
}

float MapaLog(float perilla, float minimo, float maximo)
{
    // minimo * (maximo / minimo) ^ perilla recorre el rango multiplicando,
    // igual que una octava duplica la frecuencia
    return minimo * powf(maximo / minimo, perilla);
}

float MezclaSecoMojado(float seco, float mojado, float mezcla)
{
    return seco * (1.0f - mezcla) + mojado * mezcla;
}

// =============================================================

Efecto::Efecto(const char* nombreEnPantalla)
: nombre(nombreEnPantalla),
  parametro1(0.0f),
  parametro2(0.0f),
  sampleRate(48000.0f),
  posicionAudio(0.0),
  largoAudio(1.0)
{
}

void Efecto::Iniciar(float sampleRateNuevo)
{
    sampleRate = sampleRateNuevo;
    Reiniciar();
}

void Efecto::Reiniciar()
{
    Preparar();
    Actualizar();
}

void Efecto::CambiarParametros(float perilla1, float perilla2)
{
    // las perillas tiemblan un poco aunque nadie las toque. bajo este
    // umbral se considera que no se movieron, asi no se recalcula en cada
    // bloque de audio
    const float umbral = 0.002f;
    if(fabsf(perilla1 - parametro1) < umbral
       && fabsf(perilla2 - parametro2) < umbral)
        return;
    parametro1 = perilla1;
    parametro2 = perilla2;
    Actualizar();
}

float Efecto::Modificar(float muestra)
{
    return muestra;
}

float Efecto::Velocidad()
{
    return 1.0f;
}

bool Efecto::SigueSonando()
{
    return false;
}

// neutro no tiene nada que preparar ni actualizar
void Efecto::Preparar() {}
void Efecto::Actualizar() {}
