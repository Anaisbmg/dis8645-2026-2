// Posición 9 — Velocidad: lee el audio más lento o más rápido
//   Perilla 1: speed  0.25x a 2.0x (al centro = 1.0x)
//   Perilla 2: inercia (suavizado)  0.0005 (lento) a 0.1 (inmediato)
//
//   Cambia la velocidad de lectura, y un PitchShifter corrige el tono
//   para que suene igual que el original (solo cambia la rapidez).
//   El PitchShifter ocupa mucha memoria: quien crea el efecto le pasa
//   un PitchShifter guardado en la SDRAM (ver ModoEditar.cpp).
#pragma once
#include "../Efecto.h"

class EfectoVelocidad : public Efecto
{
  public:
    explicit EfectoVelocidad(daisysp::PitchShifter* memoria)
    : Efecto("Velocidad"), ps(memoria)
    {
    }

    float Velocidad() override
    {
        // la velocidad real se acerca de a poco a la pedida
        velocidadActual += (velocidadObjetivo - velocidadActual) * inercia;
        return velocidadActual;
    }

    float Procesar(float x) override
    {
        // más rápido sube el tono: se baja lo mismo (y al revés)
        ps->SetTransposition(-12.0f * log2f(velocidadActual));
        return ps->Process(x);
    }

    bool TieneCola() override { return true; } // tiene un pequeño retardo

  protected:
    void Preparar() override
    {
        ps->Init(sampleRate);
        // al guardar, parte directo en la velocidad elegida
        Actualizar();
        velocidadActual = velocidadObjetivo;
    }

    void Actualizar() override
    {
        // izquierda: 0.25x ... 1x  |  centro: 1x  |  derecha: 1x ... 2x
        if(parametro1 < 0.5f)
            velocidadObjetivo = 0.25f * powf(4.0f, parametro1 * 2.0f);
        else
            velocidadObjetivo = powf(2.0f, (parametro1 - 0.5f) * 2.0f);

        inercia = MapaLog(parametro2, 0.0005f, 0.1f);
    }

  private:
    daisysp::PitchShifter* ps;
    float                  velocidadObjetivo = 1.0f;
    float                  velocidadActual   = 1.0f;
    float                  inercia           = 0.01f;
};
