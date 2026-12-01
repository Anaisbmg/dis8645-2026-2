#ifndef AUDIOS_H
#define AUDIOS_H
#include <stdint.h>
#include <stddef.h>
#include "categorias.h"
struct Audio { const int16_t* muestras; uint32_t cantidadMuestras; uint32_t frecuenciaMuestreo; };
const Audio* obtenerAudio(uint8_t categoria, uint8_t especie);
bool audioDisponible(const Audio* audio);
uint32_t duracionAudio(const Audio* audio);
#endif
