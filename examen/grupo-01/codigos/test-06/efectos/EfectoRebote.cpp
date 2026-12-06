#include "EfectoRebote.h"

EfectoRebote::EfectoRebote(daisysp::ReverbSc* memoriaReverb)
: Efecto("Rebote"), reverb(memoriaReverb)
{
}

void EfectoRebote::Preparar()
{
    reverb->Init(sampleRate);
    // se cortan los agudos de los rebotes porque en un lugar real las
    // paredes absorben mas los agudos que los graves
    reverb->SetLpFreq(10000.0f);
}

void EfectoRebote::Actualizar()
{
    // bajo 0,30 casi no se escucha y sobre 0,97 la cola no termina nunca
    reverb->SetFeedback(MapaLineal(parametro1, 0.30f, 0.97f));
}

float EfectoRebote::Modificar(float muestra)
{
    // la reverb es estereo, pero el dispositivo trabaja en mono: se usa
    // solo el lado izquierdo
    float izquierda, derecha;
    reverb->Process(muestra, muestra, &izquierda, &derecha);
    return MezclaSecoMojado(muestra, izquierda, parametro2);
}

bool EfectoRebote::SigueSonando()
{
    // los rebotes siguen sonando despues de que el audio termina
    return true;
}
