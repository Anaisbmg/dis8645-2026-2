// Posición 3 — Envolvente cíclica: el volumen sube y baja en bucle
//   (nunca baja de 0.15, para que no quede en silencio)
//   Perilla 1: attack   0.005 s a 1.5 s (log)
//   Perilla 2: release  0.02 s a 2.0 s  (log)
#pragma once
#include "../Efecto.h"

class EfectoEnvolvente : public Efecto
{
  public:
    EfectoEnvolvente() : Efecto("Envolvente") {}

    float Procesar(float x) override
    {
        if(!env.IsRunning()) // termina un ciclo -> parte otro
            env.Trigger();
        return x * env.Process();
    }

  protected:
    void Preparar() override
    {
        env.Init(sampleRate);
        env.SetMin(0.15f);
        env.SetMax(1.0f);
    }

    void Actualizar() override
    {
        env.SetTime(daisysp::ADENV_SEG_ATTACK, MapaLog(parametro1, 0.005f, 1.5f));
        env.SetTime(daisysp::ADENV_SEG_DECAY, MapaLog(parametro2, 0.02f, 2.0f));
    }

  private:
    daisysp::AdEnv env;
};
