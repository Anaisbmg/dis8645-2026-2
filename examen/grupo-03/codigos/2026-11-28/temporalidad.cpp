#include "temporalidad.h"
#include <stddef.h>

// Orden de especies por categoria: anfibios, aves, insectos, mamiferos.
static const uint8_t trayectorias[4][3][5] = {
    {{52,52,51,51,50}, {50,50,50,50,50}, {100,88,72,50,32}},
    {{100,90,70,38,25}, {92,86,75,62,50}, {64,64,63,63,62}},
    {{100,82,58,32,18}, {50,50,50,50,50}, {50,50,50,50,50}},
    {{50,50,50,50,50}, {24,38,56,76,92}, {50,50,50,50,50}}
};

float obtenerIndiceTemporal(Categoria categoria, uint8_t especie, uint8_t tiempo) {
    uint8_t c = static_cast<uint8_t>(categoria);
    if (c >= 4 || especie >= 3) return 0.0f;
    if (tiempo > 100) tiempo = 100;
    uint8_t tramo = tiempo / 25;
    if (tramo >= 4) return trayectorias[c][especie][4];
    uint16_t resto = static_cast<uint16_t>(tiempo - tramo * 25);
    float a = trayectorias[c][especie][tramo];
    float b = trayectorias[c][especie][tramo + 1];
    return a + (b - a) * (static_cast<float>(resto) / 25.0f);
}

ResultadoTemporal calcularTemporalidad(Categoria categoria, uint8_t especie, uint8_t tiempo) {
    ResultadoTemporal r{};
    r.indice = obtenerIndiceTemporal(categoria, especie, tiempo);
    r.bpm = r.indice * 0.6f;
    r.intervaloMs = (r.bpm <= 0.0f) ? 0 : static_cast<uint32_t>(60000.0f / r.bpm + 0.5f);
    return r;
}
