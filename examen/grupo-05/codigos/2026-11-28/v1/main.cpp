// MPR121 touch (copper wire) -> toggle LED
// Board: Raspberry Pi Pico 2 W  |  Language: C++ (Pico SDK)
//
// Wiring:
//   MPR121 VIN -> 3V3(OUT) (pin 36)
//   MPR121 GND -> GND      (pin 38)
//   MPR121 SDA -> GP4      (pin 6)
//   MPR121 SCL -> GP5      (pin 7)
//   MPR121 pin 0 (electrode 0) -> copper wire (the "switch")
//   LED anode (+, long leg) -> 220 ohm resistor -> GP15 (pin 20)
//   LED cathode (-, short leg) -> GND

#include <cstdint>
#include <cstdio>

#include "pico/stdlib.h"
#include "hardware/i2c.h"

// ---------- Configuration ----------
static constexpr uint LED_PIN       = 15;
static constexpr uint I2C_SDA_PIN   = 4;
static constexpr uint I2C_SCL_PIN   = 5;
static constexpr uint8_t MPR121_ADDR = 0x5A;   // default (ADDR pin to GND)
static constexpr uint8_t WIRE_ELECTRODE = 0;   // electrode number the wire is on
static constexpr uint8_t TOUCH_THRESHOLD   = 60;
static constexpr uint8_t RELEASE_THRESHOLD = 20;

#define I2C_PORT i2c0

// ---------- MPR121 registers ----------
static constexpr uint8_t REG_TOUCHSTATUS = 0x00;
static constexpr uint8_t REG_MHDR = 0x2B;
static constexpr uint8_t REG_THRESH_BASE = 0x41;
static constexpr uint8_t REG_DEBOUNCE = 0x5B;
static constexpr uint8_t REG_CONFIG1 = 0x5C;
static constexpr uint8_t REG_CONFIG2 = 0x5D;
static constexpr uint8_t REG_ECR = 0x5E;
static constexpr uint8_t REG_SOFTRESET = 0x80;

class MPR121 {
public:
    explicit MPR121(i2c_inst_t *i2c, uint8_t addr) : i2c_(i2c), addr_(addr) {}

    bool begin() {
        // Soft reset
        if (!writeReg(REG_SOFTRESET, 0x63)) return false;
        sleep_ms(5);

        writeReg(REG_ECR, 0x00); // stop mode to change settings

        // Baseline filtering (same values as Adafruit library)
        writeReg(REG_MHDR + 0, 0x01); // MHD rising
        writeReg(REG_MHDR + 1, 0x01); // NHD rising
        writeReg(REG_MHDR + 2, 0x00); // NCL rising
        writeReg(REG_MHDR + 3, 0x00); // FDL rising
        writeReg(REG_MHDR + 4, 0x01); // MHD falling
        writeReg(REG_MHDR + 5, 0x01); // NHD falling
        writeReg(REG_MHDR + 6, 0xFF); // NCL falling
        writeReg(REG_MHDR + 7, 0x02); // FDL falling
        writeReg(REG_MHDR + 8, 0x00); // NHD touched
        writeReg(REG_MHDR + 9, 0x00); // NCL touched
        writeReg(REG_MHDR + 10, 0x00); // FDL touched

        // Touch / release thresholds for all 12 electrodes
        for (uint8_t i = 0; i < 12; i++) {
            writeReg(REG_THRESH_BASE + 2 * i, TOUCH_THRESHOLD);
            writeReg(REG_THRESH_BASE + 2 * i + 1, RELEASE_THRESHOLD);
        }

        writeReg(REG_DEBOUNCE, 0x00);
        writeReg(REG_CONFIG1, 0x10); // 16uA charge current
        writeReg(REG_CONFIG2, 0x20); // 0.5us charge time, 4x samples, 1ms period

        writeReg(REG_ECR, 0x8F); // enable 12 electrodes, run mode
        sleep_ms(10);

        // Sanity check: CONFIG2 should read back 0x20
        uint8_t check = 0;
        if (!readReg(REG_CONFIG2, &check, 1)) return false;
        return check == 0x20;
    }

    // Returns 12-bit mask of touched electrodes
    uint16_t touched() {
        uint8_t buf[2] = {0, 0};
        if (!readReg(REG_TOUCHSTATUS, buf, 2)) return 0;
        return (static_cast<uint16_t>(buf[1] << 8) | buf[0]) & 0x0FFF;
    }

private:
    bool writeReg(uint8_t reg, uint8_t value) {
        uint8_t data[2] = {reg, value};
        return i2c_write_blocking(i2c_, addr_, data, 2, false) == 2;
    }

    bool readReg(uint8_t reg, uint8_t *dst, size_t len) {
        if (i2c_write_blocking(i2c_, addr_, &reg, 1, true) != 1) return false;
        return i2c_read_blocking(i2c_, addr_, dst, len, false) == static_cast<int>(len);
    }

    i2c_inst_t *i2c_;
    uint8_t addr_;
};

int main() {
    stdio_init_all();

    // LED
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);
    gpio_put(LED_PIN, false);

    // I2C
    i2c_init(I2C_PORT, 400 * 1000);
    gpio_set_function(I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA_PIN);
    gpio_pull_up(I2C_SCL_PIN);

    sleep_ms(1500); // give the USB serial monitor time to connect

    MPR121 touch(I2C_PORT, MPR121_ADDR);
    if (!touch.begin()) {
        printf("MPR121 not found! Check wiring (SDA=GP4, SCL=GP5, 3V3, GND).\n");
        // Blink fast forever to signal the error
        while (true) {
            gpio_put(LED_PIN, !gpio_get(LED_PIN));
            sleep_ms(100);
        }
    }
    printf("MPR121 ready. Touch the copper wire to toggle the LED.\n");

    bool ledOn = false;
    bool wasTouched = false;

    while (true) {
        bool isTouched = (touch.touched() >> WIRE_ELECTRODE) & 0x01;

        // Toggle only on the moment of touch (rising edge)
        if (isTouched && !wasTouched) {
            ledOn = !ledOn;
            gpio_put(LED_PIN, ledOn);
            printf("Touch! LED is now %s\n", ledOn ? "ON" : "OFF");
        }
        wasTouched = isTouched;

        sleep_ms(20);
    }
}
