#include "EfectoTriturador.h"

EfectoTriturador::EfectoTriturador() : Efecto("Triturador") {}

void EfectoTriturador::Preparar()
{
    decimator.Init();
}

void EfectoTriturador::Actualizar()
{
    decimator.SetBitcrushFactor(parametro1);
    // sobre 0,95 el audio queda practicamente congelado en un valor
    decimator.SetDownsampleFactor(MapaLineal(parametro2, 0.0f, 0.95f));
}

float EfectoTriturador::Modificar(float muestra)
{
    return decimator.Process(muestra);
}
