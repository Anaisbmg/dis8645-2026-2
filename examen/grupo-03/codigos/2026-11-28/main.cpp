#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "pico/stdlib.h"
#include "hardware/timer.h"

#include "multiplexor.h"
#include "potenciometros.h"
#include "boton.h"
#include "temporalidad.h"
#include "audios.h"
#include "amplificador.h"

namespace {
constexpr uint32_t FRECUENCIA_AUDIO = 22050;
constexpr size_t MUESTRAS_POR_BLOQUE = 256;
constexpr uint32_t INTERVALO_CONTROL_MS = 100;
constexpr uint32_t INTERVALO_BLOQUE_US =
    static_cast<uint32_t>((MUESTRAS_POR_BLOQUE * 1000000ULL) / FRECUENCIA_AUDIO);
constexpr int UMBRAL_CAMBIO = 2;

const Categoria categorias[4] = {
    ANFIBIOS, AVES, INSECTOS, MAMIFEROS
};
const char* nombres[4] = {
    "Anfibios", "Aves", "Insectos", "Mamiferos"
};

struct Voz {
    const Audio* audio = nullptr;
    size_t posicion = 0;
    bool reproduciendo = false;
    uint32_t siguienteSorteo = 0;
    ResultadoTemporal temporal{};
};

int diferenciaAbsoluta(int a, int b) {
    return (a > b) ? (a - b) : (b - a);
}

// Prepara un bloque de 256 muestras mezclando las cuatro voces.
// Las posiciones se confirman solamente si el bloque fue aceptado
// por el controlador I2S; asi no se pierden muestras si la cola esta llena.
bool producirMezcla(Amplificador& amplificador, Voz voces[4]) {
    int16_t mezcla[MUESTRAS_POR_BLOQUE] = {};
    size_t posicionesNuevas[4];
    bool sigueSonando[4];

    for (int c = 0; c < 4; ++c) {
        posicionesNuevas[c] = voces[c].posicion;
        sigueSonando[c] = voces[c].reproduciendo;
    }

    for (size_t i = 0; i < MUESTRAS_POR_BLOQUE; ++i) {
        int32_t suma = 0;
        int vocesActivas = 0;

        for (int c = 0; c < 4; ++c) {
            if (!sigueSonando[c] || voces[c].audio == nullptr) continue;

            if (posicionesNuevas[c] < voces[c].audio->cantidadMuestras) {
                suma += voces[c].audio->muestras[posicionesNuevas[c]];
                ++posicionesNuevas[c];
                ++vocesActivas;
            } else {
                sigueSonando[c] = false;
            }
        }

        // Promediar las voces activas evita saturar la salida
        // cuando coinciden varios sonidos.
        mezcla[i] = (vocesActivas > 0)
            ? static_cast<int16_t>(suma / vocesActivas)
            : 0;
    }

    if (!amplificador.enviarBloque(mezcla, MUESTRAS_POR_BLOQUE)) {
        return false;
    }

    for (int c = 0; c < 4; ++c) {
        voces[c].posicion = posicionesNuevas[c];
        voces[c].reproduciendo = sigueSonando[c] &&
            voces[c].audio != nullptr &&
            posicionesNuevas[c] < voces[c].audio->cantidadMuestras;
    }
    return true;
}
}

int main() {
    stdio_init_all();
    sleep_ms(1800);

    printf("\n========================================\n");
    printf("ECOS EN EXTINCION - SINTETIZADOR SONORO\n");
    printf("Pico 2W | PCM mono 16 bits | 22050 Hz\n");
    printf("========================================\n");
    printf("Multiplexor: S0=GP2 S1=GP3 S2=GP4 S3=GP5 COM=GP26/ADC0\n");
    printf("Boton: GP14 | MAX98357A: DIN=GP20 BCLK=GP18 LRC=GP19\n");

    iniciarMultiplexor();
    iniciarBoton();

    Amplificador amplificador(20, 18, 19);
    if (!amplificador.iniciar(FRECUENCIA_AUDIO)) {
        printf("ERROR: no se pudo iniciar I2S. Revisar pico-extras y MAX98357A.\n");
        while (true) sleep_ms(1000);
    }
    printf("Audio I2S iniciado correctamente.\n");

    Voz voces[4];
    int especieSeleccionada[4] = {-1, -1, -1, -1}; // La perilla devuelve 1, 2 o 3.
    int probabilidad[4] = {-1, -1, -1, -1};
    int tiempoAnterior = -1;

    bool encendida = true;
    uint32_t ultimaLecturaControl = 0;
    uint32_t ultimoBloqueAudio = 0;
    uint32_t ahora = to_ms_since_boot(get_absolute_time());
    srand(time_us_32());

    while (true) {
        ahora = to_ms_since_boot(get_absolute_time());

        if (botonEncendidoPresionado()) {
            encendida = !encendida;
            printf("Maquina %s\n", encendida ? "ENCENDIDA" : "APAGADA");
            if (!encendida) {
                for (int c = 0; c < 4; ++c) voces[c].reproduciendo = false;
            } else {
                for (int c = 0; c < 4; ++c) {
                    voces[c].siguienteSorteo = ahora + voces[c].temporal.intervaloMs;
                }
            }
        }

        // Leer controles a intervalos regulares, sin llenar el monitor serial.
        if (ahora - ultimaLecturaControl >= INTERVALO_CONTROL_MS) {
            ultimaLecturaControl = ahora;

            int tiempoLeido = convertirATempo(leerPerillaTempo());
            bool cambioTiempo = false;
            if (tiempoAnterior < 0 || diferenciaAbsoluta(tiempoLeido, tiempoAnterior) >= UMBRAL_CAMBIO) {
                tiempoAnterior = tiempoLeido;
                cambioTiempo = true;
                printf("Temporalidad global: %d/100\n", tiempoAnterior);
            }

            for (int c = 0; c < 4; ++c) {
                int especieLeida = convertirAEspecie(
                    leerPerillaEspecie(categorias[c]), especieSeleccionada[c]);
                int probabilidadLeida = convertirADensidad(
                    leerPerillaDensidad(categorias[c]));

                bool cambioEspecie = (especieLeida != especieSeleccionada[c]);
                bool cambioProbabilidad = (probabilidad[c] < 0) ||
                    (diferenciaAbsoluta(probabilidadLeida, probabilidad[c]) >= UMBRAL_CAMBIO);

                if (cambioEspecie) {
                    especieSeleccionada[c] = especieLeida;
                    voces[c].audio = obtenerAudio(
                        static_cast<uint8_t>(categorias[c]),
                        static_cast<uint8_t>(especieLeida - 1));
                    voces[c].posicion = 0;
                    voces[c].reproduciendo = false;
                }

                if (cambioProbabilidad) {
                    probabilidad[c] = probabilidadLeida;
                }

                if (cambioEspecie || cambioTiempo || voces[c].audio == nullptr) {
                    // La función temporalidad utiliza índices 0, 1 y 2.
                    // La conversión del potenciómetro entrega especies 1, 2 y 3.
                    voces[c].temporal = calcularTemporalidad(
                        categorias[c],
                        static_cast<uint8_t>(especieSeleccionada[c] - 1),
                        static_cast<uint8_t>(tiempoAnterior));
                    voces[c].siguienteSorteo = (voces[c].temporal.intervaloMs > 0)
                        ? ahora + voces[c].temporal.intervaloMs
                        : 0;
                }

                if (cambioEspecie || cambioProbabilidad || cambioTiempo) {
                    printf("%s | especie %d | probabilidad %d%% | indice %.1f | BPM %.1f | intervalo %lu ms\n",
                        nombres[c], especieSeleccionada[c], probabilidad[c],
                        voces[c].temporal.indice, voces[c].temporal.bpm,
                        static_cast<unsigned long>(voces[c].temporal.intervaloMs));
                }
            }
        }

        // Cada categoría tiene su propio reloj y sorteo.
        if (encendida) {
            for (int c = 0; c < 4; ++c) {
                const uint32_t intervalo = voces[c].temporal.intervaloMs;
                if (intervalo == 0 || probabilidad[c] <= 0 || voces[c].audio == nullptr) continue;

                if (static_cast<int32_t>(ahora - voces[c].siguienteSorteo) >= 0) {
                    voces[c].siguienteSorteo = ahora + intervalo;

                    // Una categoría no superpone una segunda copia de su audio.
                    if (!voces[c].reproduciendo && (rand() % 100) < probabilidad[c]) {
                        if (audioDisponible(voces[c].audio)) {
                            voces[c].posicion = 0;
                            voces[c].reproduciendo = true;
                            printf("Sonido: %s, especie %d\n", nombres[c], especieSeleccionada[c]);
                        }
                    }
                }
            }
        }

        // Generar bloques continuamente. El envío es no bloqueante:
        // si el DMA aún ocupa los buffers, se vuelve a intentar después.
        uint32_t ahoraUs = time_us_32();
        if (ahoraUs - ultimoBloqueAudio >= INTERVALO_BLOQUE_US) {
            if (producirMezcla(amplificador, voces)) {
                ultimoBloqueAudio = ahoraUs;
            }
        }

        sleep_ms(1);
    }
}
