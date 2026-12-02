#ifndef TEMPORALIDAD_H
#define TEMPORALIDAD_H
#include <stdint.h>
#include "categorias.h"
struct ResultadoTemporal { float indice; float bpm; uint32_t intervaloMs; };
float obtenerIndiceTemporal(Categoria categoria, uint8_t especie, uint8_t tiempo);
ResultadoTemporal calcularTemporalidad(Categoria categoria, uint8_t especie, uint8_t tiempo);
#endif
