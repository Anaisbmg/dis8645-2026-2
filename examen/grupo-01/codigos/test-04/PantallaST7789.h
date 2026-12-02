#pragma once
#include "daisy_seed.h"
#include "util/oled_fonts.h"
#include <string.h>

// ---------------------------------------------------------------------------
// driver para pantalla tft st7789 de 240 x 240 por spi (modulo de 8 pines)
//
// todo se dibuja primero en una copia de la imagen (buffer en la sdram) y
// despues se envian solo los rectangulos que cambiaron. asi no parpadea.
// ---------------------------------------------------------------------------

#define PANTALLA_ANCHO 240
#define PANTALLA_ALTO 240

// color rgb565 con los bytes en el orden que espera la pantalla
constexpr uint16_t Color565(uint8_t r, uint8_t g, uint8_t b)
{
    return (uint16_t)(((r & 0xF8) | (g >> 5))
                      | ((((g & 0x1C) << 3) | (b >> 3)) << 8));
}

class PantallaST7789
{
  public:
    // funcion que se llama entre filas enviadas, para no detener otras tareas
    typedef void (*FuncionEspera)();

    bool Init(daisy::Pin    pin_sck,
              daisy::Pin    pin_mosi,
              daisy::Pin    pin_cs,
              daisy::Pin    pin_dc,
              daisy::Pin    pin_rst,
              uint16_t*     buffer,
              FuncionEspera espera)
    {
        buffer_ = buffer;
        espera_ = espera;

        cs_.Init(pin_cs, daisy::GPIO::Mode::OUTPUT);
        dc_.Init(pin_dc, daisy::GPIO::Mode::OUTPUT);
        rst_.Init(pin_rst, daisy::GPIO::Mode::OUTPUT);
        cs_.Write(true);

        daisy::SpiHandle::Config cfg;
        cfg.periph    = daisy::SpiHandle::Config::Peripheral::SPI_1;
        cfg.mode      = daisy::SpiHandle::Config::Mode::MASTER;
        cfg.direction = daisy::SpiHandle::Config::Direction::TWO_LINES_TX_ONLY;
        cfg.nss       = daisy::SpiHandle::Config::NSS::SOFT;
        cfg.datasize  = 8;
        // 12,5 mhz. si la imagen sale con errores, probar con PS_4
        cfg.baud_prescaler  = daisy::SpiHandle::Config::BaudPrescaler::PS_4;
        cfg.clock_polarity  = daisy::SpiHandle::Config::ClockPolarity::LOW;
        cfg.clock_phase     = daisy::SpiHandle::Config::ClockPhase::ONE_EDGE;
        cfg.pin_config.sclk = pin_sck;
        cfg.pin_config.mosi = pin_mosi;
        cfg.pin_config.miso = daisy::Pin(); // la pantalla no responde
        cfg.pin_config.nss  = daisy::Pin(); // cs se maneja a mano
        if(spi_.Init(cfg) != daisy::SpiHandle::Result::OK)
            return false;

        // reinicio
        rst_.Write(false);
        daisy::System::Delay(20);
        rst_.Write(true);
        daisy::System::Delay(150);

        Comando(0x01); // software reset
        daisy::System::Delay(150);
        Comando(0x11); // salir de reposo
        daisy::System::Delay(120);
        const uint8_t formato = 0x55; // 16 bits por pixel
        Comando(0x3A, &formato, 1);
        const uint8_t orientacion = 0x00;
        Comando(0x36, &orientacion, 1);
        Comando(0x21); // inversion (los paneles ips la necesitan)
        Comando(0x13); // modo normal

        Limpiar();
        EnviarTodo();
        Comando(0x29); // encender imagen
        return true;
    }

    // ---- dibujo en el buffer ----

    void Limpiar()
    {
        memset(buffer_, 0, PANTALLA_ANCHO * PANTALLA_ALTO * sizeof(uint16_t));
    }

    void Rectangulo(int x, int y, int ancho, int alto, uint16_t color)
    {
        if(!Recortar(x, y, ancho, alto))
            return;
        for(int j = y; j < y + alto; j++)
            for(int i = x; i < x + ancho; i++)
                buffer_[j * PANTALLA_ANCHO + i] = color;
    }

    void Circulo(int cx, int cy, int radio, uint16_t color)
    {
        for(int j = -radio; j <= radio; j++)
            for(int i = -radio; i <= radio; i++)
                if(i * i + j * j <= radio * radio + radio / 2)
                    Rectangulo(cx + i, cy + j, 1, 1, color);
    }

    void Texto(int            x,
               int            y,
               const char*    texto,
               const FontDef& fuente,
               int            escala,
               uint16_t       color)
    {
        for(; *texto; texto++, x += fuente.FontWidth * escala)
        {
            if(*texto < 32 || *texto > 126)
                continue;
            for(int j = 0; j < fuente.FontHeight; j++)
            {
                uint16_t bits
                    = fuente.data[(*texto - 32) * fuente.FontHeight + j];
                for(int i = 0; i < fuente.FontWidth; i++)
                    if(bits & (0x8000 >> i))
                        Rectangulo(x + i * escala,
                                   y + j * escala,
                                   escala,
                                   escala,
                                   color);
            }
        }
    }

    // ---- envio a la pantalla ----

    void Enviar(int x, int y, int ancho, int alto)
    {
        if(!Recortar(x, y, ancho, alto))
            return;
        Ventana(0x2A, x, x + ancho - 1);
        Ventana(0x2B, y, y + alto - 1);
        Comando(0x2C);

        dc_.Write(true);
        cs_.Write(false);
        for(int j = y; j < y + alto; j++)
        {
            spi_.BlockingTransmit((uint8_t*)&buffer_[j * PANTALLA_ANCHO + x],
                                  ancho * sizeof(uint16_t));
            if(espera_)
                espera_();
        }
        cs_.Write(true);
    }

    void EnviarTodo() { Enviar(0, 0, PANTALLA_ANCHO, PANTALLA_ALTO); }

  private:
    bool Recortar(int& x, int& y, int& ancho, int& alto)
    {
        if(x < 0)
        {
            ancho += x;
            x = 0;
        }
        if(y < 0)
        {
            alto += y;
            y = 0;
        }
        if(x + ancho > PANTALLA_ANCHO)
            ancho = PANTALLA_ANCHO - x;
        if(y + alto > PANTALLA_ALTO)
            alto = PANTALLA_ALTO - y;
        return ancho > 0 && alto > 0;
    }

    void Comando(uint8_t comando, const uint8_t* datos = nullptr, size_t n = 0)
    {
        cs_.Write(false);
        dc_.Write(false);
        spi_.BlockingTransmit(&comando, 1);
        if(n > 0)
        {
            dc_.Write(true);
            spi_.BlockingTransmit(const_cast<uint8_t*>(datos), n);
        }
        cs_.Write(true);
    }

    void Ventana(uint8_t comando, int desde, int hasta)
    {
        const uint8_t datos[4] = {(uint8_t)(desde >> 8),
                                  (uint8_t)desde,
                                  (uint8_t)(hasta >> 8),
                                  (uint8_t)hasta};
        Comando(comando, datos, 4);
    }

    daisy::SpiHandle spi_;
    daisy::GPIO      cs_, dc_, rst_;
    uint16_t*        buffer_ = nullptr;
    FuncionEspera    espera_ = nullptr;
};
