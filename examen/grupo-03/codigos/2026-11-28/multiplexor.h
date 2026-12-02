#ifndef MULTIPLEXOR_H
#define MULTIPLEXOR_H

// con estas primeras lineas se evita que el archivo se incluya mas de una vez durante la compilacion
// ifndef comprueba si MULTIPLEXOR_H todavia no esta definido
// define establece ese identificador para evitar que se repitan las declaraciones

#include "pico/stdlib.h"

// esta biblioteca permite acceder a las funciones y tipos de datos del sdk de la raspberry pi pico 2w
// entre estos se encuentran las funciones para configurar y controlar los pines gpio

//////////////////////////////////////////
// INICIAR MULTIPLEXOR
//////////////////////////////////////////

// con esta funcion se realiza la configuracion inicial del multiplexor
// se configuran los pines de seleccion s0, s1, s2 y s3 como salidas digitales
// estos pines permiten indicar al multiplexor cual de sus 16 canales debe conectar
// tambien se configura la entrada analogica de la raspberry encargada de recibir la señal del multiplexor
// void indica que la funcion realiza una accion pero no devuelve ningun valor
void iniciarMultiplexor();

//////////////////////////////////////////
// SELECCIONAR CANAL
//////////////////////////////////////////

// con esta funcion se selecciona uno de los 16 canales disponibles del multiplexor
// cada canal corresponde a una entrada en la que se puede conectar un potenciometro
// mediante los cuatro pines de seleccion se representa el numero del canal en codigo binario
// esto permite conectar los nueve potenciometros utilizando una sola entrada analogica de la raspberry
// uint8_t corresponde a un numero entero sin signo de 8 bits que permite almacenar valores entre 0 y 255
// en este caso solo se utilizan los valores entre 0 y 15 que corresponden a los canales del multiplexor
void seleccionarCanal(uint8_t canal);

//////////////////////////////////////////
// LEER CANAL
//////////////////////////////////////////

// con esta funcion se obtiene la lectura analogica del potenciometro conectado al canal seleccionado
// primero se selecciona el canal correspondiente y luego se realiza la lectura de la señal
// el parametro canal indica cual de las 16 entradas del multiplexor se debe leer
// la lectura analogica de la raspberry tiene una resolucion de 12 bits
// esto significa que la posicion del potenciometro se representa mediante un valor entre 0 y 4095
// uint16_t corresponde a un numero entero sin signo de 16 bits que permite almacenar valores entre 0 y 65535
// se utiliza este tipo de dato porque el valor de la lectura analogica supera la capacidad de uint8_t
// a diferencia de void esta funcion devuelve un valor que posteriormente se utiliza para interpretar la posicion del potenciometro
uint16_t leerCanal(uint8_t canal);

// con endif se cierra la condicion que se establecio al comienzo del archivo
// en este archivo solo se declaran las funciones para que puedan utilizarse desde otros archivos del programa
// el desarrollo de cada una de estas funciones se encuentra en multiplexor.cpp
#endif