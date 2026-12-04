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

    Sampler(Module first, Module second, DFPlayer& audio, uint volumePin,
            std::array<uint, 4> routeLedPins);
    void begin();
    void update();

private:
    void updateTouches();
    void updateVolume();
    void handleConsole();
    void printDiagnostics() const;

    // Dos MPR121 admiten hasta 12 contactos cada uno.
    static constexpr std::size_t kMaxContacts = 24;

    std::array<Module, 2> modules_;
    DFPlayer& audio_;
    uint volumePin_;
    std::array<uint, 4> routeLedPins_;
    absolute_time_t volumeSampleAt_ = nil_time;
    int filteredAdc_ = 0;
    int knobVolume_ = -1;
    std::array<uint64_t, kMaxContacts> pressOrder_{};
    uint64_t pressNumber_ = 0;
    uint32_t previousTouches_ = 0;
    uint8_t activeTrack_ = 0;
};
