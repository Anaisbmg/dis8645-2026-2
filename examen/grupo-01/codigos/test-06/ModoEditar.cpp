#include "daisy.h" // solo para DSY_SDRAM_BSS (memoria sdram)
#include "ModoEditar.h"
#include "efectos/EfectoAscenso.h"
#include "efectos/EfectoRebote.h"
#include "efectos/EfectoTono.h"
#include "efectos/EfectoPulsacion.h"
#include "efectos/EfectoTriturador.h"
#include "efectos/EfectoRoboto.h"
#include "efectos/EfectoVelocidad.h"
#include "efectos/EfectoFiltro.h"
#include <cmath>

// ---------- memoria grande -> sdram ----------
// 2 audios de hasta 24 s (lo que dura uno de 6 s a velocidad 0,25x).
// 24 s a 32 khz en int16_t = 1,5 mb cada uno
static int16_t DSY_SDRAM_BSS           memoriaA[MUESTRAS_MAXIMAS_AUDIO];
static int16_t DSY_SDRAM_BSS           memoriaB[MUESTRAS_MAXIMAS_AUDIO];
static daisysp::ReverbSc DSY_SDRAM_BSS memoriaReverb;

// ---------- los 9 efectos, en el orden del encoder ----------
static Efecto           efectoNeutro("Neutro");
static EfectoAscenso    efectoAscenso;
static EfectoRebote     efectoRebote(&memoriaReverb);
static EfectoTono       efectoTono;
static EfectoPulsacion  efectoPulsacion;
static EfectoTriturador efectoTriturador;
static EfectoRoboto     efectoRoboto;
static EfectoVelocidad  efectoVelocidad;
static EfectoFiltro     efectoFiltro;

// =============================================================
void ModoEditar::Iniciar(float sampleRateNuevo)
{
    sampleRate = sampleRateNuevo;

    // el orden debe coincidir con PosicionEfecto de ajustes.h
    efectos[POSICION_NEUTRO]     = &efectoNeutro;
    efectos[POSICION_ASCENSO]    = &efectoAscenso;
    efectos[POSICION_REBOTE]     = &efectoRebote;
    efectos[POSICION_TONO]       = &efectoTono;
    efectos[POSICION_PULSACION]  = &efectoPulsacion;
    efectos[POSICION_TRITURADOR] = &efectoTriturador;
    efectos[POSICION_ROBOTO]     = &efectoRoboto;
    efectos[POSICION_VELOCIDAD]  = &efectoVelocidad;
    efectos[POSICION_FILTRO]     = &efectoFiltro;

    for(int i = 0; i < CANTIDAD_POSICIONES; i++)
        efectos[i]->Iniciar(sampleRate);

    audioBase           = memoriaA;
    audioTrabajo        = memoriaB;
    largo               = 0;
    posicionLectura     = 0.0;
    ocupado             = true; // no hay audio todavia
    pedirGuardarEdicion = false;
    efectosUsados       = 0;
    ultimoEfecto        = POSICION_NEUTRO;
    cantidadGuardados   = 0;
    audioCortado        = false;
    Seleccionar(POSICION_NEUTRO);
}

// estado inicial del readme: el audio suena en bucle, sin alteraciones,
// y el encoder parte en la primera posicion
void ModoEditar::Entrar(size_t largoSonido)
{
    ocupado = true; // silencio mientras se prepara

    if(largoSonido > MUESTRAS_MAXIMAS_AUDIO)
        largoSonido = MUESTRAS_MAXIMAS_AUDIO;
    largo = largoSonido;

    posicionLectura     = 0.0;
    pedirGuardarEdicion = false;
    efectosUsados       = 0;
    ultimoEfecto        = POSICION_NEUTRO;
    audioCortado        = false;
    Seleccionar(POSICION_NEUTRO);

    ocupado = false;
}

void ModoEditar::Seleccionar(int nuevaPosicion)
{
    posicion     = nuevaPosicion;
    efectoActual = efectos[posicion];
    // se reinicia para que no suene un resto de la ultima vez que se uso
    // (por ejemplo la cola del rebote)
    efectoActual->Reiniciar();
}

// =============================================================
//  en el audio (callback)
// =============================================================
void ModoEditar::LeerControles(int   giroEncoder,
                               bool  guardarEdicion,
                               float perilla1,
                               float perilla2)
{
    if(ocupado)
        return;

    // girar el encoder: siguiente o anterior. de la 9 vuelve a la 1 para
    // no tener que devolverse
    if(giroEncoder != 0)
    {
        int nueva = (posicion + giroEncoder) % CANTIDAD_POSICIONES;
        if(nueva < 0)
            nueva += CANTIDAD_POSICIONES;
        Seleccionar(nueva);
    }

    // las perillas siempre mandan: al volver a un efecto se usa la
    // posicion actual de la perilla (modo editar del readme)
    efectoActual->CambiarParametros(perilla1, perilla2);

    // en neutro no hay nada que aplicar
    if(guardarEdicion && posicion != POSICION_NEUTRO)
    {
        // aplicar el efecto a todo el audio toma tiempo: se deja pedido y
        // lo hace el programa principal
        ocupado             = true;
        pedirGuardarEdicion = true;
    }
}

float ModoEditar::SiguienteMuestra()
{
    if(ocupado || largo < 2)
        return 0.0f;

    efectoActual->posicionAudio = posicionLectura;
    efectoActual->largoAudio    = (double)largo;
    float salida = efectoActual->Modificar(LeerAudio(posicionLectura));

    // el audio suena en bucle: al llegar al final vuelve al inicio
    posicionLectura += efectoActual->Velocidad();
    while(posicionLectura >= (double)largo)
        posicionLectura -= (double)largo;

    return salida;
}

// lee entre dos muestras cuando la velocidad no es 1x
// (por ejemplo 10,5 = la mitad entre la muestra 10 y la 11)
float ModoEditar::LeerAudio(double posicionAudio)
{
    size_t i = (size_t)posicionAudio;
    if(i >= largo)
        i = largo - 1;
    size_t siguiente = (i + 1 < largo) ? i + 1 : 0;
    float  fraccion  = (float)(posicionAudio - (double)i);
    float actual = EnteroAMuestra(audioBase[i]);
    float proxima = EnteroAMuestra(audioBase[siguiente]);
    return actual + (proxima - actual) * fraccion;
}

// =============================================================
//  en el programa principal
// =============================================================
void ModoEditar::Actualizar()
{
    if(!pedirGuardarEdicion)
        return;
    pedirGuardarEdicion = false;

    size_t largoNuevo = AplicarEfecto(efectoActual);

    // el audio con el efecto pasa a ser el audio que suena. desde aqui
    // ya no se puede volver atras (el pescado ya esta cocinado)
    int16_t* auxiliar = audioBase;
    audioBase        = audioTrabajo;
    audioTrabajo     = auxiliar;
    largo            = largoNuevo;

    efectosUsados |= (uint16_t)(1 << posicion);
    ultimoEfecto = posicion;
    cantidadGuardados++;

    // el readme (luces, punto 7) dice que despues de guardar se sigue en
    // el mismo efecto. por eso el efecto sigue sonando encima del audio
    // ya modificado, y volver a presionar lo aplica otra vez
    efectoActual->Reiniciar();
    posicionLectura = 0.0;
    ocupado         = false;
}

// aplica el efecto a todo el audio de una vez (no en tiempo real), asi
// lo que se guarda es igual a lo que se escucho. idea de test-04
size_t ModoEditar::AplicarEfecto(Efecto* efecto)
{
    // sin restos de antes y con los parametros elegidos
    efecto->Reiniciar();
    efecto->largoAudio = (double)largo;

    size_t n        = 0;
    double posicion = 0.0;

    // 1) una vuelta completa del audio, a la velocidad del efecto
    while(posicion < (double)largo && n < MUESTRAS_MAXIMAS_AUDIO)
    {
        efecto->posicionAudio = posicion;
        audioTrabajo[n] = MuestraAEntero(efecto->Modificar(LeerAudio(posicion)));
        n++;
        posicion += efecto->Velocidad();
    }

    // si se lleno la memoria antes de terminar la vuelta, el audio se corto
    audioCortado = posicion < (double)largo;

    // 2) la cola: se sigue grabando lo que el efecto suena despues del
    // final, hasta que pase 0,1 s bajo -70 db (casi silencio)
    if(efecto->SigueSonando())
    {
        const float  umbral   = 0.0003f;
        const size_t silencio = (size_t)(sampleRate * 0.1f);
        size_t       callados = 0;
        while(n < MUESTRAS_MAXIMAS_AUDIO)
        {
            float muestra   = efecto->Modificar(0.0f);
            audioTrabajo[n] = MuestraAEntero(muestra);
            n++;
            callados = (fabsf(muestra) < umbral) ? callados + 1 : 0;
            if(callados >= silencio)
            {
                n -= callados; // se quita el silencio del final
                break;
            }
        }
    }

    // un audio de menos de 2 muestras no se puede leer en bucle
    if(n < 2)
        n = 2;
    return n;
}
