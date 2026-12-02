#include "potenciometros.h"
#include "multiplexor.h"

// se incluye la biblioteca del multiplexor porque los nueve potenciometros se encuentran conectados a este
// con la funcion leerCanal se obtienen las lecturas analogicas que posteriormente se convierten en especies, densidad o tempo

//////////////////////////////////////////
// CANALES DEL MULTIPLEXOR
//////////////////////////////////////////

// la maquina utiliza nueve potenciometros
// cuatro para seleccionar especies
// cuatro para modificar la densidad
// uno para modificar el tempo general
// cada potenciometro se encuentra conectado a un canal distinto del multiplexor

//////////////////////////////////////////
// POTENCIOMETROS DE ESPECIE
//////////////////////////////////////////

// segun las conexiones realizadas en wokwi las cuatro perillas superiores se encuentran conectadas a los canales pares
// con este arreglo se guarda el numero del canal correspondiente a cada categoria
// las posiciones del arreglo coinciden con los valores definidos en enum Categoria
// por ejemplo mamiferos corresponde a la posicion 0 del arreglo y se encuentra conectado al canal 0

const uint8_t canalesEspecie[4] = {
    0,  // anfibios - pot1
    2,  // aves - pot2
    4,  // insectos - pot3
    6   // mamiferos - pot4
};

//////////////////////////////////////////
// POTENCIOMETROS DE DENSIDAD
//////////////////////////////////////////

// las cuatro perillas inferiores se encuentran conectadas a los canales impares del multiplexor
// cada una modifica la densidad de la categoria que tiene directamente arriba
// se utiliza el mismo orden de las categorias para relacionar cada potenciometro de especie con su respectivo potenciometro de densidad

const uint8_t canalesDensidad[4] = {
    1,  // anfibios - pot5
    3,  // aves - pot6
    5,  // insectos - pot7
    7   // mamiferos - pot8
};

//////////////////////////////////////////
// POTENCIOMETRO DE TEMPO
//////////////////////////////////////////

// el tempo afecta a las cuatro categorias de manera simultanea
// por esta razon solamente se utiliza un potenciometro conectado al canal 8 del multiplexor
// no es necesario utilizar un arreglo porque existe un solo canal asociado al tempo

const uint8_t canalTempo = 8;

//////////////////////////////////////////
// RANGOS GENERALES
//////////////////////////////////////////

// el conversor analogico digital de la raspberry pi pico 2w tiene una resolucion de 12 bits
// esto significa que existen 4096 valores posibles desde 0 hasta 4095
// el valor 0 corresponde al extremo inferior del recorrido del potenciometro
// el valor 4095 corresponde al extremo superior
// este valor maximo se utiliza como referencia para convertir las lecturas analogicas a otros rangos numericos

const int valorMaximoADC = 4095;

// se establece un rango inicial de tempo entre 40 y 200 bpm
// estos limites determinan la cantidad minima y maxima de pulsos por minuto
// los valores se pueden modificar posteriormente dependiendo de como funcione la interaccion con los sonidos reales

const int tempoMinimo = 0;
const int tempoMaximo = 100;

//////////////////////////////////////////
// LIMITES DE LAS ESPECIES
//////////////////////////////////////////

// para seleccionar las tres especies de cada categoria se divide el recorrido del potenciometro en tres partes
// cada parte corresponde a un rango de valores analogicos

// especie 1:    0 - 1365
// especie 2: 1366 - 2730
// especie 3: 2731 - 4095

// con estos valores se establecen los limites entre una especie y la siguiente
// limiteEspecie1 corresponde al inicio del rango de la segunda especie
// limiteEspecie2 corresponde al inicio del rango de la tercera especie

const int limiteEspecie1 = 1366;
const int limiteEspecie2 = 2731;

//////////////////////////////////////////
// HISTERESIS
//////////////////////////////////////////

// durante las pruebas aparecieron cambios constantes de especie cuando el potenciometro se encontraba justo entre dos rangos
// esto ocurre porque pequeñas variaciones de la señal analogica pueden hacer que la lectura pase de un lado al otro del limite
// como consecuencia se genera informacion innecesaria en consola y cambios de especie que no corresponden a movimientos intencionales

// para reducir este problema se establece un margen de tolerancia alrededor de cada limite
// este sistema se conoce como histeresis
// consiste en considerar la especie que se encontraba seleccionada anteriormente antes de confirmar una nueva especie
// en vez de utilizar el mismo limite para cambiar en ambas direcciones se establecen dos limites distintos
// para avanzar hacia la siguiente especie se debe superar el limite mas el margen
// para regresar a la especie anterior se debe bajar del limite menos el margen

// por ejemplo el primer limite se encuentra en 1366
// para pasar de la especie 1 a la 2 se debe alcanzar un valor de 1466
// para regresar de la especie 2 a la 1 se debe bajar de 1266
// esto genera una zona de tolerancia en la que se mantiene la especie seleccionada anteriormente

const int margenEspecie = 100;

//////////////////////////////////////////
// LEER POTENCIOMETRO DE ESPECIE
//////////////////////////////////////////

// con esta funcion se obtiene la lectura analogica del potenciometro encargado de seleccionar la especie
// se recibe como parametro la categoria que se quiere leer
// uint16_t permite devolver un numero entero sin signo de 16 bits que puede almacenar la lectura del adc

uint16_t leerPerillaEspecie(Categoria categoria) {

    // se busca dentro del arreglo canalesEspecie el canal asociado a la categoria
    // como cada categoria tiene un valor numerico se puede utilizar directamente como posicion del arreglo
    // por ejemplo aves tiene el valor 1 por lo que se accede a la posicion 1 del arreglo y se obtiene el canal 2
    uint8_t canal = canalesEspecie[categoria];

    // con leerCanal se obtiene el promedio de las lecturas analogicas del canal correspondiente
    // esta funcion se encuentra desarrollada en la biblioteca del multiplexor
    uint16_t posicion = leerCanal(canal);

    // con return se devuelve la lectura analogica sin convertirla todavia en una especie
    // la conversion se realiza por separado para distinguir la lectura del potenciometro de la interpretacion de su valor
    return posicion;
}

//////////////////////////////////////////
// LEER POTENCIOMETRO DE DENSIDAD
//////////////////////////////////////////

// con esta funcion se obtiene la lectura analogica del potenciometro de densidad de una categoria
// funciona de la misma manera que la lectura de especie pero utiliza el arreglo canalesDensidad

uint16_t leerPerillaDensidad(Categoria categoria) {

    // se obtiene el canal asociado al potenciometro de densidad de la categoria recibida
    uint8_t canal = canalesDensidad[categoria];

    // se realiza la lectura analogica mediante la biblioteca del multiplexor
    uint16_t posicion = leerCanal(canal);

    // se devuelve el valor analogico para posteriormente convertirlo en un porcentaje de densidad
    return posicion;
}

//////////////////////////////////////////
// LEER POTENCIOMETRO DE TEMPO
//////////////////////////////////////////

// con esta funcion se obtiene la lectura analogica del potenciometro de tempo general
// no se recibe una categoria porque existe un solo potenciometro encargado de controlar el tempo de toda la maquina

uint16_t leerPerillaTempo() {

    // se lee directamente el canal 8 mediante la variable canalTempo
    // no es necesario buscar el canal dentro de un arreglo
    uint16_t posicion = leerCanal(canalTempo);

    // se devuelve la lectura analogica para posteriormente convertirla en un valor de tempo
    return posicion;
}

//////////////////////////////////////////
// CONVERTIR A ESPECIE
//////////////////////////////////////////

// con esta funcion se transforma la lectura analogica en una de las tres especies disponibles
// se reciben dos parametros para realizar la conversion
// posicion corresponde a la lectura actual del potenciometro
// especieAnterior corresponde a la ultima especie confirmada
// con estos dos valores se aplica la histeresis para evitar cambios constantes entre especies
// la funcion devuelve un numero entero entre 1 y 3 que representa la especie seleccionada

int convertirAEspecie(
    uint16_t posicion,
    int especieAnterior
) {

    // primero se comprueba si existe una especie seleccionada anteriormente
    // esto permite realizar una primera conversion al encender la maquina sin aplicar todavia la histeresis
    // || corresponde a un o logico por lo que basta con que una de las dos condiciones se cumpla
    // si la especie anterior es menor a 1 o mayor a 3 se considera que no existe una seleccion valida

    if (especieAnterior < 1 || especieAnterior > 3) {

        // se multiplica la lectura analogica por la cantidad de especies disponibles
        // posteriormente se divide el resultado por la cantidad total de valores posibles del adc
        // como se trabaja con numeros enteros los decimales del resultado se descartan
        // con esto se distribuye el recorrido del potenciometro en tres rangos numericos
        // el resultado puede ser 0, 1 o 2

        int especie =
            (posicion * especiesPorCategoria) / 4096;

        // se suma 1 porque las especies se identifican mediante los numeros 1, 2 y 3 en vez de comenzar desde cero
        return especie + 1;
    }

    //////////////////////////////////////////
    // ESPECIE 1
    //////////////////////////////////////////

    // si la especie seleccionada anteriormente corresponde a la primera se comprueba si la nueva lectura supera alguno de los limites superiores

    if (especieAnterior == 1) {

        // primero se comprueba si la lectura supera el segundo limite mas el margen de tolerancia
        // esto permite pasar directamente de la especie 1 a la especie 3 cuando se gira rapidamente el potenciometro
        // se comprueba primero este limite porque de lo contrario se podria seleccionar la especie 2 antes de evaluar la tercera

        if (posicion >= limiteEspecie2 + margenEspecie) {
            return 3;
        }

        // para pasar de la especie 1 a la especie 2 se debe alcanzar el primer limite mas el margen
        // 1366 + 100 corresponde a una lectura de 1466
        // con >= se comprueba si la posicion es mayor o igual a ese valor

        if (posicion >= limiteEspecie1 + margenEspecie) {
            return 2;
        }

        // si no se supera ninguno de los limites anteriores se mantiene seleccionada la especie 1
        // esto evita que pequeñas variaciones alrededor del primer limite produzcan cambios innecesarios
        return 1;
    }

    //////////////////////////////////////////
    // ESPECIE 2
    //////////////////////////////////////////

    // si la especie seleccionada anteriormente corresponde a la segunda existen dos posibles direcciones de cambio
    // se puede regresar a la primera especie o avanzar hacia la tercera

    if (especieAnterior == 2) {

        // para regresar a la especie 1 se debe bajar del primer limite menos el margen de tolerancia
        // 1366 - 100 corresponde a una lectura de 1266
        // se utiliza un limite inferior distinto al que se utiliza para avanzar hacia la especie 2
        // esta diferencia entre ambos limites permite mantener estable la seleccion

        if (posicion < limiteEspecie1 - margenEspecie) {
            return 1;
        }

        // para avanzar hacia la especie 3 se debe alcanzar el segundo limite mas el margen de tolerancia
        // 2731 + 100 corresponde a una lectura de 2831

        if (posicion >= limiteEspecie2 + margenEspecie) {
            return 3;
        }

        // si no se cumplen las condiciones anteriores se mantiene seleccionada la especie 2
        return 2;
    }

    //////////////////////////////////////////
    // ESPECIE 3
    //////////////////////////////////////////

    // si la especie seleccionada anteriormente corresponde a la tercera se comprueba si la lectura disminuyo lo suficiente para cambiar de especie

    if (especieAnterior == 3) {

        // primero se comprueba si la lectura se encuentra por debajo del primer limite menos el margen
        // esto permite pasar directamente de la especie 3 a la especie 1 sin tener que seleccionar primero la especie 2

        if (posicion < limiteEspecie1 - margenEspecie) {
            return 1;
        }

        // para regresar a la especie 2 se debe bajar del segundo limite menos el margen de tolerancia
        // 2731 - 100 corresponde a una lectura de 2631

        if (posicion < limiteEspecie2 - margenEspecie) {
            return 2;
        }

        // si no se cumplen las condiciones anteriores se mantiene seleccionada la especie 3
        return 3;
    }

    // se deja un return adicional para asegurar que la funcion siempre devuelva un valor
    // si no se cumple ninguna de las condiciones anteriores se conserva la especie que se encontraba seleccionada
    return especieAnterior;
}

//////////////////////////////////////////
// CONVERTIR A DENSIDAD
//////////////////////////////////////////

// con esta funcion se transforma la lectura analogica del potenciometro en un porcentaje de densidad
// a diferencia de la seleccion de especies no se divide el recorrido en tres rangos
// se utiliza todo el recorrido del potenciometro para obtener valores entre 0 y 100

// la densidad corresponde a la probabilidad de aparicion de los sonidos de una categoria
// 0%   = no se generan nuevos sonidos
// 50%  = aproximadamente un 50% de probabilidad de aparicion en cada pulso disponible
// 100% = siempre se permite intentar generar un sonido en cada pulso disponible

// ojo la densidad no corresponde al volumen del sonido
// no se modifica que tan fuerte suena el animal sino la probabilidad de que aparezca dentro del paisaje sonoro
// tampoco significa que una especie pueda reproducirse encima de si misma
// la comprobacion del estado de reproduccion se realiza posteriormente en el main

int convertirADensidad(uint16_t posicion) {

    // se multiplica la lectura analogica por 100 para establecer el rango del porcentaje
    // posteriormente se divide por el valor maximo del adc que corresponde a 4095
    // con esta operacion se establece una relacion proporcional entre la posicion del potenciometro y la densidad

    // por ejemplo
    // posicion 0    = densidad 0%
    // posicion 2048 = densidad 50%
    // posicion 4095 = densidad 100%

    // como se trabaja con numeros enteros los decimales del resultado se descartan
    // el redondeo a intervalos de 5% se realiza posteriormente en el main

    int densidad =
        (posicion * 100) / valorMaximoADC;

    // se devuelve el porcentaje obtenido para utilizarlo en el sistema de probabilidades
    return densidad;
}

//////////////////////////////////////////
// CONVERTIR A TEMPO
//////////////////////////////////////////

// con esta funcion se transforma la lectura analogica del potenciometro en un tempo entre 40 y 200 bpm
// el tempo corresponde a la cantidad de pulsos que ocurren dentro de un minuto
// en cada pulso se evalua la probabilidad de aparicion de los sonidos de las categorias disponibles
// a mayor tempo se generan mas oportunidades de aparicion dentro de un mismo periodo de tiempo

// ojo el tempo no modifica la velocidad de reproduccion ni la duracion de los audios
// solamente modifica cada cuanto tiempo existe la posibilidad de generar un nuevo sonido

int convertirATempo(uint16_t posicion) {
    // En esta version el potenciometro representa tiempo historico 0-100.
    return static_cast<int>((static_cast<uint32_t>(posicion) * 100) / 4095);
}

//////////////////////////////////////////
// DURACION DE CADA PASO
//////////////////////////////////////////

// con esta funcion se calcula cuanto tiempo debe pasar entre un pulso y el siguiente
// se recibe como parametro el tempo expresado en bpm
// bpm corresponde a la cantidad de pulsos por minuto
// como el programa trabaja con tiempos expresados en milisegundos se debe realizar una conversion

// un minuto tiene 60 segundos y cada segundo tiene 1000 milisegundos
// por lo tanto un minuto corresponde a 60000 milisegundos
// al dividir este valor por la cantidad de pulsos por minuto se obtiene el intervalo entre cada pulso

// ejemplos
// 40 bpm  = 1500 ms por paso
// 60 bpm  = 1000 ms por paso
// 120 bpm = 500 ms por paso
// 200 bpm = 300 ms por paso

// mientras mayor sea el tempo menor sera la distancia temporal entre los pulsos
// la duracion del paso no corresponde a la duracion de los sonidos
// corresponde al intervalo entre las evaluaciones de probabilidad

uint32_t duracionDePaso(int tempo) {

    // primero se comprueba que el tempo recibido sea mayor a cero
    // esto permite evitar una division por cero o la utilizacion de un tempo negativo
    // si se recibe un valor invalido se devuelve un intervalo de 1000 ms como valor de respaldo
    // este intervalo corresponde a un tempo de 60 bpm

    if (tempo <= 0) {
        return 1000;
    }

    // se divide la cantidad de milisegundos que contiene un minuto por el tempo recibido
    // con return se devuelve directamente el resultado de la operacion
    // uint32_t permite almacenar el intervalo como un numero entero sin signo
    // este valor se utiliza en el main para establecer el momento en que corresponde realizar el siguiente pulso

    return 60000 / tempo;
}

//////////////////////////////////////////
// NOMBRES DE LAS CATEGORIAS
//////////////////////////////////////////

// con esta funcion se obtiene el nombre de cada categoria para imprimirlo en la consola
// en vez de mostrar solamente el numero asociado a la categoria se devuelve una cadena de caracteres
// const char* corresponde a un puntero que permite acceder a una cadena de caracteres que no se debe modificar
// de esta manera la informacion que aparece durante las pruebas es mas facil de interpretar

const char* nombreCategoria(Categoria categoria) {

    // con switch se evalua el valor recibido y se compara con distintas opciones
    // cada case corresponde a una de las categorias definidas anteriormente mediante enum
    // cuando el valor recibido coincide con uno de los casos se devuelve el nombre correspondiente
    // no es necesario utilizar break porque return termina directamente la ejecucion de la funcion

    switch (categoria) {

        // si la categoria corresponde al valor 0 se devuelve el nombre mamiferos
        case MAMIFEROS:
            return "Mamiferos";

        // si la categoria corresponde al valor 1 se devuelve el nombre aves
        case AVES:
            return "Aves";

        // si la categoria corresponde al valor 2 se devuelve el nombre anfibios
        case ANFIBIOS:
            return "Anfibios";

        // si la categoria corresponde al valor 3 se devuelve el nombre insectos
        case INSECTOS:
            return "Insectos";

        // default se ejecuta cuando el valor recibido no coincide con ninguno de los casos anteriores
        // esto permite devolver un mensaje identificable en caso de recibir una categoria invalida
        default:
            return "Desconocida";
    }
}