// Te escucho sonar, Santiago — prueba de cuatro electrodos.
#include <array>
#include <cstdint>
#include <cstdio>

#include "hardware/i2c.h"
#include "pico/stdlib.h"

#include "dfplayer.h"

namespace {
constexpr uint LED_PIN = 15;
constexpr uint I2C_SDA_PIN = 4;
constexpr uint I2C_SCL_PIN = 5;
constexpr uint8_t MPR121_ADDR = 0x5A;
constexpr uint8_t TOUCH_THRESHOLD = 60;
constexpr uint8_t RELEASE_THRESHOLD = 20;
constexpr uint8_t ELECTRODE_COUNT = 4;
constexpr uint16_t ELECTRODE_MASK = (1u << ELECTRODE_COUNT) - 1;
constexpr uint I2C_TIMEOUT_US = 2000;

constexpr uint8_t REG_TOUCHSTATUS = 0x00;
constexpr uint8_t REG_MHDR = 0x2B;
constexpr uint8_t REG_THRESH_BASE = 0x41;
constexpr uint8_t REG_DEBOUNCE = 0x5B;
constexpr uint8_t REG_CONFIG1 = 0x5C;
constexpr uint8_t REG_CONFIG2 = 0x5D;
constexpr uint8_t REG_ECR = 0x5E;
constexpr uint8_t REG_SOFTRESET = 0x80;

class MPR121 {
public:
    explicit MPR121(i2c_inst_t* i2c, uint8_t addr) : i2c_(i2c), addr_(addr) {}

    bool begin() {
        if (!writeReg(REG_SOFTRESET, 0x63)) return false;
        sleep_ms(5);
        if (!writeReg(REG_ECR, 0x00)) return false;

        // Filtros de línea base del código original del sensor.
        constexpr uint8_t baseline[] = {
            0x01, 0x01, 0x00, 0x00, // Flanco ascendente
            0x01, 0x01, 0xFF, 0x02, // Flanco descendente
            0x00, 0x00, 0x00        // Electrodo tocado
        };
        for (uint8_t offset = 0; offset < sizeof(baseline); ++offset) {
            if (!writeReg(REG_MHDR + offset, baseline[offset])) return false;
        }
        for (uint8_t electrode = 0; electrode < ELECTRODE_COUNT; ++electrode) {
            const uint8_t reg = REG_THRESH_BASE + 2 * electrode;
            if (!writeReg(reg, TOUCH_THRESHOLD) ||
                !writeReg(reg + 1, RELEASE_THRESHOLD)) return false;
        }

        // Conserva la configuración de carga y el filtro de la prueba original.
        constexpr uint8_t config2 = 0x20;
        constexpr uint8_t runMode = 0x80 | ELECTRODE_COUNT;
        if (!writeReg(REG_DEBOUNCE, 0x00) ||
            !writeReg(REG_CONFIG1, 0x10) ||
            !writeReg(REG_CONFIG2, config2) ||
            !writeReg(REG_ECR, runMode)) return false;
        sleep_ms(10);
        uint8_t check = 0;
        return readReg(REG_CONFIG2, &check, 1) && check == config2;
    }

    bool touched(uint16_t& mask) {
        uint8_t bytes[2]{};
        if (!readReg(REG_TOUCHSTATUS, bytes, sizeof(bytes))) return false;
        mask = ((static_cast<uint16_t>(bytes[1]) << 8) | bytes[0]) & ELECTRODE_MASK;
        return true;
    }

private:
    bool writeReg(uint8_t reg, uint8_t value) {
        const uint8_t data[] = {reg, value};
        return i2c_write_timeout_us(i2c_, addr_, data, sizeof(data), false,
                                    I2C_TIMEOUT_US) == sizeof(data);
    }

    bool readReg(uint8_t reg, uint8_t* dest, size_t len) {
        if (i2c_write_timeout_us(i2c_, addr_, &reg, 1, true, I2C_TIMEOUT_US) != 1) {
            return false;
        }
        return i2c_read_timeout_us(i2c_, addr_, dest, len, false, I2C_TIMEOUT_US) ==
               static_cast<int>(len);
    }

    i2c_inst_t* i2c_;
    uint8_t addr_;
};

class TouchInput {
public:
    void update(uint16_t mask, DFPlayer& audio) {
        if (mask == previousMask_) return;
        uint32_t mostRecent = 0;
        uint8_t track = 0;
        for (uint8_t electrode = 0; electrode < ELECTRODE_COUNT; ++electrode) {
            const uint16_t bit = 1u << electrode;
            if ((mask & bit) == 0) continue;

            if ((previousMask_ & bit) == 0) {
                pressOrder_[electrode] = ++pressNumber_;
                std::printf("Contacto en ELE%u.\n", electrode);
            }
            if (pressOrder_[electrode] > mostRecent) {
                mostRecent = pressOrder_[electrode];
                track = electrode + 1;
            }
        }

        if (track != activeTrack_) {
            if (track == 0) {
                audio.stop();
                pressNumber_ = 0;
            } else {
                audio.play(track, true);
            }
            activeTrack_ = track;
        }
        previousMask_ = mask;
    }

private:
    uint16_t previousMask_ = 0;
    uint8_t activeTrack_ = 0;
    uint32_t pressNumber_ = 0;
    std::array<uint32_t, ELECTRODE_COUNT> pressOrder_{};
};

void handleConsole(DFPlayer& audio) {
    static uint8_t nextTrack = 1;
    switch (getchar_timeout_us(0)) {
        case '?':
            std::puts("p: siguiente pista, s: detener, +/-: volumen, ?: microSD.");
            audio.queryCard();
            break;
        case 'p':
        case 'P':
            audio.play(nextTrack, false);
            nextTrack = nextTrack % ELECTRODE_COUNT + 1;
            break;
        case 's':
        case 'S':
            audio.stop();
            break;
        case '+':
            audio.adjustVolume(1);
            break;
        case '-':
            audio.adjustVolume(-1);
            break;
    }
}
} // namespace

int main() {
    stdio_init_all();

    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);
    gpio_put(LED_PIN, false);

    i2c_init(i2c0, 400'000);
    gpio_set_function(I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA_PIN);
    gpio_pull_up(I2C_SCL_PIN);

    DFPlayer audio;
    audio.begin();
    std::puts("Santiago: MPR121 y DFPlayer. Usa ? para diagnostico.");

    MPR121 sensor(i2c0, MPR121_ADDR);
    TouchInput touch;
    bool sensorReady = false;
    unsigned readErrors = 0;
    absolute_time_t retryAt = get_absolute_time();
    absolute_time_t blinkAt = get_absolute_time();

    while (true) {
        handleConsole(audio);

        if (!sensorReady && time_reached(retryAt)) {
            sensorReady = sensor.begin();
            readErrors = 0;
            retryAt = make_timeout_time_ms(1000);
            if (sensorReady) {
                std::puts("MPR121 listo (0x5A). Toca ELE0 a ELE3.");
                gpio_put(LED_PIN, false);
            } else {
                std::puts("MPR121 sin respuesta. Revisa 3V3, GND, GP4 y GP5.");
            }
        }

        if (sensorReady) {
            uint16_t mask = 0;
            if (sensor.touched(mask)) {
                readErrors = 0;
                gpio_put(LED_PIN, mask != 0);
                touch.update(mask, audio);
            } else if (++readErrors >= 3) {
                touch.update(0, audio);
                gpio_put(LED_PIN, false);
                sensorReady = false;
                retryAt = make_timeout_time_ms(1000);
                std::puts("Se perdio la lectura del MPR121. Reintentando.");
            }
        } else if (time_reached(blinkAt)) {
            gpio_put(LED_PIN, !gpio_get(LED_PIN));
            blinkAt = make_timeout_time_ms(125);
        }

        audio.update();
        sleep_ms(20);
    }
}
