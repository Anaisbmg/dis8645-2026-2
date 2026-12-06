#include "EfectoFiltro.h"

EfectoFiltro::EfectoFiltro() : Efecto("Filtro") {}

void EfectoFiltro::Preparar()
{
    pasaAltos.Init(sampleRate);
    pasaBajos.Init(sampleRate);
    // resonancia baja para que el corte no "silbe" en la frecuencia elegida
    pasaAltos.SetRes(0.7f);
    pasaBajos.SetRes(0.7f);
}

void EfectoFiltro::Actualizar()
{
    // logaritmico porque el oido escucha las frecuencias por octavas
    pasaAltos.SetFreq(MapaLog(parametro1, 20.0f, 5000.0f));
    // hasta 14 khz: a 32 khz el limite es 16 khz y el filtro se vuelve
    // inestable si se acerca demasiado
    pasaBajos.SetFreq(MapaLog(parametro2, 200.0f, 14000.0f));
}

float EfectoFiltro::Modificar(float muestra)
{
    pasaAltos.Process(muestra);
    pasaBajos.Process(pasaAltos.High());
    return pasaBajos.Low();
}
