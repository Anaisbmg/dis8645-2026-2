#include "amplificador.h"

#include <cstring>
#include "pico/audio_i2s.h"

namespace {
constexpr uint32_t TAMANO_BLOQUE = 256;
constexpr uint32_t CANTIDAD_BLOQUES = 3;
constexpr uint8_t CANAL_DMA_I2S = 0;
constexpr uint8_t MAQUINA_PIO_I2S = 0;

audio_buffer_pool_t* grupoBuffers = nullptr;
audio_format_t formatoAudio = {};
audio_buffer_format_t formatoBuffer = {};
}

Amplificador::Amplificador(uint8_t din, uint8_t bclk, uint8_t lrc)
    : pinDIN(din),
      pinBCLK(bclk),
      pinLRC(lrc),
      frecuenciaMuestreo(22050),
      iniciado(false),
      activo(false) {
}

bool Amplificador::iniciar(uint32_t frecuencia) {
    if (iniciado) return true;
    if (frecuencia == 0 || pinLRC != pinBCLK + 1) return false;
    if (pinDIN == pinBCLK || pinDIN == pinLRC) return false;

    frecuenciaMuestreo = frecuencia;

    // La salida se configura en estereo porque el controlador I2S
    // de pico-extras trabaja de forma nativa con cuadros L/R.
    // La fuente de nuestras especies sigue siendo mono: enviarBloque
    // duplica cada muestra a ambos canales.
    formatoAudio.format = AUDIO_BUFFER_FORMAT_PCM_S16;
    formatoAudio.sample_freq = frecuenciaMuestreo;
    formatoAudio.channel_count = 2;

    formatoBuffer.format = &formatoAudio;
    formatoBuffer.sample_stride = 2 * sizeof(int16_t);

    grupoBuffers = audio_new_producer_pool(
        &formatoBuffer,
        CANTIDAD_BLOQUES,
        TAMANO_BLOQUE
    );
    if (grupoBuffers == nullptr) return false;

    audio_i2s_config_t configuracion = {};
    configuracion.data_pin = pinDIN;
    configuracion.clock_pin_base = pinBCLK;
    configuracion.dma_channel = CANAL_DMA_I2S;
    configuracion.pio_sm = MAQUINA_PIO_I2S;

    if (audio_i2s_setup(&formatoAudio, &configuracion) == nullptr) {
        grupoBuffers = nullptr;
        return false;
    }

    if (!audio_i2s_connect(grupoBuffers)) {
        grupoBuffers = nullptr;
        return false;
    }

    audio_i2s_set_enabled(true);
    iniciado = true;
    activo = true;
    return true;
}

bool Amplificador::enviarBloque(const int16_t* muestras, size_t cantidad) {
    if (!iniciado || !activo || muestras == nullptr) return false;
    if (cantidad == 0 || cantidad > TAMANO_BLOQUE) return false;

    // false = no bloquear. El main volvera a intentarlo cuando
    // el DMA haya liberado uno de los bloques disponibles.
    audio_buffer_t* bloque = take_audio_buffer(grupoBuffers, false);
    if (bloque == nullptr) return false;
    if (cantidad > bloque->max_sample_count) {
        give_audio_buffer(grupoBuffers, bloque);
        return false;
    }

    // Cada cuadro contiene dos muestras: izquierda y derecha.
    int16_t* salida = reinterpret_cast<int16_t*>(bloque->buffer->bytes);
    for (size_t i = 0; i < cantidad; ++i) {
        salida[i * 2] = muestras[i];
        salida[i * 2 + 1] = muestras[i];
    }

    bloque->sample_count = static_cast<decltype(bloque->sample_count)>(cantidad);
    give_audio_buffer(grupoBuffers, bloque);
    return true;
}

void Amplificador::detener() {
    if (!iniciado || !activo) return;
    audio_i2s_set_enabled(false);
    activo = false;
}

void Amplificador::reanudar() {
    if (!iniciado || activo) return;
    audio_i2s_set_enabled(true);
    activo = true;
}

bool Amplificador::estaIniciado() const {
    return iniciado;
}
