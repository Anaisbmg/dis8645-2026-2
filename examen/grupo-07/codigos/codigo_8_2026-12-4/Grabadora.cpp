// Grabadora.cpp
// Graba el micrófono MAX4466 en un WAV de la tarjeta SD.
//
// créditos:
// - tarjeta SD: no-OS-FatFS-SD-SPI-RPi-Pico (Carl John Kugler III) sobre FatFs (ChaN)

#include <stdio.h>
#include <string.h>
#include "Grabadora.h"
#include "f_util.h"
#include "hardware/adc.h"
#include "hardware/dma.h"

// buffer circular que llena el DMA
// el tamaño tiene que ser potencia de 2 y el buffer tiene que estar alineado
// a su tamaño en bytes (así el DMA puede "dar la vuelta" solo)
static const uint32_t TAM_ANILLO = 32768;          // muestras (unos 1.5 segundos)
static const uint32_t ANILLO_BITS = 16;            // 2^16 bytes = 32768 muestras x 2
static const uint32_t MASCARA = TAM_ANILLO - 1;
static uint16_t anillo[TAM_ANILLO] __attribute__((aligned(65536)));

// cuántas muestras se pasan a la SD de una vez
static const uint32_t BLOQUE = 1024;
static int16_t bloque[BLOQUE];

// el DMA se programa para un poco más del máximo de 60 segundos
static const uint32_t MUESTRAS_MAXIMAS = Grabadora::FRECUENCIA_MUESTREO * 65;

// ------------------------------------------------------------
// ENCABEZADO WAV (44 bytes)
// ------------------------------------------------------------
static void poner16(uint8_t* p, uint16_t v) {
  p[0] = (uint8_t)(v & 0xFF);
  p[1] = (uint8_t)(v >> 8);
}
static void poner32(uint8_t* p, uint32_t v) {
  p[0] = (uint8_t)(v & 0xFF);
  p[1] = (uint8_t)((v >> 8) & 0xFF);
  p[2] = (uint8_t)((v >> 16) & 0xFF);
  p[3] = (uint8_t)((v >> 24) & 0xFF);
}

// escribe el encabezado en la posición actual del archivo
// se escribe al empezar (con tamaño 0) y se reescribe al terminar (con el tamaño real)
static FRESULT escribirEncabezado(FIL* f, uint32_t bytesDatos) {
  uint8_t cab[44];
  memcpy(cab, "RIFF", 4);
  poner32(cab + 4, 36 + bytesDatos);
  memcpy(cab + 8, "WAVE", 4);
  memcpy(cab + 12, "fmt ", 4);
  poner32(cab + 16, 16);                                   // tamaño del chunk fmt
  poner16(cab + 20, 1);                                    // PCM
  poner16(cab + 22, 1);                                    // mono
  poner32(cab + 24, Grabadora::FRECUENCIA_MUESTREO);       // frecuencia
  poner32(cab + 28, Grabadora::FRECUENCIA_MUESTREO * 2);   // bytes por segundo
  poner16(cab + 32, 2);                                    // bytes por muestra
  poner16(cab + 34, 16);                                   // bits
  memcpy(cab + 36, "data", 4);
  poner32(cab + 40, bytesDatos);

  UINT escritos = 0;
  FRESULT fr = f_write(f, cab, 44, &escritos);
  if (fr == FR_OK && escritos != 44) fr = FR_DISK_ERR;
  return fr;
}

// constructor
Grabadora::Grabadora() {
  // no toca el hardware: eso se hace en iniciar()
}

void Grabadora::iniciar() {
  adc_init();
  adc_gpio_init(PIN_MICROFONO);
  adc_select_input(0);                       // GP26 = ADC0
  // el ADC avisa al DMA en cada muestra (sin recortar a 8 bits)
  adc_fifo_setup(true, true, 1, false, false);
  // frecuencia = 48 MHz / (1 + divisor)
  adc_set_clkdiv(48000000.0f / FRECUENCIA_MUESTREO - 1.0f);

  canalDMA = dma_claim_unused_channel(true);
}

bool Grabadora::hayMensaje() {
  FILINFO info;
  // más de 44 bytes = tiene el encabezado y al menos un poco de audio
  return f_stat(ARCHIVO_MENSAJE, &info) == FR_OK && info.fsize > 44;
}

// ------------------------------------------------------------
// GRABACIÓN
// ------------------------------------------------------------
bool Grabadora::empezar() {
  if (grabando || canalDMA < 0) return false;

  // si quedó un temporal viejo (por ejemplo, se cortó la luz), se descarta
  f_unlink(ARCHIVO_TEMPORAL);

  FRESULT fr = f_open(&archivo, ARCHIVO_TEMPORAL, FA_WRITE | FA_CREATE_ALWAYS);
  if (fr != FR_OK) {
    printf("Grabadora: no se pudo crear %s (%s)\n", ARCHIVO_TEMPORAL, FRESULT_str(fr));
    return false;
  }
  fr = escribirEncabezado(&archivo, 0);
  if (fr != FR_OK) {
    printf("Grabadora: no se pudo escribir el encabezado (%s)\n", FRESULT_str(fr));
    f_close(&archivo);
    f_unlink(ARCHIVO_TEMPORAL);
    return false;
  }

  bytesDatos = 0;
  lectura = 0;
  muestrasPerdidas = 0;
  errorEscritura = false;
  dcQ8 = 2048 << 8;     // el micrófono descansa cerca de la mitad del rango (2048 de 4095)

  // DMA: del ADC al buffer circular, de a 16 bits, dando la vuelta solo
  dma_channel_config c = dma_channel_get_default_config(canalDMA);
  channel_config_set_transfer_data_size(&c, DMA_SIZE_16);
  channel_config_set_read_increment(&c, false);
  channel_config_set_write_increment(&c, true);
  channel_config_set_dreq(&c, DREQ_ADC);
  channel_config_set_ring(&c, true, ANILLO_BITS);   // true = el ring es de escritura
  dma_channel_configure(canalDMA, &c, anillo, &adc_hw->fifo, MUESTRAS_MAXIMAS, false);

  adc_run(false);
  adc_fifo_drain();
  dma_channel_start(canalDMA);
  adc_run(true);

  grabando = true;
  return true;
}

// índice (0 a TAM_ANILLO - 1) donde el DMA va a escribir la próxima muestra
uint32_t Grabadora::indiceEscritura() {
  return ((dma_channel_hw_addr(canalDMA)->write_addr - (uint32_t)anillo) >> 1) & MASCARA;
}

// convierte "cuantas" muestras del buffer circular a 16 bits con signo,
// les quita el nivel de reposo y las escribe en el archivo
void Grabadora::escribirMuestras(uint32_t cuantas) {
  for (uint32_t i = 0; i < cuantas; i++) {
    int32_t v = anillo[(lectura + i) & MASCARA] & 0x0FFF;   // 12 bits (0 a 4095)

    // el nivel de reposo se va siguiendo despacio y se resta (así queda centrado en 0)
    dcQ8 += (((int32_t)v << 8) - dcQ8) >> 12;
    int32_t s = ((((int32_t)v << 8) - dcQ8) >> 4) * GANANCIA_DIGITAL;   // 12 -> 16 bits

    if (s > 32767) s = 32767;
    if (s < -32768) s = -32768;
    bloque[i] = (int16_t)s;
  }
  lectura = (lectura + cuantas) & MASCARA;

  if (errorEscritura) return;   // ya falló: se sigue leyendo pero no se escribe más

  UINT escritos = 0;
  FRESULT fr = f_write(&archivo, bloque, cuantas * 2, &escritos);
  if (fr != FR_OK || escritos != cuantas * 2) {
    errorEscritura = true;
    printf("Grabadora: error al escribir en la SD (%s)\n", FRESULT_str(fr));
    return;
  }
  bytesDatos += escritos;
}

void Grabadora::actualizar() {
  if (!grabando) return;

  uint32_t escritura = indiceEscritura();
  uint32_t disponibles = (escritura - lectura) & MASCARA;

  // si el DMA casi alcanzó a la lectura, se pierden muestras viejas
  if (disponibles > TAM_ANILLO - 2 * BLOQUE) {
    uint32_t saltar = disponibles - BLOQUE;
    muestrasPerdidas += saltar;
    lectura = (lectura + saltar) & MASCARA;
    disponibles = BLOQUE;
  }

  // un bloque por vuelta: así main sigue leyendo los botones sin demoras largas
  if (disponibles >= BLOQUE) {
    escribirMuestras(BLOQUE);
  }
}

void Grabadora::pararCaptura() {
  adc_run(false);
  dma_channel_abort(canalDMA);
  adc_fifo_drain();
}

bool Grabadora::terminar() {
  if (!grabando) return false;

  pararCaptura();
  grabando = false;

  // lo que quedó en el buffer sin escribir
  uint32_t resto = (indiceEscritura() - lectura) & MASCARA;
  while (resto > 0) {
    uint32_t n = resto > BLOQUE ? BLOQUE : resto;
    escribirMuestras(n);
    resto -= n;
  }

  // se reescribe el encabezado con el tamaño real
  FRESULT fr = FR_OK;
  if (!errorEscritura) {
    fr = f_lseek(&archivo, 0);
    if (fr == FR_OK) fr = escribirEncabezado(&archivo, bytesDatos);
  }
  FRESULT frCierre = f_close(&archivo);

  if (errorEscritura || fr != FR_OK || frCierre != FR_OK || bytesDatos == 0) {
    printf("Grabadora: la grabación no se pudo guardar; se conserva el mensaje anterior\n");
    f_unlink(ARCHIVO_TEMPORAL);
    return false;
  }

  if (muestrasPerdidas > 0) {
    printf("Grabadora: aviso, se perdieron %lu muestras\n", (unsigned long)muestrasPerdidas);
  }
  printf("Grabadora: %.1f segundos grabados\n",
         (double)bytesDatos / (FRECUENCIA_MUESTREO * 2));

  return reemplazarMensaje();
}

// el temporal pasa a ser el mensaje; el anterior se borra solo si todo salió bien
bool Grabadora::reemplazarMensaje() {
  FILINFO info;
  bool habiaAnterior = (f_stat(ARCHIVO_MENSAJE, &info) == FR_OK);

  if (habiaAnterior) {
    f_unlink(ARCHIVO_RESPALDO);   // por si quedó uno viejo
    FRESULT fr = f_rename(ARCHIVO_MENSAJE, ARCHIVO_RESPALDO);
    if (fr != FR_OK) {
      printf("Grabadora: no se pudo apartar el mensaje anterior (%s)\n", FRESULT_str(fr));
      f_unlink(ARCHIVO_TEMPORAL);
      return false;
    }
  }

  FRESULT fr = f_rename(ARCHIVO_TEMPORAL, ARCHIVO_MENSAJE);
  if (fr != FR_OK) {
    printf("Grabadora: no se pudo guardar %s (%s)\n", ARCHIVO_MENSAJE, FRESULT_str(fr));
    // se devuelve el anterior a su lugar
    if (habiaAnterior) f_rename(ARCHIVO_RESPALDO, ARCHIVO_MENSAJE);
    f_unlink(ARCHIVO_TEMPORAL);
    return false;
  }

  if (habiaAnterior) f_unlink(ARCHIVO_RESPALDO);
  return true;
}

void Grabadora::cancelar() {
  if (!grabando) return;
  pararCaptura();
  grabando = false;
  f_close(&archivo);
  f_unlink(ARCHIVO_TEMPORAL);
  printf("Grabadora: grabación cancelada; se conserva el mensaje anterior\n");
}