// =============================================================
//  ModoEditar.cpp
// =============================================================
#include "daisy.h" // solo para DSY_SDRAM_BSS (memoria SDRAM)
#include "ModoEditar.h"
#include "efectos/Filtros.h"
#include "efectos/Envolvente.h"
#include "efectos/Pitch.h"
#include "efectos/Reverb.h"
#include "efectos/Tremolo.h"
#include "efectos/BitCrush.h"
#include "efectos/RingMod.h"
#include "efectos/Velocidad.h"
#include <cstring>
#include <cmath>

// ---------- Memoria grande -> SDRAM ----------
static float DSY_SDRAM_BSS                 bufferA[MAX_MUESTRAS];
static float DSY_SDRAM_BSS                 bufferB[MAX_MUESTRAS];
static daisysp::ReverbSc DSY_SDRAM_BSS     memoriaReverb;
static daisysp::PitchShifter DSY_SDRAM_BSS memoriaPitch;
static daisysp::PitchShifter DSY_SDRAM_BSS memoriaPitchVelocidad;

// ---------- Los 9 efectos, en el orden del encoder ----------
static Efecto           efectoLimpio("Limpio");
static EfectoFiltros    efectoFiltros;
static EfectoEnvolvente efectoEnvolvente;
static EfectoPitch      efectoPitch(&memoriaPitch);
static EfectoReverb     efectoReverb(&memoriaReverb);
static EfectoTremolo    efectoTremolo;
static EfectoBitCrush   efectoBitCrush;
static EfectoRingMod    efectoRingMod;
static EfectoVelocidad  efectoVelocidad(&memoriaPitchVelocidad);

static Efecto* const efectos[CANTIDAD_POSICIONES] = {
    &efectoLimpio,     // posición 1
    &efectoFiltros,    // posición 2
    &efectoEnvolvente, // posición 3
    &efectoPitch,      // posición 4
    &efectoReverb,     // posición 5
    &efectoTremolo,    // posición 6
    &efectoBitCrush,   // posición 7
    &efectoRingMod,    // posición 8
    &efectoVelocidad,  // posición 9
};

// =============================================================
void ModoEditar::Iniciar(float sr)
{
    sampleRate = sr;
    for(int i = 0; i < CANTIDAD_POSICIONES; i++)
        efectos[i]->Iniciar(sr);

    audioBase    = bufferA;
    audioTrabajo = bufferB;
    Seleccionar(0);
}

// ESTADO INICIAL: audio en bucle, sin efectos, encoder en posición 1.
void ModoEditar::Entrar(const float* audio, size_t largoNuevo)
{
    ocupado = true; // silencio mientras se copia
    if(largoNuevo > MAX_MUESTRAS)
        largoNuevo = MAX_MUESTRAS;
    memcpy(audioBase, audio, largoNuevo * sizeof(float));
    largo = largoNuevo;

    for(int i = 0; i < CANTIDAD_POSICIONES; i++)
        efectos[i]->Reiniciar();
    Seleccionar(0);
    posLectura          = 0.0;
    pedirGuardarEdicion = false;
    pedirMezcla         = false;
    ocupado             = false;
}

void ModoEditar::Seleccionar(int nuevaPosicion)
{
    posicion     = nuevaPosicion;
    efectoActual = efectos[posicion];
    Mostrar(efectoActual->nombre);
}

// =============================================================
//  CALLBACK
// =============================================================
void ModoEditar::LeerControles(int   giroEncoder,
                               bool  botonEncoder,
                               bool  botonModo,
                               float perilla1,
                               float perilla2)
{
    if(ocupado) // guardando: controles bloqueados
        return;

    // Girar el encoder: siguiente/anterior (de la 9 vuelve a la 1)
    if(giroEncoder != 0)
    {
        int p = (posicion + giroEncoder) % CANTIDAD_POSICIONES;
        if(p < 0)
            p += CANTIDAD_POSICIONES;
        Seleccionar(p);
    }

    // Las perillas mandan directo
    efectoActual->CambiarParametros(perilla1, perilla2);

    // Botón del encoder: guardarEdicion
    if(botonEncoder)
    {
        if(posicion == 0)
            Mostrar("Nada que guardar");
        else
        {
            ocupado             = true;
            pedirGuardarEdicion = true; // lo hace Actualizar()
            Mostrar("Guardando...");
        }
    }

    // Botón del modo: guardar en la mezcla
    if(botonModo)
        pedirMezcla = true;
}

float ModoEditar::SiguienteMuestra()
{
    if(ocupado || largo < 2)
        return 0.0f;

    float salida = efectoActual->Procesar(LeerAudio(posLectura));

    posLectura += efectoActual->Velocidad();
    while(posLectura >= (double)largo)
        posLectura -= (double)largo;

    return salida;
}

// Lee entre dos muestras (ej: 10.5 = mitad entre la 10 y la 11)
float ModoEditar::LeerAudio(double pos) const
{
    size_t i = (size_t)pos;
    if(i >= largo)
        i = largo - 1;
    size_t siguiente = (i + 1 < largo) ? i + 1 : 0;
    float  fraccion  = (float)(pos - (double)i);
    return audioBase[i] + (audioBase[siguiente] - audioBase[i]) * fraccion;
}

// =============================================================
//  PROGRAMA PRINCIPAL
// =============================================================

// Hace el guardado pedido con el botón del encoder.
void ModoEditar::Actualizar()
{
    if(!pedirGuardarEdicion)
        return;
    pedirGuardarEdicion = false;

    Efecto* efecto = efectos[posicion];
    size_t  nuevo  = Renderizar(efecto);

    // El audio con efecto pasa a ser el audio base
    float* aux   = audioBase;
    audioBase    = audioTrabajo;
    audioTrabajo = aux;
    largo        = nuevo;

    efecto->Reiniciar(); // que no quede cola sonando
    posLectura = 0.0;
    Seleccionar(0); // vuelve a Limpio para no aplicar el efecto 2 veces
    Mostrar("Guardado! -> Limpio");
    ocupado = false;
}

// Aplica el efecto a TODO el audio de una vez (no en tiempo real).
// Si el efecto tiene cola (reverb), sigue hasta que se apaga.
// Idea tomada del código de prueba del grupo (AplicarEfectos).
size_t ModoEditar::Renderizar(Efecto* efecto)
{
    efecto->Reiniciar(); // sin restos de antes, con los parámetros elegidos

    size_t n   = 0;
    double pos = 0.0;

    // 1) una vuelta completa del audio
    while(pos < (double)largo && n < MAX_MUESTRAS)
    {
        audioTrabajo[n++] = efecto->Procesar(LeerAudio(pos));
        pos += efecto->Velocidad();
    }

    // 2) la cola: termina tras 0,1 s bajo -70 dB
    if(efecto->TieneCola())
    {
        const float  umbral   = 0.0003f;
        const size_t silencio = (size_t)(sampleRate * 0.1f);
        size_t       callados = 0;
        while(n < MAX_MUESTRAS)
        {
            float s           = efecto->Procesar(0.0f);
            audioTrabajo[n++] = s;
            callados          = (fabsf(s) < umbral) ? callados + 1 : 0;
            if(callados >= silencio)
            {
                n -= callados; // se corta el silencio final
                break;
            }
        }
    }
    return n;
}

bool ModoEditar::QuiereGuardarEnMezcla()
{
    if(!pedirMezcla)
        return false;
    pedirMezcla = false;
    return true;
}

const char* ModoEditar::NombreEfecto() const
{
    return efectoActual->nombre;
}
float ModoEditar::Parametro1() const
{
    return efectoActual->parametro1;
}
float ModoEditar::Parametro2() const
{
    return efectoActual->parametro2;
}

void ModoEditar::Mostrar(const char* texto)
{
    textoPantalla = texto;
    textoNuevo    = true;
}

bool ModoEditar::HayTextoNuevo()
{
    if(!textoNuevo)
        return false;
    textoNuevo = false;
    return true;
}
