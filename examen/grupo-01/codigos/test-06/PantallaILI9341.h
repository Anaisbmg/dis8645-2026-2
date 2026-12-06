// =============================================================
//  PantallaILI9341.h  -  controlador de la pantalla tft 2,4" (spi)
// =============================================================
//  modulo de afel de 240 x 320 con tactil. se usa acostada (320 de ancho
//  y 240 de alto) porque las lineas de circulos se mueven de lado.
//  el tactil (xpt2046) no se usa
//
//  todo se dibuja primero en una copia de la imagen y despues se envia
//  completa. asi la pantalla no parpadea mientras se dibuja
//
//  la copia guarda un numero de color por pixel (0 a 255) y no el color
//  completo: ocupa 75 kb en vez de 150 kb. una "paleta" dice que color
//  real es cada numero, y se traduce fila por fila al enviar. como la
//  interfaz usa pocos colores (negro, blanco y los de los efectos),
//  256 alcanzan de sobra
//
//  conexion (mismos pines que la st7789 de test-04):
//    pantalla   daisy seed
//    vcc        3v3 digital
//    gnd        gnd
//    cs         d7
//    reset      d12
//    dc         d11
//    sdi(mosi)  d10
//    sck        d8
//    led        3v3 digital (luz de fondo siempre encendida)
//    sdo(miso)  sin conectar (la pantalla no necesita responder)
// =============================================================
#pragma once
#include "daisy_seed.h"
#include "util/oled_fonts.h"

constexpr int PANTALLA_ANCHO = 320;
constexpr int PANTALLA_ALTO  = 240;

// orientacion (registro 0x36 "madctl"): 0x28 = acostada. si la imagen
// sale de cabeza, probar con 0xe8. si el rojo y el azul salen cambiados,
// quitar el 0x08 (0x20 o 0xe0)
constexpr uint8_t PANTALLA_ORIENTACION = 0x28;

// color rgb565 (5 bits rojo, 6 verde, 5 azul) con los bytes en el orden
// que espera la pantalla. es constexpr para que se calcule al compilar
constexpr uint16_t Color565(uint8_t rojo, uint8_t verde, uint8_t azul)
{
    return (uint16_t)(((rojo & 0xF8) | (verde >> 5))
                      | ((((verde & 0x1C) << 3) | (azul >> 3)) << 8));
}

class PantallaILI9341
{
  public:
    daisy::SpiHandle spi;
    daisy::GPIO      pinCS, pinDC, pinReset;

    uint8_t* imagen; // copia de la imagen: un numero de color por pixel

    // la paleta: rojo, verde y azul (0 a 255) de cada numero de color
    uint8_t paletaRojo[256];
    uint8_t paletaVerde[256];
    uint8_t paletaAzul[256];

    // una fila ya traducida a colores reales, lista para enviar
    uint16_t fila[PANTALLA_ANCHO];

    bool Iniciar(uint8_t* memoriaImagen);

    // dice que color real tiene el numero "indice"
    void DefinirColor(uint8_t indice, uint8_t rojo, uint8_t verde, uint8_t azul);

    // ---- dibujo en la copia de la imagen (color = numero de la paleta) ----
    void Limpiar();
    void Rectangulo(int x, int y, int ancho, int alto, uint8_t color);
    void Circulo(int centroX, int centroY, int radio, uint8_t color);
    void Texto(int            x,
               int            y,
               const char*    texto,
               const FontDef& fuente,
               uint8_t        color);

    // ---- envio a la pantalla ----
    // brillo: 0 = todo negro, 1 = colores completos. se usa para el
    // desvanecer entre vistas, sin tener que volver a dibujar
    void EnviarTodo(float brillo);

    bool Recortar(int& x, int& y, int& ancho, int& alto);
    void Comando(uint8_t comando, const uint8_t* datos, size_t cantidad);
    void Ventana(uint8_t comando, int desde, int hasta);
};
