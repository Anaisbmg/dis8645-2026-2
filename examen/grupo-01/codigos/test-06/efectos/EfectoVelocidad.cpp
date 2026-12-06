#include "EfectoVelocidad.h"
#include <cmath>

EfectoVelocidad::EfectoVelocidad()
: Efecto("Velocidad"),
  velocidadPedida(1.0f),
  velocidadActual(1.0f),
  inercia(0.01f)
{
}

void EfectoVelocidad::Preparar()
{
    // al aplicar el efecto se parte directo en la velocidad elegida, para
    // que el audio guardado no tenga la aceleracion del comienzo
    Actualizar();
    velocidadActual = velocidadPedida;
}

void EfectoVelocidad::Actualizar()
{
    // zona muerta al centro: es casi imposible dejar la perilla justo en
    // 0,5, asi que todo el tramo 0,45 a 0,55 cuenta como velocidad normal
    if(parametro1 < 0.45f)
        // 0,25 * 4 ^ (0 a 1) va de 0,25x a 1x
        velocidadPedida = 0.25f * powf(4.0f, parametro1 / 0.45f);
    else if(parametro1 > 0.55f)
        // 2 ^ (0 a 1) va de 1x a 2x
        velocidadPedida = powf(2.0f, (parametro1 - 0.55f) / 0.45f);
    else
        velocidadPedida = 1.0f;

    inercia = MapaLog(parametro2, 0.0005f, 0.1f);
}

float EfectoVelocidad::Velocidad()
{
    // la velocidad real se acerca de a poco a la pedida, asi girar la
    // perilla no produce saltos bruscos en el audio
    velocidadActual += (velocidadPedida - velocidadActual) * inercia;
    return velocidadActual;
}
