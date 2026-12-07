// Grabadora.h
// Clase que se encarga de GRABAR el mensaje de la persona cuidadora.
// No lee botones ni decide estados: main.cpp le avisa cuándo empezar y cuándo terminar
// (igual que Pantallita con la pantalla y Sonidito con el sonido).
//
// créditos:
// - tarjeta SD: no-OS-FatFS-SD-SPI-RPi-Pico de Carl John Kugler III sobre FatFs (ChaN)
//
// CÓMO FUNCIONA
// - El micrófono es un MAX4466 conectado al ADC de la Pico (GP26 = ADC0).
// - El ADC muestrea solo, a 22050 Hz, y el DMA va dejando las muestras en un buffer
//   circular. Así no se pierden muestras aunque main se demore (por ejemplo cuando
//   la pantalla se redibuja). actualizar() pasa lo que haya a la tarjeta SD.
// - El audio se guarda como WAV mono, 16 bits, 22050 Hz: el mismo formato que
//   Sonidito sabe reproducir.
// - SOLO HAY UN MENSAJE: ARCHIVO_MENSAJE. La grabación nueva se escribe primero en
//   un archivo temporal; el mensaje anterior solo se reemplaza cuando la nueva
//   terminó bien. Si algo falla, el anterior queda intacto.
//
// CABLEADO (MAX4466)
//   VCC -> 3V3 (pin 36)   NUNCA a 5V: la salida queda en la mitad de VCC
//                         y el ADC de la Pico solo aguanta hasta 3.3 V
//   GND -> AGND (pin 33) o cualquier GND
//   OUT -> GP26 (pin 31)

#ifndef GRABADORA_H
#define GRABADORA_H

#include "pico/stdlib.h"
#include "ff.h"
#include <stdint.h>

class Grabadora {
  public:

  // --- configuración ---
  // nombre del mensaje. OJO: "mensajito" tiene 9 letras; si FatFs está en modo
  // de nombres cortos (8.3) la grabación falla con FR_INVALID_NAME.
  // En ese caso usar "0:/mensaje.wav" (aquí y en nada más: Sonidito lo lee de aquí)
  static constexpr const char* ARCHIVO_MENSAJE   = "0:/mensajito.wav";
  static constexpr const char* ARCHIVO_TEMPORAL  = "0:/mensaje.tmp";
  static constexpr const char* ARCHIVO_RESPALDO  = "0:/mensaje.bak";

  static constexpr uint8_t  PIN_MICROFONO = 26;     // GP26 = ADC0
  static constexpr uint32_t FRECUENCIA_MUESTREO = 22050;

  // ganancia digital extra (1 = ninguna). Subir solo si la grabación sale muy bajita
  // y la ruedita del MAX4466 ya está alta
  static constexpr int GANANCIA_DIGITAL = 1;

    // cada cuántas muestras se imprime el nivel (4096 = unos 190 ms)
  static constexpr uint32_t MUESTRAS_POR_NIVEL = 4096;

  // para mostrar también dB SPL aproximados: dB SPL = dBFS + CALIBRACION_DB
  // 0 = no se muestran (ver explicación en la respuesta)
  static constexpr float CALIBRACION_DB = 0.0f;

  // --- lo que main puede leer ---
  // true mientras se está grabando
  bool grabando = false;
  // cuántas muestras se perdieron en la última grabación (idealmente 0)
  uint32_t muestrasPerdidas = 0;

  // --- atributos internos (no modificar desde main.cpp) ---
  int canalDMA = -1;
  FIL archivo;
  uint32_t lectura = 0;        // por dónde va leyendo main en el buffer circular
  uint32_t bytesDatos = 0;     // bytes de audio escritos en el archivo
  int32_t dcQ8 = 0;            // nivel de reposo del micrófono (para quitarlo)
  bool errorEscritura = false;

  uint64_t sumaCuadrados = 0;   // para el nivel promedio (RMS)
  uint32_t muestrasNivel = 0;
  int32_t picoNivel = 0;

  // constructor: solo prepara el objeto; el hardware se inicia en iniciar()
  Grabadora();

  // prepara el ADC y reserva un canal DMA
  // IMPORTANTE: llamar DESPUÉS de sonido.iniciar() (el audio reserva el DMA 0 y
  // la SD se monta ahí)
  void iniciar();

  // true si el mensaje ya existe en la tarjeta (sirve al encender)
  bool hayMensaje();

  // abre el archivo temporal y empieza a capturar; false si no se pudo
  // (sin tarjeta, nombre inválido, etc.). No toca el mensaje anterior.
  bool empezar();

  // llamar en cada vuelta del loop (no bloquea mucho): pasa las muestras a la SD
  void actualizar();

  // termina la captura, cierra el archivo y recién ahí reemplaza el mensaje anterior
  // devuelve true si el mensaje nuevo quedó guardado
  bool terminar();

  // descarta la grabación en curso y conserva el mensaje anterior
  void cancelar();

  private:
  uint32_t indiceEscritura();
  void escribirMuestras(uint32_t cuantas);
  void pararCaptura();
  bool reemplazarMensaje();
  void imprimirNivel();
};

// ------------------------------------------------------------
// DECLARADO PARA DESPUÉS (no implementado)
// ------------------------------------------------------------
// - filtros de ruido y control automático de volumen
// - descartar grabaciones demasiado cortas (un toque sin querer)

#endif