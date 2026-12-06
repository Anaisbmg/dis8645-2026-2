#include "daisy.h" // DSY_SDRAM_BSS y Random (azar por hardware)
#include "Mezcla.h"
#include <cstring>

// 60 s a 32 khz en int16_t = 3,8 mb: va en la sdram
static int16_t DSY_SDRAM_BSS memoriaMezcla[MUESTRAS_MEZCLA];

void Mezcla::Iniciar()
{
    datos = memoriaMezcla;
    // la sdram no parte en cero al encender: se limpia para que la mezcla
    // vacia sea silencio
    memset(datos, 0, sizeof(memoriaMezcla));
    cantidadAudios       = 0;
    reproduciendo        = false;
    posicionReproduccion = 0;

    // el daisy tiene un generador de numeros al azar por hardware, asi
    // cada vez que se enciende la distribucion es distinta
    daisy::Random::Init();
}

bool Mezcla::EstaLlena()
{
    return cantidadAudios >= MAXIMO_AUDIOS;
}

int Mezcla::ElegirSegmento()
{
    // se marcan los segmentos que ya tienen un audio
    bool ocupado[CANTIDAD_SEGMENTOS] = {};
    for(int i = 0; i < cantidadAudios; i++)
        ocupado[audios[i].segmento] = true;

    int libres = 0;
    for(int s = 0; s < CANTIDAD_SEGMENTOS; s++)
        if(!ocupado[s])
            libres++;
    if(libres == 0)
        return -1;

    // se elige el libre numero "elegido", contando solo los libres
    int elegido = (int)(daisy::Random::GetValue() % (uint32_t)libres);
    for(int s = 0; s < CANTIDAD_SEGMENTOS; s++)
    {
        if(ocupado[s])
            continue;
        if(elegido == 0)
            return s;
        elegido--;
    }
    return -1;
}

bool Mezcla::SeTocan(size_t inicioA,
                     size_t largoA,
                     size_t inicioB,
                     size_t largoB)
{
    // la mezcla da la vuelta: un audio que empieza en el segundo 58 y dura
    // 6 s sigue sonando en los segundos 0 a 4. por eso se compara tambien
    // corriendo un tramo una vuelta completa
    for(int vuelta = -1; vuelta <= 1; vuelta++)
    {
        long a0 = (long)inicioA;
        long a1 = a0 + (long)largoA;
        long b0 = (long)inicioB + vuelta * (long)MUESTRAS_MEZCLA;
        long b1 = b0 + (long)largoB;
        if(a0 < b1 && b0 < a1)
            return true;
    }
    return false;
}

int Mezcla::ElegirLinea(int segmento, size_t largo)
{
    size_t inicio = (size_t)segmento * MUESTRAS_POR_SEGMENTO;
    for(int linea = 0; linea < CANTIDAD_LINEAS; linea++)
    {
        bool choca = false;
        for(int i = 0; i < cantidadAudios && !choca; i++)
        {
            if(audios[i].linea != linea)
                continue;
            size_t inicioOtro
                = (size_t)audios[i].segmento * MUESTRAS_POR_SEGMENTO;
            choca = SeTocan(inicio, largo, inicioOtro, audios[i].largo);
        }
        if(!choca)
            return linea;
    }
    // si choca en las 3 lineas, se dibuja en la ultima (decision del grupo)
    return CANTIDAD_LINEAS - 1;
}

int Mezcla::Agregar(const int16_t* audio,
                    size_t       largo,
                    uint16_t     efectosUsados,
                    int          ultimoEfecto)
{
    int segmento = ElegirSegmento();
    if(segmento < 0)
        return -1;

    if(largo > MUESTRAS_MEZCLA)
        largo = MUESTRAS_MEZCLA;

    // se suma muestra a muestra. el % hace que lo que pasa del segundo 60
    // siga sonando desde el segundo 0
    size_t inicio = (size_t)segmento * MUESTRAS_POR_SEGMENTO;
    for(size_t i = 0; i < largo; i++)
    {
        size_t donde = (inicio + i) % MUESTRAS_MEZCLA;
        float  suma  = EnteroAMuestra(datos[donde]) + EnteroAMuestra(audio[i]);
        datos[donde] = MuestraAEntero(Saturar(suma));
    }

    AudioGuardado& nuevo = audios[cantidadAudios];
    nuevo.segmento       = segmento;
    nuevo.largo          = (uint32_t)largo;
    nuevo.linea          = ElegirLinea(segmento, largo);
    nuevo.efectosUsados  = efectosUsados;
    nuevo.ultimoEfecto   = ultimoEfecto;
    cantidadAudios++;
    return cantidadAudios - 1;
}

void Mezcla::Reproducir()
{
    posicionReproduccion = 0;
    reproduciendo        = true;
}

void Mezcla::Detener()
{
    reproduciendo        = false;
    posicionReproduccion = 0;
}

float Mezcla::SiguienteMuestra()
{
    if(!reproduciendo)
        return 0.0f;

    float muestra = EnteroAMuestra(datos[posicionReproduccion]);
    posicionReproduccion++;
    if(posicionReproduccion >= MUESTRAS_MEZCLA)
        posicionReproduccion = 0; // loop: el ciclo vuelve a comenzar

    // ya viene saturada desde Agregar(): no hay que hacer nada mas
    return muestra;
}

float Mezcla::Saturar(float muestra)
{
    const float umbral = 0.8f;
    float       fuerza = (muestra < 0.0f) ? -muestra : muestra;
    if(fuerza <= umbral)
        return muestra;

    // lo que sobra sobre 0,8 se comprime: exceso / (1 + exceso) nunca
    // llega a 1, asi el resultado se acerca a 1 sin pasarlo
    float exceso    = (fuerza - umbral) / (1.0f - umbral);
    float saturada  = umbral + (1.0f - umbral) * exceso / (1.0f + exceso);
    return (muestra < 0.0f) ? -saturada : saturada;
}
