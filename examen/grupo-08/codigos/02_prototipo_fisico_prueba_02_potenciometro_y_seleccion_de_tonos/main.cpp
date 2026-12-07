// 9dB — Cápsula sonora interactiva | Volumen fijo y selección de tono.
// C++17 con Pico SDK. Utiliza el controlador DFPlayer del profesor sin modificarlo.
#include <cstdio>
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "hardware/uart.h"
#include "dfplayer.h"
#include "control.hpp"

namespace {
// Conserva las conexiones de audio que ya funcionaron con el ejemplo del profesor.
constexpr uint pin_tx = 0, pin_rx = 1, pin_busy = 2;
// GP2 pertenece a BUSY; el primer pulsador conserva GP15.
constexpr uint pines_botones[] = {15, 3, 4};
constexpr uint pin_perilla = 26; // ADC0, entre GND y 3V3.
// Fija el volumen al máximo admitido por el DFPlayer (0 a 30).
constexpr uint8_t volumen_fijo = 30;
// Cambiar a false si el giro del potenciómetro queda invertido.
constexpr bool izquierda_adc_bajo = true;
// Los MP3 originales son 0001-0010, los agudos 0011-0020,
// y los graves 0021-0030. El tono se selecciona al iniciar el audio.
// Mientras solo existan los diez originales, dejar esta opción en false.
// Activar true después de copiar las veinte variantes a la microSD.
constexpr bool variantes_disponibles = false;

// Reutiliza la lógica de selección y pulsaciones del prototipo Wokwi.
db9::Boton botones[3];
db9::Archivo archivo;
db9::Gestos gestos;
bool semilla_lista = false;
uint8_t pendiente = 0;
uint32_t inicio_pendiente = 0;
// Suaviza las lecturas analógicas para reducir fluctuaciones del B100K.
uint32_t adc_filtrado = 0;

bool sonando_antes = false;

// Devuelve el tiempo de funcionamiento en milisegundos.
uint32_t ahora_ms() { return to_ms_since_boot(get_absolute_time()); }

// Selecciona una versión de la misma grabación sin alterar su identidad.
// Si las variantes aún no están cargadas, siempre reproduce el original.
uint8_t archivo_segun_tono(uint8_t id) {
    if (!variantes_disponibles) return id;
    const uint32_t posicion = izquierda_adc_bajo ? adc_filtrado : 4095u - adc_filtrado;
    if (posicion < 1365u) return id + 10; // Izquierda: agudo.
    if (posicion > 2730u) return id + 20; // Derecha: grave.
    return id;                         // Centro: grabación original.
}

// Detiene el audio y agenda el próximo registro sin bloquear la pausa adicional.
void solicitar(uint8_t id) {
    dfplayer_detener(); // El controlador original espera 50 ms tras cada comando.
    pendiente = id;
    inicio_pendiente = ahora_ms() + db9::pausa_ms;
}

// Reproduce el archivo numérico cuando termina la pausa de silencio.
void actualizar_audio(uint32_t ahora) {
    if (!pendiente || !db9::vencido(ahora, inicio_pendiente)) return;
    const uint8_t id = pendiente;
    pendiente = 0;
    // Selecciona el archivo según la posición actual de la perilla.
    const uint8_t pista = archivo_segun_tono(id);
    // Reproduce el MP3 completo, sin temporizador de corte automático.
    dfplayer_reproducir_mp3(pista); // Comando 0x12: /mp3/NNNN.mp3.
    printf("[9dB] Registro %02u -> %04u.mp3%s\n", unsigned(id), unsigned(pista),
           id == db9::sorpresa ? " (secreto)" : "");
}

// Lee y suaviza el potenciómetro sin enviar comandos de volumen.
// No reinicia una grabación en curso: la próxima pulsación aplica el tono.
void actualizar_perilla() {
    adc_filtrado = (7u * adc_filtrado + adc_read()) / 8u;
}
} // namespace

int main() {
    // Inicializa el diagnóstico por USB, sin ocupar la UART0 del DFPlayer.
    stdio_init_all();
    // Configura los tres pulsadores activos en LOW y con pull-up interno.
    for (uint pin : pines_botones) {
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_IN);
        gpio_pull_up(pin);
    }
    // Inicializa el conversor analógico y lee la posición inicial de la perilla.
    adc_init();
    adc_gpio_init(pin_perilla);
    adc_select_input(0);
    adc_filtrado = adc_read();
    // Inicializa el reproductor mediante las funciones originales del profesor.
    dfplayer_iniciar(uart0, pin_tx, pin_rx, pin_busy);
    // El potenciómetro ya no controla el volumen; se fija al máximo.
    dfplayer_volumen(volumen_fijo);
    // No reproduce automáticamente: espera una acción del usuario.
    dfplayer_detener();
    printf("9dB listo. Tres botones; los tres juntos activan el secreto.\n");

    while (true) {
        const uint32_t ahora = ahora_ms();
        uint8_t sostenidos = 0, nuevos = 0;
        // Filtra rebotes y construye una máscara con los botones presionados.
        for (unsigned i = 0; i < 3; ++i) {
            if (botones[i].actualizar(!gpio_get(pines_botones[i]), ahora))
                nuevos |= 1u << i;
            if (botones[i].presionado()) sostenidos |= 1u << i;
        }
        // Identifica una pulsación individual o la combinación de los tres botones.
        const uint8_t evento = gestos.actualizar(sostenidos, nuevos, ahora);
        if (evento == db9::sorpresa) {
            solicitar(db9::sorpresa); // El registro 10 nunca entra al sorteo.
        } else if (evento) {
            // Usa el tiempo de la primera interacción para variar el orden aleatorio.
            if (!semilla_lista) {
                archivo.semilla(time_us_32() ^ (adc_filtrado << 16));
                semilla_lista = true;
            }
            const uint8_t id = archivo.siguiente(evento - 1);
            printf("[9dB] Boton %u -> registro %02u\n", unsigned(evento), unsigned(id));
            solicitar(id);
        }
        // Atiende la reproducción y la perilla sin esperar al final de la grabación.
        actualizar_audio(ahora_ms());
        actualizar_perilla();
        // BUSY permite observar el inicio y el final del audio real.
        const bool sonando = dfplayer_esta_sonando();
        if (sonando != sonando_antes) {
            printf(sonando ? "[9dB] Sonando\n" : "[9dB] Silencio\n");
            sonando_antes = sonando;
        }
        sleep_ms(5);
    }
}
