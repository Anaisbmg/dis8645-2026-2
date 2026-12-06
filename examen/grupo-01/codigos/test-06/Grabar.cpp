#include "Grabar.h"
#include "ajustes.h"

void Grabar::Iniciar(float sampleRateNuevo)
{
    sampleRate = sampleRateNuevo;
    sonido     = nullptr;
    largo      = 0;
}

void Grabar::Empezar(int16_t* destino)
{
    sonido = destino;
    largo  = 0;
}

bool Grabar::AgregarMuestra(float muestra)
{
    if(largo < MUESTRAS_GRABACION)
    {
        sonido[largo] = MuestraAEntero(muestra);
        largo++;
    }
    return largo >= MUESTRAS_GRABACION;
}

bool Grabar::PuedeTerminar()
{
    return largo >= (size_t)(sampleRate * SEGUNDOS_MINIMOS_GRABACION);
}

float Grabar::SegundosRestantes()
{
    return (float)(MUESTRAS_GRABACION - largo) / sampleRate;
}
