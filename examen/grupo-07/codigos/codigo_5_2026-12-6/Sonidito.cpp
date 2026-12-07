// Sonidito.cpp
// Suena el audio que main.cpp le pide: el WAV de la tarjeta SD si existe,
// o una melodía placeholder si no.
//
// créditos:
// - salida I2S: pico_audio_i2s de pico-extras (Raspberry Pi)
// - tarjeta SD: no-OS-FatFS-SD-SPI-RPi-Pico (Carl John Kugler III) sobre FatFs (ChaN)

#include <stdio.h>
#include <string.h>
#include <math.h>
#include "Sonidito.h"
#include "f_util.h"
#include "hw_config.h"
#include "Grabadora.h"

// ------------------------------------------------------------
// MELODÍAS PLACEHOLDER (frecuencia en Hz, duración en ms; 0 Hz = silencio)
// Suenan solo si el WAV de ese audio no está en la SD.
// ------------------------------------------------------------

// cuentos: lentos
static const NotaSonidito CUENTO_1[] = {            // sube
  {262, 400}, {330, 400}, {392, 400}, {523, 700}
};
static const NotaSonidito CUENTO_2[] = {            // baja
  {523, 400}, {440, 400}, {392, 400}, {330, 400}, {262, 700}
};
static const NotaSonidito CUENTO_3[] = {            // se mece
  {330, 300}, {392, 300}, {330, 300}, {392, 300},
  {294, 300}, {349, 300}, {294, 300}, {349, 300}, {262, 700}
};

// música: más rápida
static const NotaSonidito MUSICA_1[] = {            // sube y baja
  {262, 150}, {330, 150}, {392, 150}, {523, 150},
  {392, 150}, {330, 150}, {262, 300}
};
static const NotaSonidito MUSICA_2[] = {            // una nota repetida
  {392, 150}, {0, 50}, {392, 150}, {0, 50}, {392, 150}, {0, 50}, {523, 400}
};
static const NotaSonidito MUSICA_3[] = {            // saltos
  {262, 120}, {523, 120}, {262, 120}, {523, 120},
  {330, 120}, {659, 120}, {330, 120}, {659, 120}, {392, 300}
};
static const NotaSonidito MUSICA_4[] = {            // escala cortita
  {262, 100}, {294, 100}, {330, 100}, {349, 100},
  {392, 100}, {440, 100}, {494, 100}, {523, 300}
};

// mensaje de la persona cuidadora: cálido y lento
static const NotaSonidito MENSAJE[] = {
  {392, 300}, {523, 300}, {659, 300}, {523, 300}, {784, 600}
};

#define TOTAL(arreglo) ((int)(sizeof(arreglo) / sizeof(arreglo[0])))

static const SonidoPlaceholder SONIDOS_CUENTOS[Sonidito::CUENTOS_DISPONIBLES] = {
  {CUENTO_1, TOTAL(CUENTO_1)},
  {CUENTO_2, TOTAL(CUENTO_2)},
  {CUENTO_3, TOTAL(CUENTO_3)}
};

static const SonidoPlaceholder SONIDOS_MUSICA[Sonidito::MUSICAS_DISPONIBLES] = {
  {MUSICA_1, TOTAL(MUSICA_1)},
  {MUSICA_2, TOTAL(MUSICA_2)},
  {MUSICA_3, TOTAL(MUSICA_3)},
  {MUSICA_4, TOTAL(MUSICA_4)}
};

static const SonidoPlaceholder SONIDO_MENSAJE = {MENSAJE, TOTAL(MENSAJE)};

// ------------------------------------------------------------
// LECTURA DEL ENCABEZADO WAV
// ------------------------------------------------------------
struct InfoWav {
  uint16_t formato = 0;      // 1 = PCM
  uint16_t canales = 0;
  uint32_t frecuencia = 0;
  uint16_t bits = 0;
  uint32_t inicioDatos = 0;  // dónde empiezan las muestras dentro del archivo
  uint32_t bytesDatos = 0;   // cuántos bytes de muestras hay
};

static uint32_t leer32(const uint8_t* p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static uint16_t leer16(const uint8_t* p) {
  return (uint16_t)(p[0] | (p[1] << 8));
}

// recorre los "chunks" del WAV (algunos programas agregan chunks extra antes de "data")
static bool leerEncabezadoWav(FIL* f, InfoWav& info) {
  UINT n = 0;
  uint8_t cab[12];
  if (f_read(f, cab, 12, &n) != FR_OK || n != 12 ||
      memcmp(cab, "RIFF", 4) != 0 || memcmp(cab + 8, "WAVE", 4) != 0) {
    return false;
  }

  bool tieneFmt = false;
  bool tieneData = false;
  while (!tieneData) {
    uint8_t ch[8];
    if (f_read(f, ch, 8, &n) != FR_OK || n != 8) break;
    uint32_t tam = leer32(ch + 4);

    if (memcmp(ch, "fmt ", 4) == 0 && tam >= 16) {
      uint8_t fmt[16];
      if (f_read(f, fmt, 16, &n) != FR_OK || n != 16) break;
      info.formato = leer16(fmt);
      info.canales = leer16(fmt + 2);
      info.frecuencia = leer32(fmt + 4);
      info.bits = leer16(fmt + 14);
      tieneFmt = true;
      uint32_t resto = (tam - 16) + (tam & 1);
      if (resto > 0) f_lseek(f, f_tell(f) + resto);
    } else if (memcmp(ch, "data", 4) == 0) {
      info.inicioDatos = f_tell(f);
      info.bytesDatos = tam;
      tieneData = true;
    } else {
      f_lseek(f, f_tell(f) + tam + (tam & 1));   // otro chunk: se salta
    }
  }
  return tieneFmt && tieneData;
}

// constructor
Sonidito::Sonidito() {
  // no toca el hardware: eso se hace en iniciar()
}

void Sonidito::iniciar() {
  // tabla de una vuelta de seno, para no calcular sinf() en cada muestra
  for (int i = 0; i < 256; i++) {
    tablaSeno[i] = (int16_t)(32767.0f * sinf(2.0f * 3.14159265f * i / 256.0f));
  }

  // formato: 16 bits, estéreo (se escribe la misma muestra en L y R)
  static audio_format_t formato;
  formato.sample_freq = FRECUENCIA_MUESTREO;
  formato.format = AUDIO_BUFFER_FORMAT_PCM_S16;
  formato.channel_count = 2;

  static audio_buffer_format_t formatoProductor;
  formatoProductor.format = &formato;
  formatoProductor.sample_stride = 4;   // 2 canales x 2 bytes

  // 4 buffers de 512 muestras: unos 90 ms de colchón si el loop se demora
  pool = audio_new_producer_pool(&formatoProductor, 4, MUESTRAS_POR_BUFFER);

  audio_i2s_config_t config;
  config.data_pin = PIN_DATA;
  config.clock_pin_base = PIN_BCLK;
  config.dma_channel = 0;
  config.pio_sm = 0;

  const audio_format_t* salida = audio_i2s_setup(&formato, &config);
  if (!salida) {
    panic("no se pudo iniciar el audio I2S\n");
  }
  audio_i2s_connect(pool);
  audio_i2s_set_enabled(true);

  // tarjeta SD (después del audio, para que el audio se quede con el DMA 0)
  sdDisponible = false;
  if (!sd_init_driver()) {
    printf("SD: no se pudo iniciar el driver; suenan las melodías placeholder\n");
    return;
  }
  sd_card_t* sd = sd_get_by_num(0);
  FRESULT fr = f_mount(&sd->fatfs, sd->pcName, 1);
  if (fr != FR_OK) {
    printf("SD: no se pudo montar (%s); suenan las melodías placeholder\n", FRESULT_str(fr));
    return;
  }
  sdDisponible = true;
  printf("SD: tarjeta lista\n");
}

// ------------------------------------------------------------
// MELODÍAS
// ------------------------------------------------------------
void Sonidito::reproducirSonido(const SonidoPlaceholder& sonido) {
  cerrarArchivo();
  uint32_t ahora = to_ms_since_boot(get_absolute_time());
  modo = ModoSonido::TONO;
  secuencia = sonido.notas;
  totalNotas = sonido.total;
  notaActual = 0;
  sonando = true;
  empezarNota(secuencia[0], ahora);
}

void Sonidito::empezarNota(const NotaSonidito& nota, uint32_t ahora) {
  if (nota.frecuencia > 0.0f) {
    // incremento de fase por muestra: frecuencia * 2^32 / frecuencia de muestreo
    pasoFase = (uint32_t)((double)nota.frecuencia * 4294967296.0 / FRECUENCIA_MUESTREO);
    tonoActivo = true;
  } else {
    tonoActivo = false;   // silencio
  }
  finNota = ahora + nota.duracionMs;
}

void Sonidito::actualizar(uint32_t ahora) {
  // melodías: pasa a la siguiente nota cuando termina la actual (sin esperas)
  if (modo == ModoSonido::TONO && sonando && (int32_t)(ahora - finNota) >= 0) {
    notaActual++;
    if (notaActual < totalNotas) {
      empezarNota(secuencia[notaActual], ahora);
    } else {
      sonando = false;
      tonoActivo = false;
      secuencia = nullptr;
    }
  }
  llenarBuffers();
}

// ------------------------------------------------------------
// ARCHIVOS WAV
// ------------------------------------------------------------
bool Sonidito::reproducirArchivo(const char* ruta) {
  if (!sdDisponible) return false;
  cerrarArchivo();

  if (f_open(&archivo, ruta, FA_READ) != FR_OK) {
    printf("SD: no se encontró %s\n", ruta);
    return false;
  }

  InfoWav info;
  if (!leerEncabezadoWav(&archivo, info) || info.formato != 1 || info.canales != 1 ||
      info.bits != 16 || info.frecuencia != FRECUENCIA_MUESTREO) {
    printf("SD: %s no es un WAV mono, 16 bits, %lu Hz\n", ruta, (unsigned long)FRECUENCIA_MUESTREO);
    f_close(&archivo);
    return false;
  }

  // por si el encabezado dice más bytes de los que hay
  uint32_t disponibles = f_size(&archivo) - info.inicioDatos;
  bytesRestantes = info.bytesDatos < disponibles ? info.bytesDatos : disponibles;
  f_lseek(&archivo, info.inicioDatos);

  archivoAbierto = true;
  modo = ModoSonido::ARCHIVO;
  secuencia = nullptr;
  tonoActivo = false;
  sonando = true;
  printf("SD: suena %s\n", ruta);
  return true;
}

void Sonidito::cerrarArchivo() {
  if (archivoAbierto) {
    f_close(&archivo);
    archivoAbierto = false;
  }
  bytesRestantes = 0;
}

// ------------------------------------------------------------
// BUFFERS DE AUDIO
// ------------------------------------------------------------
// llena todos los buffers libres; si no hay sonido, se llenan de silencio
// (así el I2S no se queda sin datos)
void Sonidito::llenarBuffers() {
  if (!pool) return;

  audio_buffer_t* buffer;
  while ((buffer = take_audio_buffer(pool, false)) != nullptr) {
    int16_t* muestras = (int16_t*)buffer->buffer->bytes;
    uint32_t total = buffer->max_sample_count;

    if (modo == ModoSonido::ARCHIVO && archivoAbierto) {
      llenarDesdeArchivo(muestras, total);
    } else {
      llenarConTono(muestras, total);
    }

    buffer->sample_count = total;
    give_audio_buffer(pool, buffer);
  }
}

void Sonidito::llenarConTono(int16_t* muestras, uint32_t total) {
  const float pasoRampa = VOLUMEN / 220.0f;   // ~10 ms para subir o bajar

  for (uint32_t i = 0; i < total; i++) {
    float objetivo = tonoActivo ? VOLUMEN : 0.0f;
    if (amplitud < objetivo) {
      amplitud += pasoRampa;
      if (amplitud > objetivo) amplitud = objetivo;
    } else if (amplitud > objetivo) {
      amplitud -= pasoRampa;
      if (amplitud < objetivo) amplitud = objetivo;
    }

    int16_t muestra = (int16_t)(tablaSeno[fase >> 24] * amplitud);
    muestras[2 * i]     = muestra;   // izquierdo
    muestras[2 * i + 1] = muestra;   // derecho
    if (tonoActivo) fase += pasoFase;
  }
}

void Sonidito::llenarDesdeArchivo(int16_t* muestras, uint32_t total) {
  static int16_t lectura[MUESTRAS_POR_BUFFER];

  // cuántos bytes se piden: un buffer completo o lo que quede del archivo
  uint32_t bytesPedidos = total * 2;
  if (bytesPedidos > bytesRestantes) bytesPedidos = bytesRestantes;

  UINT leidos = 0;
  if (bytesPedidos > 0) {
    if (f_read(&archivo, lectura, bytesPedidos, &leidos) != FR_OK) leidos = 0;
  }
  uint32_t muestrasLeidas = leidos / 2;

  if (leidos < bytesPedidos) bytesRestantes = 0;          // error o fin inesperado
  else bytesRestantes -= bytesPedidos;

  for (uint32_t i = 0; i < total; i++) {
    int16_t muestra = 0;   // si se acabó el archivo, se rellena con silencio
    if (i < muestrasLeidas) muestra = (int16_t)(lectura[i] * VOLUMEN_ARCHIVO);
    muestras[2 * i]     = muestra;   // izquierdo
    muestras[2 * i + 1] = muestra;   // derecho
  }

  // se envió el último pedazo: el audio terminó
  if (bytesRestantes == 0) {
    cerrarArchivo();
    modo = ModoSonido::TONO;
    tonoActivo = false;
    amplitud = 0.0f;
    sonando = false;
  }
}

// ------------------------------------------------------------
// LOS AUDIOS
// ------------------------------------------------------------
void Sonidito::reproducirCuento(int posicion) {
  if (posicion < 0 || posicion >= CUENTOS_DISPONIBLES) return;
  char ruta[32];
  snprintf(ruta, sizeof(ruta), "0:/cuento%d.wav", posicion + 1);
  if (reproducirArchivo(ruta)) return;
  printf("suena la melodía placeholder del cuento %d\n", posicion + 1);
  reproducirSonido(SONIDOS_CUENTOS[posicion]);
}

void Sonidito::reproducirMusica(int posicion) {
  if (posicion < 0 || posicion >= MUSICAS_DISPONIBLES) return;
  char ruta[32];
  snprintf(ruta, sizeof(ruta), "0:/musica%d.wav", posicion + 1);
  if (reproducirArchivo(ruta)) return;
  printf("suena la melodía placeholder de música %d\n", posicion + 1);
  reproducirSonido(SONIDOS_MUSICA[posicion]);
}

void Sonidito::reproducirMensaje() {
  if (reproducirArchivo(Grabadora::ARCHIVO_MENSAJE)) return;
  printf("suena la melodía placeholder del mensaje\n");
  reproducirSonido(SONIDO_MENSAJE);
}

void Sonidito::detener() {
  cerrarArchivo();
  modo = ModoSonido::TONO;
  sonando = false;
  tonoActivo = false;
  secuencia = nullptr;
}

void Sonidito::reproducirTono(float frecuencia, uint16_t duracionMs) {
  unaNota.frecuencia = frecuencia;
  unaNota.duracionMs = duracionMs;
  static SonidoPlaceholder suelto;
  suelto.notas = &unaNota;
  suelto.total = 1;
  reproducirSonido(suelto);
}