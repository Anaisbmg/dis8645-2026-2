#include "daisy_seed.h"
#include "fatfs.h"
#include "SDCard.h"
#include <cstring>
#include "texto.h"

using namespace daisy;

// nombres en minusculas, cortos (8 letras + extension) para que cualquier
// computador los lea sin problemas
static const char* NOMBRE_MEZCLA = "mezcla.wav";
static const char* NOMBRE_LISTA  = "audios.txt";

// la cabecera del wav ocupa 512 bytes para que los datos partan justo al
// inicio de un sector de la tarjeta, lo que hace mas rapida la escritura
constexpr size_t CABECERA_WAV  = 512;
constexpr size_t BYTES_MEZCLA  = MUESTRAS_MEZCLA * sizeof(int16_t);
constexpr size_t TROZO_SD      = 16384; // de a 16 kb por cada escritura
constexpr size_t LARGO_LISTA   = 4096;  // 60 lineas cortas caben de sobra

// la tarjeta lee y escribe directo en esta memoria (dma). por eso va
// alineada a 32 bytes y sin compartir espacio con otras variables.
// es la misma forma que funciono en test-04
struct alignas(32) MemoriaSD
{
    uint8_t        trozo[TROZO_SD];
    FatFSInterface fatfs;
    alignas(32) FIL archivo;
};
static MemoriaSD    memoriaSD;
static SdmmcHandler sdmmc;

// ---------------------------------------------------------------------------
// ayudantes para escribir numeros dentro de la cabecera del wav
// ---------------------------------------------------------------------------
static void Poner32(uint8_t* destino, uint32_t valor)
{
    memcpy(destino, &valor, 4);
}

static void Poner16(uint8_t* destino, uint16_t valor)
{
    memcpy(destino, &valor, 2);
}

static void CabeceraWav(uint8_t* c)
{
    memset(c, 0, CABECERA_WAV);
    memcpy(c, "RIFF", 4);
    Poner32(c + 4, CABECERA_WAV - 8 + BYTES_MEZCLA);
    memcpy(c + 8, "WAVEfmt ", 8);
    Poner32(c + 16, 16);
    Poner16(c + 20, 1); // 1 = numeros enteros (pcm), igual que la mezcla
    Poner16(c + 22, 1); // mono
    Poner32(c + 24, (uint32_t)SAMPLE_RATE);
    Poner32(c + 28, (uint32_t)SAMPLE_RATE * sizeof(int16_t));
    Poner16(c + 32, sizeof(int16_t));
    Poner16(c + 34, 16);
    // relleno ("junk") para que los datos partan en el byte 512
    memcpy(c + 36, "JUNK", 4);
    Poner32(c + 40, CABECERA_WAV - 44 - 8);
    memcpy(c + CABECERA_WAV - 8, "data", 4);
    Poner32(c + CABECERA_WAV - 4, BYTES_MEZCLA);
}

// ---------------------------------------------------------------------------

void SDCard::Avance(float avance)
{
    if(mostrarAvance)
        mostrarAvance(avance);
}

int SDCard::Montar()
{
    SdmmcHandler::Config configuracion;
    configuracion.Defaults();
    // velocidad estandar: es la que funciono con test-04
    configuracion.speed = SdmmcHandler::Speed::STANDARD;
    sdmmc.Init(configuracion);
    memoriaSD.fatfs.Init(FatFSInterface::Config::MEDIA_SD);

    FRESULT r = f_mount(
        &memoriaSD.fatfs.GetSDFileSystem(), memoriaSD.fatfs.GetSDPath(), 1);
    if(r == FR_OK)
        return SD_BIEN;
    // FR_NO_FILESYSTEM: hay tarjeta, pero no esta en fat32
    return r == FR_NO_FILESYSTEM ? SD_ERROR : SD_SIN_TARJETA;
}

int SDCard::Cargar(Mezcla& mezcla)
{
    haySD = false;
    int resultado = Montar();
    if(resultado != SD_BIEN)
        return resultado;

    resultado = LeerMezcla(mezcla);
    if(resultado != SD_BIEN)
    {
        // no hay mezcla (tarjeta nueva) o esta danada: se parte de cero
        memset(mezcla.datos, 0, BYTES_MEZCLA);
        mezcla.cantidadAudios = 0;
        resultado             = CrearMezcla();
        if(resultado == SD_BIEN)
            resultado = EscribirLista(mezcla);
    }
    else
    {
        // si falta la lista, la mezcla igual suena, pero sin circulos
        LeerLista(mezcla);
    }

    haySD = resultado == SD_BIEN;
    return resultado;
}

int SDCard::LeerMezcla(Mezcla& mezcla)
{
    FIL& archivo = memoriaSD.archivo;
    if(f_open(&archivo, NOMBRE_MEZCLA, FA_READ) != FR_OK)
        return SD_ERROR;

    // si el tamano no calza, el archivo es de otra version (por ejemplo la
    // de 48 khz en float) o esta a medias: se crea uno nuevo
    if(f_size(&archivo) != CABECERA_WAV + BYTES_MEZCLA
       || f_lseek(&archivo, CABECERA_WAV) != FR_OK)
    {
        f_close(&archivo);
        return SD_ERROR;
    }

    uint8_t* destino = (uint8_t*)mezcla.datos;
    int      resultado = SD_BIEN;
    for(size_t i = 0; i < BYTES_MEZCLA && resultado == SD_BIEN; i += TROZO_SD)
    {
        UINT pedidos = (BYTES_MEZCLA - i < TROZO_SD) ? BYTES_MEZCLA - i
                                                     : TROZO_SD;
        UINT leidos  = 0;
        if(f_read(&archivo, memoriaSD.trozo, pedidos, &leidos) != FR_OK
           || leidos != pedidos)
            resultado = SD_ERROR;
        else
            memcpy(destino + i, memoriaSD.trozo, leidos);
        Avance((float)(i + pedidos) / (float)BYTES_MEZCLA);
    }
    f_close(&archivo);
    return resultado;
}

int SDCard::CrearMezcla()
{
    FIL& archivo = memoriaSD.archivo;
    if(f_open(&archivo, NOMBRE_MEZCLA, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK)
        return SD_ERROR;

    UINT escritos  = 0;
    int  resultado = SD_BIEN;
    CabeceraWav(memoriaSD.trozo);
    if(f_write(&archivo, memoriaSD.trozo, CABECERA_WAV, &escritos) != FR_OK
       || escritos != CABECERA_WAV)
        resultado = SD_ERROR;

    // se escribe silencio en todo el archivo. no basta con agrandarlo,
    // porque la tarjeta podria tener restos de otros archivos ahi
    memset(memoriaSD.trozo, 0, TROZO_SD);
    for(size_t i = 0; i < BYTES_MEZCLA && resultado == SD_BIEN; i += TROZO_SD)
    {
        UINT pedidos = (BYTES_MEZCLA - i < TROZO_SD) ? BYTES_MEZCLA - i
                                                     : TROZO_SD;
        if(f_write(&archivo, memoriaSD.trozo, pedidos, &escritos) != FR_OK
           || escritos != pedidos)
            resultado = SD_ERROR;
        Avance((float)(i + pedidos) / (float)BYTES_MEZCLA);
    }

    // cerrar el archivo apenas se termina evita danar la tarjeta si se
    // desconecta el pod despues
    if(f_close(&archivo) != FR_OK)
        resultado = SD_ERROR;
    return resultado;
}

int SDCard::EscribirTramo(Mezcla& mezcla, size_t inicio, size_t largo)
{
    FIL& archivo = memoriaSD.archivo;
    if(f_open(&archivo, NOMBRE_MEZCLA, FA_WRITE | FA_OPEN_EXISTING) != FR_OK)
        return SD_ERROR;

    int resultado = SD_BIEN;
    if(f_lseek(&archivo, CABECERA_WAV + inicio * sizeof(int16_t)) != FR_OK)
        resultado = SD_ERROR;

    const uint8_t* origen = (const uint8_t*)&mezcla.datos[inicio];
    const size_t   bytes  = largo * sizeof(int16_t);
    for(size_t i = 0; i < bytes && resultado == SD_BIEN; i += TROZO_SD)
    {
        UINT pedidos  = (bytes - i < TROZO_SD) ? bytes - i : TROZO_SD;
        UINT escritos = 0;
        // se copia primero a la memoria preparada para la tarjeta
        // (alineada), igual que en test-04, que ya funciono en el pod
        memcpy(memoriaSD.trozo, origen + i, pedidos);
        if(f_write(&archivo, memoriaSD.trozo, pedidos, &escritos) != FR_OK
           || escritos != pedidos)
            resultado = SD_ERROR;
        Avance((float)(i + pedidos) / (float)bytes);
    }
    if(f_close(&archivo) != FR_OK)
        resultado = SD_ERROR;
    return resultado;
}

int SDCard::GuardarAudio(Mezcla& mezcla, int indice)
{
    if(!haySD)
        return SD_SIN_TARJETA;

    const AudioGuardado& audio = mezcla.audios[indice];
    size_t inicio = (size_t)audio.segmento * MUESTRAS_POR_SEGMENTO;
    size_t largo  = audio.largo;

    // si el audio pasa del segundo 60, su final quedo sumado al inicio de
    // la mezcla: se escriben dos tramos
    int resultado;
    if(inicio + largo <= MUESTRAS_MEZCLA)
    {
        resultado = EscribirTramo(mezcla, inicio, largo);
    }
    else
    {
        size_t primero = MUESTRAS_MEZCLA - inicio;
        resultado      = EscribirTramo(mezcla, inicio, primero);
        if(resultado == SD_BIEN)
            resultado = EscribirTramo(mezcla, 0, largo - primero);
    }

    // la lista se escribe despues de la mezcla: si se corta la luz justo
    // entre las dos, se pierde un circulo de la pantalla pero no el sonido
    if(resultado == SD_BIEN)
        resultado = EscribirLista(mezcla);

    if(resultado != SD_BIEN)
        haySD = false; // se avisa en pantalla y se sigue solo en memoria
    return resultado;
}

int SDCard::EscribirLista(Mezcla& mezcla)
{
    // se arma todo el texto primero y se escribe de una vez
    char*  texto = (char*)memoriaSD.trozo;
    size_t largo = 0;
    for(int i = 0; i < mezcla.cantidadAudios; i++)
    {
        // una linea: segmento largo linea efectosUsados ultimoEfecto
        const AudioGuardado& a = mezcla.audios[i];
        const unsigned long  valores[5] = {(unsigned long)a.segmento,
                                          (unsigned long)a.largo,
                                          (unsigned long)a.linea,
                                          (unsigned long)a.efectosUsados,
                                          (unsigned long)a.ultimoEfecto};
        for(int v = 0; v < 5; v++)
        {
            largo += EscribirNumero(texto + largo, valores[v]);
            texto[largo++] = (v < 4) ? ' ' : '\n';
        }
    }

    FIL& archivo = memoriaSD.archivo;
    if(f_open(&archivo, NOMBRE_LISTA, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK)
        return SD_ERROR;
    UINT escritos  = 0;
    int  resultado = SD_BIEN;
    if(largo > 0
       && (f_write(&archivo, texto, largo, &escritos) != FR_OK
           || escritos != largo))
        resultado = SD_ERROR;
    if(f_close(&archivo) != FR_OK)
        resultado = SD_ERROR;
    return resultado;
}

// lee el siguiente numero del texto y avanza. devuelve false si no hay
static bool LeerNumero(const char*& texto, const char* fin, long& numero)
{
    // saltar espacios y saltos de linea
    while(texto < fin && (*texto < '0' || *texto > '9'))
        texto++;
    if(texto >= fin)
        return false;
    numero = 0;
    while(texto < fin && *texto >= '0' && *texto <= '9')
    {
        numero = numero * 10 + (*texto - '0');
        texto++;
    }
    return true;
}

int SDCard::LeerLista(Mezcla& mezcla)
{
    mezcla.cantidadAudios = 0;

    FIL& archivo = memoriaSD.archivo;
    if(f_open(&archivo, NOMBRE_LISTA, FA_READ) != FR_OK)
        return SD_ERROR;
    UINT leidos = 0;
    FRESULT r   = f_read(&archivo, memoriaSD.trozo, LARGO_LISTA, &leidos);
    f_close(&archivo);
    if(r != FR_OK)
        return SD_ERROR;

    const char* texto = (const char*)memoriaSD.trozo;
    const char* fin   = texto + leidos;
    long        valores[5];
    while(mezcla.cantidadAudios < MAXIMO_AUDIOS)
    {
        bool completo = true;
        for(int v = 0; v < 5 && completo; v++)
            completo = LeerNumero(texto, fin, valores[v]);
        if(!completo)
            break;

        // se descartan lineas con valores imposibles (archivo editado a mano)
        if(valores[0] >= CANTIDAD_SEGMENTOS || valores[2] >= CANTIDAD_LINEAS
           || valores[4] >= CANTIDAD_POSICIONES
           || valores[1] > (long)MUESTRAS_MEZCLA)
            continue;

        AudioGuardado& a = mezcla.audios[mezcla.cantidadAudios];
        a.segmento       = (int)valores[0];
        a.largo          = (uint32_t)valores[1];
        a.linea          = (int)valores[2];
        a.efectosUsados  = (uint16_t)valores[3];
        a.ultimoEfecto   = (int)valores[4];
        mezcla.cantidadAudios++;
    }
    return SD_BIEN;
}
