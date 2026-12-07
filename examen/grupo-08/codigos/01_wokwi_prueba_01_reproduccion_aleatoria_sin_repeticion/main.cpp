// 9dB | Grupo 08 | Prototipo digital Wokwi
// C++ con Pico SDK. Sin Arduino. Buzzer = audio simulado.
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "hardware/pwm.h"
#include "hardware/clocks.h"
#include "control.hpp"
#include <cstdio>

namespace {
constexpr uint pines_botones[] = {2, 3, 4};
constexpr uint pin_perilla = 26, pin_buzzer = 15;
db9::Boton botones[3];
db9::Archivo archivo;
uint slice, canal;
uint8_t actual = 0, pendiente = 0, paso = 0;
uint32_t inicio_pendiente = 0, fin_paso = 0;
uint16_t adc_filtrado = 2048;
unsigned frecuencia_previa = 0;
bool semilla_lista = false;

void tono(unsigned hz) {
    if (hz == frecuencia_previa) return;
    frecuencia_previa = hz;
    pwm_set_chan_level(slice, canal, 0);
    if (!hz) return;
    // Divisor 64: incluso los tonos graves caben en un wrap de 16 bits.
    const uint32_t ciclos = clock_get_hz(clk_sys) / (64u * hz);
    const uint16_t wrap = static_cast<uint16_t>(ciclos - 1);
    pwm_set_wrap(slice, wrap);
    pwm_set_chan_level(slice, canal, ciclos / 2);
}
void aplicar_perilla() {
    if (!actual) { tono(0); return; }
    const auto base = db9::patrones[actual - 1][paso].hz;
    // Simula transformación de tono continua entre 70% y 130%.
    const unsigned porcentaje = 70 + (adc_filtrado * 60u) / 4095u;
    tono(base * porcentaje / 100u);
}
void solicitar(uint8_t id, uint32_t ahora) {
    bool interrupcion = actual || pendiente;
    actual = 0;
    tono(0);
    pendiente = id;
    inicio_pendiente = ahora + (interrupcion ? db9::pausa_ms : 0);
}
void actualizar_audio(uint32_t ahora) {
    if (pendiente && db9::vencido(ahora, inicio_pendiente)) {
        actual = pendiente; pendiente = 0; paso = 0;
        fin_paso = ahora + db9::patrones[actual - 1][paso].ms;
        printf("[9dB] Registro %02u | %s (tono de prueba)\n", (unsigned)actual, db9::nombres[actual - 1]);
    } else if (actual && db9::vencido(ahora, fin_paso)) {
        if (++paso == 6) {
            actual = 0;
            printf("[9dB] En espera\n");
        } else {
            fin_paso = ahora + db9::patrones[actual - 1][paso].ms;
        }
    }
    aplicar_perilla();
}
} // namespace

int main() {
    stdio_init_all();
    for (uint pin : pines_botones) {
        gpio_init(pin); gpio_set_dir(pin, GPIO_IN); gpio_pull_up(pin);
    }
    adc_init(); adc_gpio_init(pin_perilla); adc_select_input(0);
    gpio_set_function(pin_buzzer, GPIO_FUNC_PWM);
    slice = pwm_gpio_to_slice_num(pin_buzzer);
    canal = pwm_gpio_to_channel(pin_buzzer);
    pwm_config config = pwm_get_default_config();
    pwm_config_set_clkdiv(&config, 64.0f);
    pwm_init(slice, &config, false);
    pwm_set_chan_level(slice, canal, 0);
    pwm_set_enabled(slice, true);
    adc_filtrado = adc_read();
    printf("9dB | Listo: 1/2 explorar, 3 sorpresa.\n");
    while (true) {
        const uint32_t ahora = to_ms_since_boot(get_absolute_time());
        adc_filtrado = (7u * adc_filtrado + adc_read()) / 8u;
        bool pulsado[3];
        for (unsigned i = 0; i < 3; ++i)
            pulsado[i] = botones[i].actualizar(!gpio_get(pines_botones[i]), ahora);
        // Prioridad sorpresa si hay pulsaciones simultáneas; 1/2 comparten bolsa.
        if (pulsado[2]) {
            solicitar(db9::sorpresa, ahora);
        } else if (pulsado[0] || pulsado[1]) {
            if (!semilla_lista) {
                archivo.semilla(time_us_32() ^ (uint32_t(adc_filtrado) << 16));
                semilla_lista = true;
            }
            solicitar(archivo.siguiente(), ahora);
        }
        actualizar_audio(ahora);
        sleep_ms(5);
    }
}
