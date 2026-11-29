#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "pico/time.h"

class DFPlayer {
public:
    void begin();
    void play(uint8_t track, bool repeat);
    void stop();
    void adjustVolume(int step);
    void queryCard();
    void update();

private:
    void readUart();
    void report(uint8_t command, uint16_t parameter);

    uint8_t volume_ = 8;
    uint8_t requestedTrack_ = 0;
    uint8_t playingTrack_ = 0;
    bool repeat_ = false;
    bool restartPending_ = false;
    bool volumePending_ = false;
    bool cardQueryPending_ = false;
    absolute_time_t commandReadyAt_ = nil_time;
    absolute_time_t statusAt_ = nil_time;
    absolute_time_t finishAllowedAt_ = nil_time;
    std::array<uint8_t, 10> received_{};
    std::size_t receivedLength_ = 0;
};
