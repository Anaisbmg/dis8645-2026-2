#include "multiplexor.h"
#include "hardware/adc.h"

// Pines fijados por el esquematico aprobado.
static constexpr uint PIN_S0 = 2;
static constexpr uint PIN_S1 = 3;
static constexpr uint PIN_S2 = 4;
static constexpr uint PIN_S3 = 5;
static constexpr uint PIN_ADC = 26; // COM del 74HC4067 -> ADC0

void iniciarMultiplexor() {
    gpio_init(PIN_S0); gpio_set_dir(PIN_S0, GPIO_OUT);
    gpio_init(PIN_S1); gpio_set_dir(PIN_S1, GPIO_OUT);
    gpio_init(PIN_S2); gpio_set_dir(PIN_S2, GPIO_OUT);
    gpio_init(PIN_S3); gpio_set_dir(PIN_S3, GPIO_OUT);
    adc_init();
    adc_gpio_init(PIN_ADC);
    adc_select_input(0);
}

void seleccionarCanal(uint8_t canal) {
    if (canal > 15) return;
    gpio_put(PIN_S0, (canal >> 0) & 1);
    gpio_put(PIN_S1, (canal >> 1) & 1);
    gpio_put(PIN_S2, (canal >> 2) & 1);
    gpio_put(PIN_S3, (canal >> 3) & 1);
    sleep_us(8); // asentamiento del multiplexor
}

uint16_t leerCanal(uint8_t canal) {
    seleccionarCanal(canal);
    (void)adc_read(); // descartar primera conversion tras cambiar canal
    uint32_t suma = 0;
    for (int i=0; i<4; ++i) suma += adc_read();
    return static_cast<uint16_t>(suma / 4);
}
