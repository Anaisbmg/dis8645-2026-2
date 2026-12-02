#include "boton.h"

//////////////////////////////////////////
// PIN DEL BOTON
//////////////////////////////////////////

// el boton se encuentra conectado al gpio 14 de la raspberry pi pico 2w
// a diferencia de los potenciometros no necesita pasar por el multiplexor porque no requiere una lectura analogica
// solamente se necesita distinguir entre dos estados, presionado y sin presionar
// por esta razon se utiliza directamente una entrada digital de la raspberry

const uint8_t pinBoton = 14;

//////////////////////////////////////////
// ANTIRREBOTE
//////////////////////////////////////////

// cuando se presiona un boton fisico sus contactos internos pueden abrirse y cerrarse varias veces antes de estabilizarse
// este comportamiento se conoce como rebote mecanico
// si no se considera este fenomeno la raspberry podria interpretar una sola pulsacion como varias
// en este caso provocaria que la maquina se encienda y apague varias veces con una misma pulsacion

// para evitar esto se establece un tiempo de antirrebote de 50 ms
// antes de aceptar un cambio se comprueba que la lectura se mantenga estable durante ese intervalo
// esto permite distinguir una pulsacion real de las variaciones producidas por el contacto mecanico del boton

const uint32_t tiempoAntirrebote = 50;

//////////////////////////////////////////
// VARIABLES
//////////////////////////////////////////

// se guarda la ultima lectura del boton para poder compararla con la siguiente
// como se utiliza una resistencia pull-up la logica del boton se encuentra invertida
// true corresponde al boton sin presionar
// false corresponde al boton presionado

static bool ultimaLectura = true;

// se guarda por separado el ultimo estado estable del boton
// este valor no necesariamente coincide con la ultima lectura porque esta podria ser parte de un rebote
// solamente se modifica cuando la nueva lectura se mantiene durante el tiempo de antirrebote

static bool estadoEstable = true;

// con esta variable se guarda el momento en que se detecto el ultimo cambio de lectura
// posteriormente se utiliza para calcular cuanto tiempo lleva manteniendose ese valor
// uint32_t permite almacenar numeros enteros sin signo de 32 bits
// en este caso se utiliza para almacenar tiempos expresados en milisegundos

static uint32_t tiempoUltimoCambio = 0;

// con static se limita el acceso directo a estas variables al archivo boton.cpp
// sus valores se mantienen durante toda la ejecucion del programa
// esto permite conservar la informacion entre una llamada y otra de la funcion sin tener que acceder a estas variables desde el main

//////////////////////////////////////////
// INICIAR BOTON
//////////////////////////////////////////

// con esta funcion se realiza la configuracion inicial del boton
// se establece el funcionamiento del gpio y se obtiene el estado inicial del boton
// esta funcion se llama desde el main al iniciar el programa

void iniciarBoton() {

    // con gpio_init se inicializa el gpio 14 para poder utilizarlo como un pin de entrada digital
    gpio_init(pinBoton);

    // con gpio_set_dir se establece la direccion en la que funciona el pin
    // gpio_in indica que el pin funciona como entrada
    // se utiliza una entrada porque la raspberry recibe informacion proveniente del boton
    gpio_set_dir(pinBoton, GPIO_IN);

    // con gpio_pull_up se activa la resistencia pull-up interna de la raspberry
    // esta resistencia permite mantener el pin en un estado alto cuando el boton no se encuentra presionado
    // sin esta resistencia el pin podria quedar flotando y entregar valores inesperados
    // esto significa que su estado podria cambiar sin que exista una pulsacion real
    gpio_pull_up(pinBoton);

    // al utilizar pull-up la logica del boton queda invertida
    // boton sin presionar = 1 = true
    // boton presionado    = 0 = false
    // esto ocurre porque al presionar el boton se conecta el gpio directamente a gnd
    // gnd corresponde a la referencia de 0 voltios del circuito

    // con gpio_get se obtiene el estado digital actual del pin
    // este valor se guarda como la primera lectura del boton
    ultimaLectura = gpio_get(pinBoton);

    // se utiliza la lectura inicial como primer estado estable
    // esto permite comenzar con una referencia del estado real del boton al iniciar el programa
    estadoEstable = ultimaLectura;

    // con get_absolute_time se obtiene el tiempo actual del sistema
    // con to_ms_since_boot se convierte ese tiempo en milisegundos transcurridos desde que se inicio la raspberry
    // este valor se guarda como referencia inicial para calcular posteriormente el tiempo de antirrebote

    tiempoUltimoCambio =
        to_ms_since_boot(get_absolute_time());
}

//////////////////////////////////////////
// LEER BOTON
//////////////////////////////////////////

// con esta funcion se comprueba si se produjo una nueva pulsacion del boton
// no solamente se comprueba si el boton esta presionado sino tambien si acaba de cambiar de estado
// esto permite que mantener presionado el boton no genere varias acciones consecutivas
// bool indica que la funcion devuelve true o false
// true corresponde a una nueva pulsacion valida
// false indica que no se produjo una nueva pulsacion

bool botonEncendidoPresionado() {

    // con gpio_get se obtiene el estado actual del boton
    // como se utiliza una entrada digital solamente se pueden obtener dos valores
    // este valor se guarda en una variable local para compararlo con las lecturas anteriores
    bool lectura = gpio_get(pinBoton);

    // se obtiene el tiempo en el que se esta realizando la lectura
    // este valor permite calcular cuanto tiempo ha pasado desde el ultimo cambio detectado

    uint32_t tiempoActual =
        to_ms_since_boot(get_absolute_time());

    //////////////////////////////////////////
    // DETECTAR CAMBIO DE LECTURA
    //////////////////////////////////////////

    // se compara la lectura actual con la lectura anterior
    // el operador != permite comprobar si dos valores son distintos
    // si los valores son distintos significa que se produjo un cambio en la señal del boton
    // este cambio todavia no se considera una pulsacion valida porque podria corresponder a un rebote

    if (lectura != ultimaLectura) {

        // se guarda el momento en que se detecto el cambio
        // con esto se reinicia el conteo del tiempo de antirrebote
        // si la lectura vuelve a cambiar antes de los 50 ms el tiempo se reinicia nuevamente
        tiempoUltimoCambio = tiempoActual;

        // se guarda la lectura actual como ultima lectura
        // esto permite utilizarla como referencia durante la siguiente llamada de la funcion
        ultimaLectura = lectura;
    }

    //////////////////////////////////////////
    // COMPROBAR ESTABILIDAD
    //////////////////////////////////////////

    // se resta el momento del ultimo cambio al tiempo actual
    // con esta operacion se obtiene la cantidad de milisegundos durante los cuales la lectura no ha cambiado
    // el operador >= permite comprobar si el resultado es mayor o igual al tiempo de antirrebote

    // por ejemplo si el ultimo cambio ocurrio en el milisegundo 1000
    // y el tiempo actual corresponde al milisegundo 1030
    // solamente han pasado 30 ms por lo que el cambio todavia no se considera valido

    // si el tiempo actual corresponde al milisegundo 1050
    // significa que la lectura se mantuvo durante 50 ms y se puede comprobar el nuevo estado

    if (tiempoActual - tiempoUltimoCambio >= tiempoAntirrebote) {

        // una vez transcurrido el tiempo de antirrebote se compara la lectura con el ultimo estado estable
        // esto permite comprobar si realmente existe un nuevo estado del boton
        // si ambos valores son iguales significa que no existe un cambio nuevo

        if (lectura != estadoEstable) {

            // como la lectura se mantuvo durante al menos 50 ms se considera un cambio estable
            // se reemplaza el estado estable anterior por el nuevo valor
            estadoEstable = lectura;

            //////////////////////////////////////////
            // DETECTAR NUEVA PULSACION
            //////////////////////////////////////////

            // con la resistencia pull-up el valor false corresponde al boton presionado
            // con == se comprueba si el nuevo estado estable corresponde a ese valor
            // solamente se devuelve true cuando existe un cambio hacia el estado presionado

            if (estadoEstable == false) {

                // con return true se informa al main que se produjo una nueva pulsacion valida
                // posteriormente el main comprueba si corresponde encender o apagar la maquina
                // return tambien termina la ejecucion de la funcion en ese momento
                return true;
            }

            // si el nuevo estado estable corresponde a true significa que se libero el boton
            // este cambio se guarda para poder detectar correctamente la siguiente pulsacion
            // no se devuelve true porque liberar el boton no debe encender ni apagar la maquina

            // de esta manera se distingue entre presionar, mantener presionado y liberar el boton
            // mientras se mantiene presionado no existe otro cambio de estado por lo que no se genera una nueva pulsacion
        }
    }

    // si ninguna de las condiciones anteriores confirma una nueva pulsacion se devuelve false
    // esto puede ocurrir porque el boton no cambio de estado, porque se encuentra dentro del tiempo de antirrebote o porque se libero

    // no se utiliza sleep_ms para esperar los 50 ms
    // en vez de detener el programa se comprueba el tiempo transcurrido en cada llamada de la funcion
    // esto permite que el main continue revisando los potenciometros y los sonidos mientras se comprueba la estabilidad del boton

    return false;
}