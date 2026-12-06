#include "EfectoAscenso.h"

EfectoAscenso::EfectoAscenso()
: Efecto("Ascenso"), segundosAttack(0.005f), segundosRelease(0.005f)
{
}

void EfectoAscenso::Actualizar()
{
    // logaritmico porque la diferencia entre 0,01 s y 0,1 s se escucha
    // tanto como la diferencia entre 0,3 s y 3 s
    segundosAttack  = MapaLog(parametro1, 0.005f, 3.0f);
    segundosRelease = MapaLog(parametro2, 0.005f, 3.0f);
}

float EfectoAscenso::Modificar(float muestra)
{
    float segundo = (float)(posicionAudio / sampleRate);
    float total   = (float)(largoAudio / sampleRate);

    float attack  = segundosAttack;
    float release = segundosRelease;

    // si el audio es mas corto que attack + release, se achican los dos en
    // la misma proporcion, para que el sonido alcance a aparecer y apagarse
    if(attack + release > total)
    {
        float proporcion = total / (attack + release);
        attack *= proporcion;
        release *= proporcion;
    }

    // ganancia 0 = silencio, 1 = volumen original
    float ganancia = 1.0f;

    // al inicio el volumen sube de 0 a 1 durante el attack
    if(segundo < attack)
        ganancia = segundo / attack;

    // al final baja de 1 a 0 durante el release
    float restante = total - segundo;
    if(restante < release)
    {
        float bajada = restante / release;
        if(bajada < ganancia)
            ganancia = bajada;
    }

    if(ganancia < 0.0f)
        ganancia = 0.0f;
    return muestra * ganancia;
}
