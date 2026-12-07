// 9dB | Grupo 08 | Prototipo digital Wokwi
// C++ con Pico SDK. Sin Arduino. Buzzer = audio simulado.
// Importa las funciones de la Pico para GPIO, temporización y comunicación de diagnóstico.
#include "pico/stdlib.h"
// Importa el conversor analógico-digital que permite leer el potenciómetro.
#include "hardware/adc.h"
// Importa PWM para generar la señal de frecuencia del buzzer.
#include "hardware/pwm.h"
// Permite consultar la frecuencia del reloj del microcontrolador.
#include "hardware/clocks.h"
// Incorpora la lógica de botones, selección de sonidos y combinación secreta.
#include "control.hpp"
// Permite imprimir mensajes en el monitor serie.
#include <cstdio>

// Agrupa las variables y funciones internas del programa.
namespace {
// Define los pines GPIO de los tres botones físicos.
constexpr uint pines_botones[] = {2, 3, 4};
// Define el pin analógico del potenciómetro y la salida PWM del buzzer.
constexpr uint pin_perilla = 26, pin_buzzer = 15;
// Crea tres objetos que filtran el rebote de cada botón.
db9::Boton botones[3];
// Crea el archivo lógico que organiza y selecciona los registros sonoros.
db9::Archivo archivo;
// Crea el detector de pulsaciones individuales y del gesto secreto.
db9::Gestos gestos;
// Almacena el bloque y canal PWM correspondientes al buzzer.
uint slice, canal;
// Guarda el sonido activo, el siguiente solicitado y la posición en su patrón.
uint8_t actual = 0, pendiente = 0, paso = 0;
// Guarda los tiempos de inicio y fin sin detener la lectura de los botones.
uint32_t inicio_pendiente = 0, fin_paso = 0;
// Inicializa la lectura filtrada del potenciómetro en su punto medio.
uint16_t adc_filtrado = 2048;
// Recuerda la frecuencia anterior para evitar actualizar PWM innecesariamente.
unsigned frecuencia_previa = 0;
// Indica si el generador pseudoaleatorio ya fue inicializado.
bool semilla_lista = false;

// Genera una señal PWM para el buzzer; una frecuencia de cero representa silencio.
void tono(unsigned hz) {
    // Evita modificar la señal si la frecuencia solicitada no cambió.
    if (hz == frecuencia_previa) return;
    frecuencia_previa = hz;
    // Desactiva temporalmente la salida antes de ajustar la frecuencia.
    pwm_set_chan_level(slice, canal, 0);
    // Mantiene el buzzer en silencio cuando no se solicita un tono.
    if (!hz) return;
    // Divisor 64: incluso los tonos graves caben en un wrap de 16 bits.
    const uint32_t ciclos = clock_get_hz(clk_sys) / (64u * hz);
    const uint16_t wrap = static_cast<uint16_t>(ciclos - 1);
    // Configura el período de la onda PWM y luego un ciclo útil cercano al 50%.
    pwm_set_wrap(slice, wrap);
    pwm_set_chan_level(slice, canal, ciclos / 2);
}
// Lee el estado del sonido activo y aplica el cambio de tono simulado.
void aplicar_perilla() {
    // Si no hay reproducción, mantiene la salida en silencio.
    if (!actual) { tono(0); return; }
    // Obtiene la frecuencia original del paso actual del patrón.
    const auto base = db9::patrones[actual - 1][paso].hz;
    // Simula transformación de tono continua entre 70% y 130%.
    const unsigned porcentaje = 70 + (adc_filtrado * 60u) / 4095u;
    tono(base * porcentaje / 100u);
}
// Interrumpe la reproducción actual y programa la siguiente selección.
void solicitar(uint8_t id, uint32_t ahora) {
    // Detecta si ya había un sonido activo o pendiente.
    bool interrupcion = actual || pendiente;
    actual = 0;
    tono(0);
    // Guarda el nuevo registro y aplica una pausa breve si hubo interrupción.
    pendiente = id;
    inicio_pendiente = ahora + (interrupcion ? db9::pausa_ms : 0);
}
// Avanza la reproducción según el reloj sin bloquear el programa.
void actualizar_audio(uint32_t ahora) {
    // Inicia un registro cuando termina la pausa correspondiente.
    if (pendiente && db9::vencido(ahora, inicio_pendiente)) {
        // Activa el registro solicitado y comienza desde el primer paso.
        actual = pendiente; pendiente = 0; paso = 0;
        fin_paso = ahora + db9::patrones[actual - 1][paso].ms;
        // Muestra el nombre del registro en el monitor serie; no reproduce el MP3 real.
        printf("[9dB] Registro %02u | %s (tono de prueba)\n", (unsigned)actual, db9::nombres[actual - 1]);
    // Comprueba si finalizó el paso actual para avanzar al siguiente.
    } else if (actual && db9::vencido(ahora, fin_paso)) {
        // Al finalizar los seis pasos, vuelve al estado de espera.
        if (++paso == 6) {
            actual = 0;
            printf("[9dB] En espera\n");
        } else {
            // Programa el fin del nuevo paso del patrón.
            fin_paso = ahora + db9::patrones[actual - 1][paso].ms;
        }
    }
    // Actualiza el tono continuamente durante la reproducción.
    aplicar_perilla();
}
} // namespace

// Punto de entrada: inicializa el hardware y ejecuta el ciclo de interacción.
int main() {
    // Inicializa la comunicación de diagnóstico.
    stdio_init_all();
    // Configura los tres botones como entradas con resistencia pull-up interna.
    for (uint pin : pines_botones) {
        gpio_init(pin); gpio_set_dir(pin, GPIO_IN); gpio_pull_up(pin);
    }
    // Activa el ADC y selecciona GP26 (ADC0) para leer el potenciómetro.
    adc_init(); adc_gpio_init(pin_perilla); adc_select_input(0);
    // Asigna la función PWM al pin GP15 del buzzer.
    gpio_set_function(pin_buzzer, GPIO_FUNC_PWM);
    // Identifica el bloque y el canal PWM asociados a ese pin.
    slice = pwm_gpio_to_slice_num(pin_buzzer);
    canal = pwm_gpio_to_channel(pin_buzzer);
    // Configura el divisor de reloj e inicia PWM con la salida en silencio.
    pwm_config config = pwm_get_default_config();
    pwm_config_set_clkdiv(&config, 64.0f);
    pwm_init(slice, &config, false);
    // Desactiva temporalmente la salida antes de ajustar la frecuencia.
    pwm_set_chan_level(slice, canal, 0);
    pwm_set_enabled(slice, true);
    // Obtiene el valor inicial real del potenciómetro.
    adc_filtrado = adc_read();
    printf("9dB | Listo: 1, 2 y 3 exploran; los tres juntos activan el secreto.\n");
    // Repite la lectura de los controles y la actualización del audio continuamente.
    while (true) {
        // Consulta el tiempo transcurrido desde el encendido en milisegundos.
        const uint32_t ahora = to_ms_since_boot(get_absolute_time());
        // Suaviza las variaciones del potenciómetro mediante un filtro simple.
        adc_filtrado = (7u * adc_filtrado + adc_read()) / 8u;
        // Usa máscaras de bits para registrar botones sostenidos y nuevas pulsaciones.
        uint8_t sostenidos = 0, nuevos = 0;
        // Lee cada botón, filtra el rebote y registra su estado estable.
        for (unsigned i = 0; i < 3; ++i) {
            // Como se usa pull-up, una lectura baja significa que el botón está presionado.
            if (botones[i].actualizar(!gpio_get(pines_botones[i]), ahora))
                nuevos |= 1u << i;
            if (botones[i].presionado()) sostenidos |= 1u << i;
        }
        // Interpreta las pulsaciones para distinguir un botón de la combinación de tres.
        const uint8_t evento = gestos.actualizar(sostenidos, nuevos, ahora);
        // Si se detecta el gesto secreto, solicita exclusivamente el registro 10.
        if (evento == db9::sorpresa) {
            solicitar(db9::sorpresa, ahora);
        // Si se detecta una pulsación individual, selecciona uno de sus tres registros.
        } else if (evento) {
            // Inicializa el azar a partir del tiempo y la lectura del potenciómetro.
            if (!semilla_lista) {
                archivo.semilla(time_us_32() ^ (uint32_t(adc_filtrado) << 16));
                semilla_lista = true;
            }
            // Obtiene un registro del grupo correspondiente al botón presionado.
            const uint8_t id = archivo.siguiente(evento - 1);
            printf("[9dB] Boton %u selecciona registro %02u\n", (unsigned)evento, (unsigned)id);
            solicitar(id, ahora);
        }
        // Actualiza la reproducción sin esperar a que termine el sonido completo.
        actualizar_audio(ahora);
        // Establece un intervalo breve entre lecturas para mantener la respuesta del sistema.
        sleep_ms(5);
    }
}
