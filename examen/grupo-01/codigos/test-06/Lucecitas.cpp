#include "Lucecitas.h"
#include <cmath>

using namespace daisy;

// colores que no son de un efecto
static const ColorEfecto VERDE = {0, 255, 0};
static const ColorEfecto ROJO  = {255, 0, 0};

void Lucecitas::Iniciar(DaisyPod* podNuevo)
{
    pod                 = podNuevo;
    inicio              = System::GetNow();
    guardadosVistos     = 0;
    momentoConfirmacion = 0;
}

void Lucecitas::Encender(RgbLed& led, const ColorEfecto& color, float brillo)
{
    // el pod recibe cada color de 0 a 1
    led.Set(color.rojo / 255.0f * brillo,
            color.verde / 255.0f * brillo,
            color.azul / 255.0f * brillo);
}

void Lucecitas::Actualizar(int estado, Mezcla& mezcla, ModoEditar& modoEditar)
{
    uint32_t ahora = System::GetNow();

    // parpadeo intermitente: medio segundo encendido, medio apagado
    float parpadeo = ((ahora / 500) % 2 == 0) ? 1.0f : 0.0f;

    // por defecto apagados. cada estado enciende lo que necesita
    float brillo1 = 0.0f, brillo2 = 0.0f;
    ColorEfecto color1 = VERDE, color2 = VERDE;

    switch(estado)
    {
        case ESTADO_PRESENTACION:
        {
            // sube y baja una sola vez en 2 s (media onda seno)
            float segundos = (ahora - inicio) / 1000.0f;
            if(segundos < 2.0f)
                brillo1 = brillo2 = sinf(PI_F * segundos / 2.0f);
            break;
        }

        case ESTADO_NEUTRO:
            if(!mezcla.EstaLlena())
                brillo1 = parpadeo;
            if(mezcla.cantidadAudios > 0)
                brillo2 = mezcla.reproduciendo ? 1.0f : parpadeo;
            break;

        case ESTADO_GRABANDO:
            color1  = ROJO;
            brillo1 = 1.0f;
            break;

        case ESTADO_EDITANDO:
            color1  = COLORES_EFECTOS[modoEditar.posicion];
            brillo1 = 1.0f;
            // al aplicar un efecto se apaga 200 ms: un parpadeo que
            // confirma que se guardo (luces, punto 6)
            if(modoEditar.cantidadGuardados != guardadosVistos)
            {
                guardadosVistos     = modoEditar.cantidadGuardados;
                momentoConfirmacion = ahora;
            }
            if(momentoConfirmacion != 0 && ahora - momentoConfirmacion < 200)
                brillo1 = 0.0f;
            break;

        case ESTADO_GUARDANDO:
        {
            // alterna los colores de los efectos usados cada 300 ms
            int      usados[CANTIDAD_POSICIONES];
            int      cantidad = 0;
            uint16_t bits     = modoEditar.efectosUsados;
            for(int p = 1; p < CANTIDAD_POSICIONES; p++)
                if(bits & (1 << p))
                    usados[cantidad++] = p;
            int posicion = POSICION_NEUTRO;
            if(cantidad > 0)
                posicion = usados[(ahora / 300) % cantidad];
            color1  = COLORES_EFECTOS[posicion];
            brillo1 = 1.0f;
            break;
        }
    }

    Encender(pod->led1, color1, brillo1);
    Encender(pod->led2, color2, brillo2);
    pod->UpdateLeds();
}
