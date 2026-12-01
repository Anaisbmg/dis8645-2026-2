#ifndef AMPLIFICADOR_H
#define AMPLIFICADOR_H

#include <cstddef>
#include <cstdint>

// Salida de audio I2S para el MAX98357A.
// Pines del esquematico: DIN=GP20, BCLK=GP18, LRC=GP19.
// La funcion enviarBloque NO espera si el sistema de audio
// todavia no tiene un bloque libre: devuelve false y se reintenta.

class Amplificador {
public:
    Amplificador(uint8_t pinDIN = 20, uint8_t pinBCLK = 18, uint8_t pinLRC = 19);

    bool iniciar(uint32_t frecuenciaMuestreo = 22050);

    // Recibe muestras mono PCM de 16 bits y las duplica a L/R.
    // cantidad corresponde a cuadros mono (maximo 256 por llamada).
    bool enviarBloque(const int16_t* muestras, size_t cantidad);

    void detener();
    void reanudar();
    bool estaIniciado() const;

private:
    uint8_t pinDIN;
    uint8_t pinBCLK;
    uint8_t pinLRC;
    uint32_t frecuenciaMuestreo;
    bool iniciado;
    bool activo;
};

#endif
