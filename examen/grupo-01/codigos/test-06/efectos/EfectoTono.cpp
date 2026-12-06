#include "EfectoTono.h"
#include <cmath>
#include <cstring>

EfectoTono::EfectoTono()
: Efecto("Tono"),
  posicionEscritura(0),
  fase(0.0f),
  ventana(2048.0f),
  semitonos(0),
  razon(1.0f)
{
}

void EfectoTono::Preparar()
{
    // se borra el buffer para que no suene un resto del audio anterior
    memset(buffer, 0, sizeof(buffer));
    posicionEscritura = 0;
    fase              = 0.0f;
}

void EfectoTono::Actualizar()
{
    // se redondea a semitonos enteros porque asi el control es predecible
    // y al centro de la perilla queda una zona amplia sin cambio
    semitonos = (int)roundf(MapaLineal(parametro1, -12.0f, 12.0f));
    // cada semitono multiplica la frecuencia por la raiz 12 de 2
    razon = powf(2.0f, semitonos / 12.0f);
}

float EfectoTono::LeerBuffer(float retardo)
{
    // lee "retardo" muestras hacia atras, entre dos muestras si hace falta
    float posicion = (float)posicionEscritura - retardo;
    while(posicion < 0.0f)
        posicion += TONO_LARGO_BUFFER;
    int   i0       = (int)posicion;
    float fraccion = posicion - (float)i0;
    int   i1       = (i0 + 1) % TONO_LARGO_BUFFER;
    i0 %= TONO_LARGO_BUFFER;
    return buffer[i0] + (buffer[i1] - buffer[i0]) * fraccion;
}

float EfectoTono::Modificar(float muestra)
{
    buffer[posicionEscritura] = muestra;

    // la fase recorre la ventana mas rapido o mas lento segun la razon:
    // leer mas rapido de lo que se escribe sube el tono
    fase += (1.0f - razon) / ventana;
    fase -= floorf(fase);

    // la segunda lectura va media ventana desfasada. cuando una llega al
    // borde (y saltaria), la otra esta al medio y suena fuerte
    float faseB = fase + 0.5f;
    faseB -= floorf(faseB);

    float lecturaA = LeerBuffer(fase * ventana + 1.0f);
    float lecturaB = LeerBuffer(faseB * ventana + 1.0f);

    // ventanas seno: cada lectura entra y sale suave, asi no hay clicks
    float volumenA = sinf(PI_F * fase);
    float volumenB = sinf(PI_F * faseB);

    posicionEscritura = (posicionEscritura + 1) % TONO_LARGO_BUFFER;

    float mojado = lecturaA * volumenA + lecturaB * volumenB;
    return MezclaSecoMojado(muestra, mojado, parametro2);
}

bool EfectoTono::SigueSonando()
{
    // el buffer guarda un poco de audio que sale despues del final
    return true;
}
