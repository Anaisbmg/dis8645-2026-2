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
            std::array<uint, 4> routeLedPins, uint switchPin);
    void begin();
    void update();

private:
    void updatePowerSwitch();
    void startRouteLedSweep();
    void updateRouteLedSweep();
    void updateTouches();
    void updateVolume();
    void handleConsole();
    void printDiagnostics() const;

    std::array<Module, 2> modules_;
    DFPlayer& audio_;
    uint volumePin_;
    std::array<uint, 4> routeLedPins_;
    uint switchPin_;
    absolute_time_t switchStableAt_ = nil_time;
    absolute_time_t routeLedBlinkAt_ = nil_time;
    absolute_time_t routeLedSweepAt_ = nil_time;
    absolute_time_t audioErrorUntil_ = nil_time;
    bool switchClosed_ = false;
    bool enabled_ = false;
    bool routeLedBlinking_ = false;
    bool routeLedBlinkOn_ = false;
    bool routeLedSweepActive_ = false;
    std::size_t routeLedSweepIndex_ = 0;
    absolute_time_t volumeSampleAt_ = nil_time;
    int filteredAdc_ = 0;
    int knobVolume_ = -1;
    uint8_t activeTrack_ = 0;
};
