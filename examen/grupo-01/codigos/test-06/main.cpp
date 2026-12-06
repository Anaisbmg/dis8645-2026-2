// =============================================================
//  main.cpp  -  test-06: dispositivo completo en el daisy pod rev 5
// =============================================================
//  controles (seccion interfaz del readme, adaptada al pod):
//    sw1 (botonGrabar)        -> neutro: empieza a grabar (6 s maximo)
//                                grabando: corta antes (minimo 0,5 s)
//                                editando: guarda el audio en la mezcla
//    sw2 (botonReproducir)    -> neutro: reproduce la mezcla en bucle desde
//                                el segundo 0. otra vez: la detiene
//    giro del encoder         -> editando: elige el efecto (9 posiciones)
//    boton del encoder        -> editando: guardarEdicion (aplica el efecto)
//    perilla 1 y perilla 2    -> editando: los 2 parametros del efecto
//    potenciometro en d22     -> volumenGeneral (adc7, agregado al pod)
//    entrada de audio del pod -> lo que se graba
//    salida de audio del pod  -> mezcla o audio en edicion
//
//  quien hace que:
//    el audio (AudioCallback) lee los controles y produce el sonido. se
//    ejecuta cada 1 ms y no puede demorarse, por eso todo lo lento (sumar
//    a la mezcla, aplicar efectos, tarjeta sd, pantalla) lo hace el programa
//    principal (el while de main), que el audio le "pide" con variables
// =============================================================
#include "daisy_pod.h"
#include "daisysp.h"
#include "ajustes.h"
#include "Grabar.h"
#include "ModoEditar.h"
#include "Mezcla.h"
#include "SDCard.h"
#include "Pantalla.h"
#include "Lucecitas.h"

using namespace daisy;

DaisyPod      hw;
AnalogControl volumenGeneral;

Grabar     grabar;
ModoEditar modoEditar;
Mezcla     mezcla;
SDCard     sdCard;
Pantalla   pantalla;
Lucecitas  lucecitas;

// la imagen de la pantalla: un numero de color por pixel (75 kb). cabe
// en la memoria interna, que es mas rapida que la sdram para dibujar
uint8_t memoriaImagen[PANTALLA_ANCHO * PANTALLA_ALTO];

// volatile: las cambia el audio y las lee el programa principal (o al
// reves). sin volatile el compilador podria no volver a leerlas
volatile int  estado               = ESTADO_PRESENTACION;
volatile bool pedirGuardarEnMezcla = false;

// =============================================================
//  perillas
// =============================================================
void IniciarPerillas()
{
    // el pod ya configuro sus 2 perillas. se configuran de nuevo las 3
    // juntas porque el conversor (adc) se inicia una sola vez con todos
    // sus canales. el orden 0 y 1 se mantiene para que knob1 y knob2 del
    // pod sigan leyendo el mismo lugar
    AdcChannelConfig canales[3];
    canales[0].InitSingle(seed::D21); // perilla 1 del pod
    canales[1].InitSingle(seed::D15); // perilla 2 del pod
    canales[2].InitSingle(seed::D22); // volumenGeneral (adc7)
    hw.seed.adc.Init(canales, 3);

    // AnalogControl suaviza la lectura para que el volumen no tiemble
    volumenGeneral.Init(hw.seed.adc.GetPtr(2), hw.AudioCallbackRate());
}

// =============================================================
//  audio (callback)
// =============================================================

// al terminar de grabar se pasa directo a editar (coreografia, punto 03)
void TerminarGrabacion()
{
    // el sonido ya esta en la memoria del modo editar: no hay que copiarlo,
    // asi que se puede entrar a editar de inmediato
    modoEditar.Entrar(grabar.largo);
    estado = ESTADO_EDITANDO;
}

void LeerControles()
{
    hw.ProcessAllControls();
    volumenGeneral.Process();

    // se leen siempre, aunque no se usen, para descartar lo que se
    // presione en un estado donde ese boton no hace nada
    bool botonGrabar     = hw.button1.RisingEdge();
    bool botonReproducir = hw.button2.RisingEdge();
    bool guardarEdicion  = hw.encoder.RisingEdge();
    int  giroEncoder     = hw.encoder.Increment();

    switch(estado)
    {
        case ESTADO_NEUTRO:
            // grabar detiene la mezcla y vuelve al inicio (decision 11 de
            // v02). con 60 audios la grabacion queda bloqueada
            if(botonGrabar && !mezcla.EstaLlena())
            {
                mezcla.Detener();
                // se graba directo en la memoria del modo editar. ocupado
                // evita que el modo editar la lea mientras se escribe
                modoEditar.ocupado = true;
                grabar.Empezar(modoEditar.audioBase);
                estado = ESTADO_GRABANDO;
            }
            // sin audios no hay nada que reproducir
            else if(botonReproducir && mezcla.cantidadAudios > 0)
            {
                if(mezcla.reproduciendo)
                    mezcla.Detener();
                else
                    mezcla.Reproducir();
            }
            break;

        case ESTADO_GRABANDO:
            if(botonGrabar && grabar.PuedeTerminar())
                TerminarGrabacion();
            break;

        case ESTADO_EDITANDO:
            modoEditar.LeerControles(
                giroEncoder, guardarEdicion, hw.knob1.Value(), hw.knob2.Value());
            // el mismo boton de grabar guarda el audio en la mezcla (modo
            // editar del readme). lo que no se confirmo con guardarEdicion
            // se pierde
            if(botonGrabar && !modoEditar.ocupado)
            {
                pedirGuardarEnMezcla = true;
                estado               = ESTADO_GUARDANDO;
            }
            break;

        default: break; // presentacion y guardando: controles bloqueados
    }
}

void AudioCallback(AudioHandle::InputBuffer  in,
                   AudioHandle::OutputBuffer out,
                   size_t                    size)
{
    LeerControles();
    float volumen = volumenGeneral.Value();

    for(size_t i = 0; i < size; i++)
    {
        // la entrada del pod es estereo: se juntan los dos lados en mono
        float entrada = (in[0][i] + in[1][i]) * 0.5f;
        float salida  = 0.0f;

        switch(estado)
        {
            case ESTADO_GRABANDO:
                // mientras se graba no suena nada, para que el parlante
                // no se vuelva a grabar (acople)
                if(grabar.AgregarMuestra(entrada))
                    TerminarGrabacion(); // se llego a los 6 s
                break;

            case ESTADO_EDITANDO:
                salida = modoEditar.SiguienteMuestra();
                break;

            case ESTADO_NEUTRO:
                salida = mezcla.SiguienteMuestra();
                break;

            default: break; // presentacion y guardando: silencio
        }

        out[0][i] = salida * volumen;
        out[1][i] = salida * volumen;
    }

    lucecitas.Actualizar(estado, mezcla, modoEditar);
}

// =============================================================
//  programa principal
// =============================================================

// la tarjeta sd llama a esta funcion mientras lee o escribe, para que la
// pantalla siga moviendose
void MostrarAvance(float avance)
{
    if(pantalla.vistaActual == VISTA_PRESENTACION)
        pantalla.avanceCarga = avance;
    pantalla.Actualizar();
}

int VistaSegunEstado(int estadoActual)
{
    switch(estadoActual)
    {
        case ESTADO_NEUTRO: return VISTA_NEUTRO;
        case ESTADO_GRABANDO: return VISTA_GRABACION;
        case ESTADO_EDITANDO: return VISTA_EDICION;
        case ESTADO_GUARDANDO: return VISTA_GUARDADO;
        default: return VISTA_PRESENTACION;
    }
}

// espera sin dejar de actualizar la pantalla
void EsperarHasta(uint32_t momento)
{
    while((int32_t)(System::GetNow() - momento) < 0)
        pantalla.Actualizar();
}

void GuardarEnMezcla()
{
    uint32_t inicio = System::GetNow();

    // primero se termina el desvanecer, para que se vea la grafica
    // congelada antes de que aparezca el circulo nuevo
    pantalla.vistaPedida = VISTA_GUARDADO;
    while(pantalla.vistaActual != VISTA_GUARDADO)
        pantalla.Actualizar();

    int indice = mezcla.Agregar(modoEditar.audioBase,
                                modoEditar.largo,
                                modoEditar.efectosUsados,
                                modoEditar.ultimoEfecto);
    if(indice >= 0)
        sdCard.GuardarAudio(mezcla, indice);

    // la animacion de guardado dura al menos 1,5 s para que se alcance a
    // ver, aunque la tarjeta haya sido mas rapida
    EsperarHasta(inicio + 1500);

    // recien ahora aparece el circulo nuevo y el contador sube en 1
    pantalla.audiosVisibles = mezcla.cantidadAudios;
    estado                  = ESTADO_NEUTRO; // sin reproducir (v02, 11)
}

int main(void)
{
    hw.Init();
    // 32 khz en vez de 48 khz: los audios ocupan un tercio menos (ver
    // ajustes.h)
    hw.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_32KHZ);
    // bloques de 32 muestras = 1 ms. asi los botones y los leds se
    // revisan 1000 veces por segundo
    hw.SetAudioBlockSize(32);
    float sampleRate = hw.AudioSampleRate();

    IniciarPerillas();
    grabar.Iniciar(sampleRate);
    modoEditar.Iniciar(sampleRate);
    mezcla.Iniciar();
    lucecitas.Iniciar(&hw);

    pantalla.mezcla     = &mezcla;
    pantalla.grabar     = &grabar;
    pantalla.modoEditar = &modoEditar;
    pantalla.sdCard     = &sdCard;
    pantalla.Iniciar(memoriaImagen);

    // el audio parte de inmediato para que las lucecitas funcionen durante
    // la presentacion. en ese estado no suena nada ni se leen botones
    hw.StartAdc();
    hw.StartAudio(AudioCallback);
    uint32_t encendido = System::GetNow();

    // ---- presentacion: mientras se ve, se carga la mezcla de la sd ----
    sdCard.mostrarAvance = MostrarAvance;
    pantalla.avanceCarga = 0.0f;
    sdCard.Cargar(mezcla);
    pantalla.avanceCarga    = -1.0f;
    pantalla.audiosVisibles = mezcla.cantidadAudios;
    // nombre (1,5 s) + animacion (1,5 s), aunque la carga sea mas rapida
    EsperarHasta(encendido + 3200);

    estado = ESTADO_NEUTRO;

    while(1)
    {
        // trabajos pesados pedidos por el audio
        modoEditar.Actualizar(); // aplica el efecto si hubo guardarEdicion

        if(pedirGuardarEnMezcla)
        {
            pedirGuardarEnMezcla = false;
            GuardarEnMezcla();
        }

        pantalla.vistaPedida = VistaSegunEstado(estado);
        pantalla.Actualizar();
    }
}
