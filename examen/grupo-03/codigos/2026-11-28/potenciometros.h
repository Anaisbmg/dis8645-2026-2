#ifndef POTENCIOMETROS_H
#define POTENCIOMETROS_H

// con estas primeras lineas se evita que el archivo se incluya mas de una vez durante la compilacion
// ifndef comprueba si POTENCIOMETROS_H todavia no esta definido
// define establece ese identificador para evitar que se repitan las declaraciones

#include "pico/stdlib.h"
#include "categorias.h"

// esta biblioteca permite utilizar las funciones y los tipos de datos del sdk de la raspberry pi pico 2w
// entre estos se encuentran uint16_t y uint32_t que se utilizan para guardar las lecturas y los tiempos

//////////////////////////////////////////
// DATOS GENERALES
//////////////////////////////////////////

// la maquina se divide en cuatro categorias correspondientes a mamiferos, aves, anfibios e insectos
// cada categoria contiene tres especies correspondientes a las zonas norte, centro y sur
// con const se establece que estos valores no se pueden modificar durante la ejecucion del programa
// con int se almacenan valores numericos enteros
const int cantidadCategorias = 4;
const int especiesPorCategoria = 3;

//////////////////////////////////////////
// CATEGORIAS
//////////////////////////////////////////

// con enum se crea un tipo de dato que permite asociar un nombre a un valor numerico
// en este caso cada categoria se asocia a un numero entre 0 y 3
// esto permite identificar las categorias mediante sus nombres en vez de utilizar directamente numeros
// tambien permite recorrer las cuatro categorias mediante un for sin tener que crear una funcion distinta para cada una
// los numeros coinciden con las posiciones de los arreglos que se utilizan para almacenar las especies y densidades



//////////////////////////////////////////
// LECTURA DE POTENCIOMETROS
//////////////////////////////////////////

// con estas funciones se obtienen las lecturas analogicas de los nueve potenciometros
// cuatro corresponden a la seleccion de especies, cuatro a la densidad y uno al tempo general
// las lecturas se obtienen mediante la biblioteca del multiplexor
// en esta etapa solamente se obtiene el valor analogico sin interpretar su significado

// con esta funcion se lee el potenciometro encargado de seleccionar la especie de una categoria
// se recibe como parametro la categoria para identificar cual de los cuatro potenciometros se debe leer
// uint16_t permite devolver un numero entero sin signo de 16 bits
// se utiliza este tipo de dato porque la lectura analogica puede alcanzar valores entre 0 y 4095
uint16_t leerPerillaEspecie(Categoria categoria);

// con esta funcion se lee el potenciometro encargado de modificar la densidad de una categoria
// cada categoria tiene su propio potenciometro de densidad para controlar de manera independiente la probabilidad de aparicion de sus sonidos
// al igual que en la funcion anterior se recibe la categoria para identificar el potenciometro correspondiente
// se devuelve la lectura analogica sin convertirla todavia en un porcentaje
uint16_t leerPerillaDensidad(Categoria categoria);

// con esta funcion se lee el potenciometro encargado del tempo general
// a diferencia de los anteriores no recibe una categoria como parametro porque existe un solo potenciometro de tempo para toda la maquina
// este determina cada cuanto tiempo se realizan los sorteos de probabilidad de las cuatro categorias
uint16_t leerPerillaTempo();

//////////////////////////////////////////
// CONVERSION A ESPECIE
//////////////////////////////////////////

// con esta funcion se transforma la lectura analogica del potenciometro en una de las tres especies disponibles
// el parametro posicion corresponde al valor analogico obtenido mediante el multiplexor
// el parametro especieAnterior corresponde a la ultima especie confirmada
// se utiliza la especie anterior para aplicar un sistema de histeresis
// la histeresis permite establecer un margen entre los rangos de seleccion de cada especie
// esto evita que pequeñas variaciones de la lectura generen cambios constantes cuando el potenciometro se encuentra cerca del limite entre dos especies
// con int se devuelve un numero entero que permite identificar la especie seleccionada

int convertirAEspecie(
    uint16_t posicion,
    int especieAnterior
);

//////////////////////////////////////////
// CONVERSION A DENSIDAD
//////////////////////////////////////////

// con esta funcion se transforma la lectura analogica del potenciometro en un porcentaje entre 0 y 100
// este porcentaje corresponde a la probabilidad de aparicion de un sonido en cada pulso cuando la categoria se encuentra disponible
// una densidad de 0 impide que se generen nuevos sonidos
// una densidad de 50 corresponde aproximadamente a un 50% de probabilidad de aparicion en cada sorteo
// una densidad de 100 permite que el resultado del sorteo sea siempre favorable
// esto no significa que el sonido se reproduzca constantemente porque tambien depende del tempo y del estado de reproduccion de la categoria
// la densidad no modifica directamente el volumen ni la duracion del sonido
// se devuelve un numero entero que posteriormente se utiliza en el sistema de probabilidades del main

int convertirADensidad(uint16_t posicion);

//////////////////////////////////////////
// CONVERSION A TEMPO
//////////////////////////////////////////

// con esta funcion se transforma la lectura analogica del potenciometro de tempo en un valor entre 40 y 200 bpm
// bpm corresponde a la cantidad de pulsos por minuto
// el tempo determina la frecuencia con la que se realizan los sorteos de probabilidad
// a menor tempo existe una mayor distancia temporal entre los pulsos
// a mayor tempo existe una menor distancia temporal entre los pulsos
// esto genera mas oportunidades de aparicion de los sonidos dentro de un mismo periodo de tiempo
// el tempo afecta a las cuatro categorias de manera simultanea pero no modifica directamente la velocidad de reproduccion de los audios

int convertirATempo(uint16_t posicion);

//////////////////////////////////////////
// DURACION DE PASO
//////////////////////////////////////////

// con esta funcion se calcula cuanto tiempo debe pasar entre un pulso y el siguiente
// se recibe como parametro el tempo expresado en bpm
// para obtener la duracion de un pulso en milisegundos se divide la cantidad de milisegundos que tiene un minuto por el tempo
// por ejemplo un tempo de 60 bpm genera un pulso cada 1000 ms
// un tempo de 120 bpm genera un pulso cada 500 ms
// un tempo de 200 bpm genera un pulso cada 300 ms
// con uint32_t se devuelve un numero entero sin signo que representa el intervalo en milisegundos
// este valor se utiliza en el main para calcular el momento en que corresponde realizar el siguiente sorteo
// la duracion del paso es independiente de la duracion de los audios

uint32_t duracionDePaso(int tempo);

//////////////////////////////////////////
// NOMBRE DE LAS CATEGORIAS
//////////////////////////////////////////

// con esta funcion se obtiene el nombre de una categoria a partir del valor numerico asociado mediante enum
// por ejemplo si se recibe la categoria asociada al valor 0 se devuelve el nombre correspondiente a mamiferos
// esto permite imprimir los nombres de las categorias en consola en vez de mostrar solamente sus numeros
// char corresponde al tipo de dato utilizado para representar caracteres
// con char* se hace referencia a una cadena de caracteres mediante un puntero
// const indica que los caracteres de esa cadena no se deben modificar mediante el puntero
// esta funcion se utiliza principalmente para observar el funcionamiento de la maquina durante las pruebas

const char* nombreCategoria(Categoria categoria);

// con endif se cierra la condicion establecida al comienzo del archivo
// en este archivo solamente se declaran las funciones y los datos necesarios para utilizarlas desde otros archivos
// el desarrollo de las funciones se encuentra en potenciometros.cpp

#endif