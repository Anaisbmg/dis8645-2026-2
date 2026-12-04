#include "pico/stdlib.h"

#include "DFPlayer.h"
#include "MPR121.h"
#include "Sampler.h"

int main() {
    stdio_init_all();

    constexpr uint8_t kSensorAddress = 0x5A;
    constexpr uint kVolumePin = 26; // GP26 / ADC0, pin físico 31.
    constexpr uint kMultiTouchLedPin = 13; // GP13, pin físico 17.
    constexpr Sampler::PowerControl kPowerControl{
        22, // SW1, pin físico 29.
        20, // LED verde, pin físico 26.
        21, // LED rojo, pin físico 27.
    };
    constexpr std::array<uint, 4> kRouteLedPins{16, 17, 18, 19};
    MPR121 first({i2c0, kSensorAddress, 4, 5, 12});
    MPR121 second({i2c1, kSensorAddress, 2, 3, 9});
    DFPlayer audio;
    Sampler sampler({first, 15}, {second, 14}, audio, kVolumePin, kRouteLedPins,
                    kPowerControl, kMultiTouchLedPin);

    sampler.begin();
    while (true) {
        sampler.update();
        sleep_ms(5);
    }
}
