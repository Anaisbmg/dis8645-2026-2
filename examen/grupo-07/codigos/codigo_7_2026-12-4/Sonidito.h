// Sonidito.h
// Clase que se encarga del SONIDO del proyecto 3.
// No lee botones ni decide estados: main.cpp le avisa qué audio sonar
// (igual que Pantallita con la pantalla).
//
// créditos:
// - salida de audio I2S: biblioteca pico_audio_i2s de pico-extras
//   (Raspberry Pi, https://github.com/raspberrypi/pico-extras)
// - tarjeta SD: biblioteca no-OS-FatFS-SD-SPI-RPi-Pico de Carl John Kugler III
//   (sobre FatFs de ChaN); revisar sus licencias antes de entregar
//
// CÓMO FUNCIONA
// - Cada audio busca su archivo WAV en la tarjeta SD:
//     cuento1.wav, cuento2.wav, cuento3.wav
//     musica1.wav ... musica4.wav
//     mensaje.wav
//   El WAV tiene que ser mono, 16 bits, 22050 Hz.
// - Si el archivo no existe (o no hay tarjeta, o el formato no sirve), suena una
//   melodía PLACEHOLDER propia de ese audio, para que el proyecto siga funcionando.
// - El amplificador es un MAX98357A por I2S:
//   DIN -> GP22, BCLK -> GP14, LRC -> GP15 (LRC siempre es BCLK + 1)
// - La SD va por SPI1: SCK GP10, MOSI GP11, MISO GP12, CS GP13 (ver hw_config.c)
// - No bloquea: main.cpp tiene que llamar a actualizar() en cada vuelta del loop.
// - Si la pantalla se está redibujando (bloquea unos cientos de ms), el sonido se
//   corta. Por eso main llama al sonido DESPUÉS de dibujar.

#ifndef SONIDITO_H
#define SONIDITO_H

#include "pico/stdlib.h"
#include "pico/audio_i2s.h"
#include "ff.h"
#include <stdint.h>

// una nota de un sonido: frecuencia en Hz (0 = silencio) y cuánto dura
struct NotaSonidito {
  float frecuencia;
  uint16_t duracionMs;
};

// un sonido completo: una lista de notas
struct SonidoPlaceholder {
  const NotaSonidito* notas;
  int total;
};

// de dónde sale lo que suena en este momento
enum class ModoSonido { TONO, ARCHIVO };

class Sonidito {
  public:

  // --- configuración ---
  static constexpr uint8_t PIN_DATA = 22;   // GP22 -> DIN
  static constexpr uint8_t PIN_BCLK = 14;   // GP14 -> BCLK (LRC queda en GP15)

  // los WAV de la SD tienen que estar a esta frecuencia
  static constexpr uint32_t FRECUENCIA_MUESTREO = 22050;
  static constexpr uint16_t MUESTRAS_POR_BUFFER = 512;

  // 0.0 a 1.0. Se dejan bajos a propósito: el dispositivo es para infancias de 3 a 4 años
  static constexpr float VOLUMEN = 0.10f;           // melodías placeholder
  static constexpr float VOLUMEN_ARCHIVO = 0.25f;   // audios de la SD

  // cuántos audios hay (igual que TOTAL_CUENTOS y TOTAL_MUSICA de main)
  static constexpr int CUENTOS_DISPONIBLES = 3;
  static constexpr int MUSICAS_DISPONIBLES = 4;

  // --- lo que main puede leer ---
  // true mientras suena algún sonido
  bool sonando = false;
  // true si la tarjeta SD se montó bien al iniciar
  bool sdDisponible = false;

  // --- atributos internos (no modificar desde main.cpp) ---
  audio_buffer_pool_t* pool = nullptr;
  int16_t tablaSeno[256];
  uint32_t fase = 0;
  uint32_t pasoFase = 0;
  // sube y baja de a poco para evitar chasquidos
  float amplitud = 0.0f;
  // true mientras la nota actual no es un silencio
  bool tonoActivo = false;
  // melodía que está sonando y por cuál nota va
  const NotaSonidito* secuencia = nullptr;
  int totalNotas = 0;
  int notaActual = 0;
  uint32_t finNota = 0;
  NotaSonidito unaNota = {0.0f, 0};
  // archivo WAV que está sonando
  ModoSonido modo = ModoSonido::TONO;
  FIL archivo;
  bool archivoAbierto = false;
  uint32_t bytesRestantes = 0;

  // constructor: solo prepara el objeto; el hardware se inicia en iniciar()
  Sonidito();

  // inicia el I2S (PIO y DMA) y monta la tarjeta SD
  // IMPORTANTE: el audio se inicia ANTES que la SD, porque reserva el canal DMA 0
  void iniciar();

  // llamar en cada vuelta del loop (no bloquea)
  // avanza las notas, lee la SD y llena los buffers de audio
  void actualizar(uint32_t ahora);

  // --- los audios (posición: 0 = primero, igual que posCuento y posMusica) ---
  void reproducirCuento(int posicion);
  void reproducirMusica(int posicion);
  void reproducirMensaje();

  // corta lo que esté sonando
  void detener();

  // tono suelto (el "reproducirTono" que estaba declarado en main)
  void reproducirTono(float frecuencia, uint16_t duracionMs);

  private:
  // intenta tocar un WAV de la SD; false si no se pudo (entonces suena el placeholder)
  bool reproducirArchivo(const char* ruta);
  void cerrarArchivo();
  void reproducirSonido(const SonidoPlaceholder& sonido);
  void empezarNota(const NotaSonidito& nota, uint32_t ahora);
  void llenarBuffers();
  void llenarConTono(int16_t* muestras, uint32_t total);
  void llenarDesdeArchivo(int16_t* muestras, uint32_t total);
};

// ------------------------------------------------------------
// DECLARADO PARA DESPUÉS (no implementado)
// ------------------------------------------------------------
// - fin del audio: hoy "sonando" pasa a false cuando se envía el último pedazo
//   (unos 90 ms antes de que termine de sonar); main todavía no lo usa
//   bool audioTermino();
// - control de volumen definitivo (hoy son constantes)
// - grabación real: micrófono MAX4466 y guardar mensaje.wav en la SD

#endif