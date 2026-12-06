#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "pico/time.h"

class DFPlayer {
public:
    static constexpr int kMaxVolume = 30;

    void begin();
    void play(uint8_t track, bool repeat);
    void stop();
    bool stopPending() const { return playbackPending_ && requestedTrack_ == 0; }
    void update();
    bool takeError();
    void setVolume(int level, bool beforePlayback = false);
    int volume() const { return volume_; }
    void adjustVolume(int step);
    void queryCard();

private:
    void send(uint8_t command, uint16_t parameter = 0);
    void readUart();
    void handleResponse(uint8_t command, uint16_t parameter);

    uint8_t volume_ = 8;
    uint8_t requestedTrack_ = 0;
    uint8_t playingTrack_ = 0;
    bool repeat_ = false;
    bool playbackPending_ = false;
    bool volumePending_ = false;
    bool volumeBeforePlayback_ = false;
    bool cardQueryPending_ = false;
    bool errorPending_ = false;
    absolute_time_t commandReadyAt_ = nil_time;
    absolute_time_t finishAllowedAt_ = nil_time;
    std::array<uint8_t, 10> response_{};
    std::size_t responseLength_ = 0;
};
