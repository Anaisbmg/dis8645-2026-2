#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "DFPlayer.h"
#include "MPR121.h"

class Sampler {
public:
    struct Module {
        MPR121& sensor;
        uint ledPin;
    };

    struct PowerControl {
        uint switchPin;
        uint onLedPin;
        uint offLedPin;
    };

    Sampler(Module first, Module second, DFPlayer& audio, uint volumePin,
            std::array<uint, 4> routeLedPins, PowerControl powerControl, uint multiTouchLedPin);
    void begin();
    void update();

private:
    void updatePowerSwitch();
    void updateTouches();
    void updateVolume();
    void handleConsole();
    void printDiagnostics() const;

    std::array<Module, 2> modules_;
    DFPlayer& audio_;
    uint volumePin_;
    std::array<uint, 4> routeLedPins_;
    PowerControl powerControl_;
    uint multiTouchLedPin_;
    absolute_time_t switchStableAt_ = nil_time;
    bool switchClosed_ = false;
    bool enabled_ = false;
    absolute_time_t volumeSampleAt_ = nil_time;
    int filteredAdc_ = 0;
    int knobVolume_ = -1;
    uint32_t previousTouches_ = 0;
    uint8_t activeTrack_ = 0;
};
