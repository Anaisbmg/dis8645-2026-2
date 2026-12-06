// =============================================================
//  Mezcla.h  -  el conjuntoDeAudios sonando
// =============================================================
//  la mezcla es un solo audio de 60 s. al guardar, cada audio editado se
//  suma encima, empezando en uno de los 60 segmentos (uno por segundo)
//  elegido al azar. sumar es irreversible: una vez dentro, el audio ya no
//  se puede separar ni borrar (el pescado cocinado del readme)
//
//  se guarda en int16_t, que no guarda valores sobre 1 (32767). al sumar se
//  satura suave lo que se pasa: con muchos audios encima la mezcla se va
//  distorsionando para siempre, que es la acumulacion de ruido del proyecto
//
//  ademas se guarda una lista corta con los datos de cada audio, solo
//  para dibujarlos en la pantalla
//
//  donde se llama:
//    al encender               -> Iniciar()
//    en el programa principal  -> Agregar()
//    en el audio (callback)    -> Reproducir(), Detener(), SiguienteMuestra()
// =============================================================
#pragma once
#include "ajustes.h"
#include <cstddef>
#include <cstdint>

// datos de un audio guardado (no su sonido, que ya esta sumado)
struct AudioGuardado
{
    int      segmento;      // 0 a 59: segundo en que empieza a sonar
    uint32_t largo;         // duracion en muestras
    int      linea;         // 0 a 2: en que linea de la pantalla se dibuja
    uint16_t efectosUsados; // un bit por efecto aplicado
    int      ultimoEfecto;  // posicion del ultimo efecto aplicado
};

class Mezcla
{
  public:
    int16_t* datos; // los 60 s de la mezcla, en la sdram

    AudioGuardado audios[MAXIMO_AUDIOS];
    int           cantidadAudios;

    volatile bool reproduciendo;
    size_t        posicionReproduccion; // en muestras, de 0 a 60 s

    void Iniciar();

    // true si ya hay 60 audios: se bloquea la grabacion
    bool EstaLlena();

    // suma el audio a la mezcla. devuelve su numero en la lista, o -1 si
    // la mezcla esta llena
    int Agregar(const int16_t* audio,
                size_t       largo,
                uint16_t     efectosUsados,
                int          ultimoEfecto);

    // uno de los segmentos libres, al azar
    int ElegirSegmento();

    // la primera linea donde no choca con otro audio
    int ElegirLinea(int segmento, size_t largo);

    // true si dos tramos de la mezcla (que dan la vuelta a los 60 s) se
    // tocan
    bool SeTocan(size_t inicioA, size_t largoA, size_t inicioB, size_t largoB);

    // un solo boton que alterna: reproduce desde el segundo 0 en bucle y
    // al detener vuelve al inicio (decision 2 de la revision v01)
    void Reproducir();
    void Detener();

    float SiguienteMuestra();

    // deja pasar igual lo que esta bajo 0,8 y acerca suave a 1 lo que se
    // pasa, en vez de cortarlo de golpe (que suena a chasquidos)
    float Saturar(float muestra);
};
