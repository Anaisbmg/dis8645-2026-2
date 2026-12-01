#ifndef BOTON_H
#define BOTON_H

// con estas primeras lineas se evita que el archivo se incluya mas de una vez durante la compilacion
// ifndef comprueba si BOTON_H todavia no esta definido
// define establece ese identificador para evitar que se repitan las declaraciones

#include "pico/stdlib.h"

// esta biblioteca permite acceder a las funciones necesarias para configurar el pin del boton, leer su estado y trabajar con intervalos de tiempo

//////////////////////////////////////////
// INICIAR BOTON
//////////////////////////////////////////

// con esta funcion se realiza la configuracion inicial del pin al que se encuentra conectado el boton
// el pin se configura como entrada digital porque recibe una señal en vez de enviarla
// esto permite que la raspberry pueda distinguir cuando el boton se encuentra presionado o liberado
// esta funcion se llama desde el main al iniciar el programa
// void indica que la funcion realiza una accion pero no devuelve ningun valor

void iniciarBoton();

//////////////////////////////////////////
// DETECTAR PULSACION
//////////////////////////////////////////

// con esta funcion se comprueba si se produjo una nueva pulsacion del boton
// bool corresponde a un tipo de dato que solamente puede contener dos valores
// true indica que se detecto una nueva pulsacion
// false indica que no se detecto una nueva pulsacion

// no es lo mismo detectar el estado del boton que detectar una nueva pulsacion
// el estado indica si el boton se encuentra presionado en un determinado momento
// la pulsacion corresponde al cambio entre el estado liberado y presionado

// se necesita distinguir entre ambos para evitar que la maquina se encienda y apague constantemente cuando se mantiene presionado el boton
// de esta manera cada pulsacion permite realizar un solo cambio en el estado general de la maquina
// si la maquina se encuentra apagada la pulsacion permite encenderla
// si la maquina se encuentra encendida la pulsacion permite apagarla
// esta ultima comprobacion se realiza posteriormente en el main

bool botonEncendidoPresionado();

// con endif se cierra la condicion establecida al comienzo del archivo
// en este archivo solamente se declaran las funciones para que puedan utilizarse desde otros archivos del programa
// el desarrollo de estas funciones se encuentra en boton.cpp

#endif