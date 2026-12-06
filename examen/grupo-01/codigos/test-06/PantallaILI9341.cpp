#include "PantallaILI9341.h"
#include <cstring>

using namespace daisy;

bool PantallaILI9341::Iniciar(uint8_t* memoriaImagen)
{
    imagen = memoriaImagen;
    // todos los colores parten en negro hasta que se definan
    memset(paletaRojo, 0, sizeof(paletaRojo));
    memset(paletaVerde, 0, sizeof(paletaVerde));
    memset(paletaAzul, 0, sizeof(paletaAzul));

    pinCS.Init(seed::D7, GPIO::Mode::OUTPUT);
    pinDC.Init(seed::D11, GPIO::Mode::OUTPUT);
    pinReset.Init(seed::D12, GPIO::Mode::OUTPUT);
    pinCS.Write(true); // cs en alto = la pantalla no escucha todavia

    SpiHandle::Config configuracion;
    configuracion.periph    = SpiHandle::Config::Peripheral::SPI_1;
    configuracion.mode      = SpiHandle::Config::Mode::MASTER;
    configuracion.direction = SpiHandle::Config::Direction::TWO_LINES_TX_ONLY;
    configuracion.nss       = SpiHandle::Config::NSS::SOFT;
    configuracion.datasize  = 8;
    // misma velocidad que funciono con la st7789 en test-04. si la imagen
    // sale con errores, probar con PS_8 (mas lento)
    configuracion.baud_prescaler  = SpiHandle::Config::BaudPrescaler::PS_8;
    configuracion.clock_polarity  = SpiHandle::Config::ClockPolarity::LOW;
    configuracion.clock_phase     = SpiHandle::Config::ClockPhase::ONE_EDGE;
    configuracion.pin_config.sclk = seed::D8;
    configuracion.pin_config.mosi = seed::D10;
    configuracion.pin_config.miso = Pin(); // la pantalla no responde
    configuracion.pin_config.nss  = Pin(); // cs se maneja a mano
    if(spi.Init(configuracion) != SpiHandle::Result::OK)
        return false;

    // reinicio por hardware: la pantalla parte siempre desde el mismo estado
    pinReset.Write(false);
    System::Delay(20);
    pinReset.Write(true);
    System::Delay(150);

    // secuencia de inicio del ili9341 (la misma que usan las librerias
    // conocidas, como la de adafruit). ajusta voltajes y colores internos
    struct Paso
    {
        uint8_t comando;
        uint8_t cantidad;
        uint8_t datos[15];
    };
    static const Paso pasos[] = {
        {0x01, 0, {}}, // reinicio por software
        {0xEF, 3, {0x03, 0x80, 0x02}},
        {0xCF, 3, {0x00, 0xC1, 0x30}},
        {0xED, 4, {0x64, 0x03, 0x12, 0x81}},
        {0xE8, 3, {0x85, 0x00, 0x78}},
        {0xCB, 5, {0x39, 0x2C, 0x00, 0x34, 0x02}},
        {0xF7, 1, {0x20}},
        {0xEA, 2, {0x00, 0x00}},
        {0xC0, 1, {0x23}},       // energia 1
        {0xC1, 1, {0x10}},       // energia 2
        {0xC5, 2, {0x3E, 0x28}}, // voltaje vcom
        {0xC7, 1, {0x86}},
        {0x36, 1, {PANTALLA_ORIENTACION}},
        {0x37, 1, {0x00}},
        {0x3A, 1, {0x55}}, // 16 bits por pixel
        {0xB1, 2, {0x00, 0x18}},
        {0xB6, 3, {0x08, 0x82, 0x27}},
        {0xF2, 1, {0x00}},
        {0x26, 1, {0x01}}, // curva gamma
        {0xE0,
         15,
         {0x0F,
          0x31,
          0x2B,
          0x0C,
          0x0E,
          0x08,
          0x4E,
          0xF1,
          0x37,
          0x07,
          0x10,
          0x03,
          0x0E,
          0x09,
          0x00}},
        {0xE1,
         15,
         {0x00,
          0x0E,
          0x14,
          0x03,
          0x11,
          0x07,
          0x31,
          0xC1,
          0x48,
          0x08,
          0x0F,
          0x0C,
          0x31,
          0x36,
          0x0F}},
    };
    for(const Paso& paso : pasos)
    {
        Comando(paso.comando, paso.datos, paso.cantidad);
        if(paso.comando == 0x01)
            System::Delay(150); // el reinicio necesita tiempo
    }

    Comando(0x11, nullptr, 0); // salir de reposo
    System::Delay(120);

    // se envia la imagen en negro antes de encender, para no mostrar
    // basura de la memoria de la pantalla
    Limpiar();
    EnviarTodo(0.0f);
    Comando(0x29, nullptr, 0); // encender imagen
    return true;
}

// ---------------------------------------------------------------------------
// dibujo en la copia de la imagen
// ---------------------------------------------------------------------------

void PantallaILI9341::DefinirColor(uint8_t indice,
                                   uint8_t rojo,
                                   uint8_t verde,
                                   uint8_t azul)
{
    paletaRojo[indice]  = rojo;
    paletaVerde[indice] = verde;
    paletaAzul[indice]  = azul;
}

void PantallaILI9341::Limpiar()
{
    // el color 0 es el fondo, asi que basta con llenar de ceros
    memset(imagen, 0, PANTALLA_ANCHO * PANTALLA_ALTO);
}

void PantallaILI9341::Rectangulo(int     x,
                                 int     y,
                                 int     ancho,
                                 int     alto,
                                 uint8_t color)
{
    if(!Recortar(x, y, ancho, alto))
        return;
    for(int fila = y; fila < y + alto; fila++)
        for(int columna = x; columna < x + ancho; columna++)
            imagen[fila * PANTALLA_ANCHO + columna] = color;
}

void PantallaILI9341::Circulo(int centroX, int centroY, int radio, uint8_t color)
{
    // se recorre el cuadrado que rodea al circulo y se pintan solo los
    // pixeles que quedan dentro (x^2 + y^2 <= radio^2). el + radio / 2
    // redondea el borde para que no se vea tan cuadrado
    for(int j = -radio; j <= radio; j++)
        for(int i = -radio; i <= radio; i++)
            if(i * i + j * j <= radio * radio + radio / 2)
                Rectangulo(centroX + i, centroY + j, 1, 1, color);
}

void PantallaILI9341::Texto(int            x,
                            int            y,
                            const char*    texto,
                            const FontDef& fuente,
                            uint8_t        color)
{
    // cada letra es una grilla de bits: 1 = pixel pintado
    for(; *texto; texto++, x += fuente.FontWidth)
    {
        if(*texto < 32 || *texto > 126) // la fuente solo trae ascii
            continue;
        for(int fila = 0; fila < fuente.FontHeight; fila++)
        {
            uint16_t bits = fuente.data[(*texto - 32) * fuente.FontHeight + fila];
            for(int columna = 0; columna < fuente.FontWidth; columna++)
                if(bits & (0x8000 >> columna))
                    Rectangulo(x + columna, y + fila, 1, 1, color);
        }
    }
}

// ---------------------------------------------------------------------------
// envio a la pantalla
// ---------------------------------------------------------------------------

void PantallaILI9341::EnviarTodo(float brillo)
{
    // la paleta se traduce una sola vez por cuadro al formato de la
    // pantalla, ya con el brillo aplicado
    uint16_t paleta[256];
    for(int i = 0; i < 256; i++)
        paleta[i] = Color565((uint8_t)(paletaRojo[i] * brillo),
                             (uint8_t)(paletaVerde[i] * brillo),
                             (uint8_t)(paletaAzul[i] * brillo));

    // se elige la zona donde se escribe (toda la pantalla) y despues se
    // mandan los colores seguidos
    Ventana(0x2A, 0, PANTALLA_ANCHO - 1); // columnas
    Ventana(0x2B, 0, PANTALLA_ALTO - 1);  // filas
    Comando(0x2C, nullptr, 0);            // empezar a escribir

    pinDC.Write(true); // dc en alto = lo que sigue son datos
    pinCS.Write(false);
    // fila por fila, porque el spi no puede mandar mas de 65.535 bytes
    // de una vez
    for(int y = 0; y < PANTALLA_ALTO; y++)
    {
        // cada numero de color de la fila se cambia por su color real
        const uint8_t* origen = &imagen[y * PANTALLA_ANCHO];
        for(int x = 0; x < PANTALLA_ANCHO; x++)
            fila[x] = paleta[origen[x]];
        spi.BlockingTransmit((uint8_t*)fila, PANTALLA_ANCHO * sizeof(uint16_t));
    }
    pinCS.Write(true);
}

bool PantallaILI9341::Recortar(int& x, int& y, int& ancho, int& alto)
{
    // lo que queda fuera de la pantalla no se dibuja, asi no se escribe
    // fuera de la memoria de la imagen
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

void PantallaILI9341::Comando(uint8_t comando, const uint8_t* datos, size_t cantidad)
{
    pinCS.Write(false);
    pinDC.Write(false); // dc en bajo = esto es un comando
    spi.BlockingTransmit(&comando, 1);
    if(cantidad > 0)
    {
        pinDC.Write(true); // dc en alto = esto son datos del comando
        spi.BlockingTransmit(const_cast<uint8_t*>(datos), cantidad);
    }
    pinCS.Write(true);
}

void PantallaILI9341::Ventana(uint8_t comando, int desde, int hasta)
{
    const uint8_t datos[4] = {(uint8_t)(desde >> 8),
                              (uint8_t)desde,
                              (uint8_t)(hasta >> 8),
                              (uint8_t)hasta};
    Comando(comando, datos, 4);
}
