// =============================================================
//  SDCard.h  -  guarda la mezcla en la tarjeta sd
// =============================================================
//  asi el conjuntoDeAudios queda almacenado aunque se apague el pod.
//  en la tarjeta (fat32) hay 2 archivos:
//    mezcla.wav -> los 60 s de la mezcla (32 khz, mono, 16 bits).
//                  se puede abrir en el computador para escucharla
//    audios.txt -> una linea por audio guardado, con los datos que usa la
//                  pantalla: segmento largo linea efectosUsados ultimoEfecto
//
//  al guardar un audio no se reescribe la mezcla entera (3,8 mb), solo
//  el tramo donde se sumo, para que el guardado sea rapido
//
//  todo esto se ejecuta en el programa principal, nunca en el audio,
//  porque la tarjeta es lenta
// =============================================================
#pragma once
#include "Mezcla.h"

enum ResultadoSD
{
    SD_BIEN = 0,
    SD_SIN_TARJETA,
    SD_ERROR,
};

class SDCard
{
  public:
    // true si la tarjeta esta y se pudo leer. si no, la mezcla vive solo
    // en la memoria y se pierde al apagar
    bool haySD;

    // se llama mientras se lee o escribe, con el avance de 0 a 1, para
    // que la pantalla y las lucecitas no se congelen
    void (*mostrarAvance)(float avance);

    // monta la tarjeta y carga la mezcla. si no existe, la crea vacia
    int Cargar(Mezcla& mezcla);

    // escribe el tramo del audio numero "indice" y la lista de audios
    int GuardarAudio(Mezcla& mezcla, int indice);

    int  Montar();
    int  CrearMezcla();
    int  LeerMezcla(Mezcla& mezcla);
    int  EscribirTramo(Mezcla& mezcla, size_t inicio, size_t largo);
    int  LeerLista(Mezcla& mezcla);
    int  EscribirLista(Mezcla& mezcla);
    void Avance(float avance);
};
