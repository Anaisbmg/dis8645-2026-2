#include "DFPlayer.h"

#include <algorithm>
#include <cstdio>

#include "hardware/uart.h"
#include "pico/stdlib.h"

namespace {
constexpr uint kTxPin = 0;
constexpr uint kRxPin = 1;
constexpr uint kBaud = 9'600;
constexpr uint kCommandGapMs = 100;
constexpr uint kFinishGuardMs = 150;

constexpr uint8_t kPlayByIndex = 0x03;
constexpr uint8_t kSetVolume = 0x06;
constexpr uint8_t kSelectSource = 0x09;
constexpr uint8_t kStop = 0x16;
constexpr uint8_t kTrackFinished = 0x3D;
constexpr uint8_t kError = 0x40;
constexpr uint8_t kSdFileCount = 0x48;
constexpr uint16_t kMicroSd = 2;

using Frame = std::array<uint8_t, 10>;

constexpr uint16_t checksum(const Frame& frame) {
    uint16_t sum = 0;
    for (std::size_t index = 1; index <= 6; ++index) {
        sum += frame[index];
    }
    return static_cast<uint16_t>(0 - sum);
}

constexpr Frame makeFrame(uint8_t command, uint16_t parameter) {
    Frame frame{0x7E, 0xFF, 0x06, command, 0,
                static_cast<uint8_t>(parameter >> 8),
                static_cast<uint8_t>(parameter), 0, 0, 0xEF};
    const uint16_t check = checksum(frame);
    frame[7] = static_cast<uint8_t>(check >> 8);
    frame[8] = static_cast<uint8_t>(check);
    return frame;
}

constexpr auto kFirstTrack = makeFrame(kPlayByIndex, 1);
static_assert(kFirstTrack[7] == 0xFE && kFirstTrack[8] == 0xF7);
}

void DFPlayer::begin() {
    uart_init(uart0, kBaud);
    gpio_set_function(kTxPin, GPIO_FUNC_UART);
    gpio_set_function(kRxPin, GPIO_FUNC_UART);

    sleep_ms(1'800);
    send(kSelectSource, kMicroSd);
    sleep_ms(200);
    send(kSetVolume, volume_);
    volumePending_ = false;
    volumeBeforePlayback_ = false;
    // Si la Pico se reinició con VBUS conectado, el DFPlayer puede seguir sonando.
    stop();
}

void DFPlayer::play(uint8_t track, bool repeat) {
    requestedTrack_ = track;
    repeat_ = repeat;
    playbackPending_ = true;
}

void DFPlayer::stop() {
    play(0, false);
}

void DFPlayer::setVolume(int level, bool beforePlayback) {
    const int next = std::clamp(level, 0, kMaxVolume);
    volumePending_ |= next != volume_;
    volumeBeforePlayback_ |= beforePlayback && volumePending_;
    volume_ = static_cast<uint8_t>(next);
}

void DFPlayer::adjustVolume(int step) {
    setVolume(volume() + step);
    std::printf("Volumen solicitado: %d/%d.\n", volume(), kMaxVolume);
}

void DFPlayer::queryCard() {
    cardQueryPending_ = true;
}

bool DFPlayer::takeError() {
    const bool pending = errorPending_;
    errorPending_ = false;
    return pending;
}

void DFPlayer::update() {
    readUart();
    if (!time_reached(commandReadyAt_)) return;

    const bool volumeFirst = volumeBeforePlayback_ && requestedTrack_ != 0;
    if (volumePending_ && (!playbackPending_ || volumeFirst)) {
        send(kSetVolume, volume_);
        volumePending_ = false;
        volumeBeforePlayback_ = false;
        return;
    }

    if (playbackPending_) {
        playbackPending_ = false;
        if (requestedTrack_ != 0) {
            send(kPlayByIndex, requestedTrack_);
            finishAllowedAt_ = make_timeout_time_ms(kFinishGuardMs);
            playingTrack_ = requestedTrack_;
            return;
        }
        send(kStop);
        playingTrack_ = 0;
        return;
    }

    if (cardQueryPending_) {
        send(kSdFileCount);
        cardQueryPending_ = false;
    }
}

void DFPlayer::send(uint8_t command, uint16_t parameter) {
    const auto frame = makeFrame(command, parameter);
    uart_write_blocking(uart0, frame.data(), frame.size());
    commandReadyAt_ = make_timeout_time_ms(kCommandGapMs);
}

void DFPlayer::readUart() {
    while (uart_is_readable(uart0)) {
        const auto byte = static_cast<uint8_t>(uart_getc(uart0));
        if (responseLength_ == 0 && byte != 0x7E) continue;
        response_[responseLength_++] = byte;
        if (responseLength_ != response_.size()) continue;

        const uint16_t check = (uint16_t{response_[7]} << 8) | response_[8];
        if (response_[1] == 0xFF && response_[2] == 0x06 &&
            response_[9] == 0xEF && check == checksum(response_)) {
            const uint16_t parameter = (uint16_t{response_[5]} << 8) | response_[6];
            handleResponse(response_[3], parameter);
        }
        responseLength_ = 0;
    }
}

void DFPlayer::handleResponse(uint8_t command, uint16_t parameter) {
    switch (command) {
        case kTrackFinished:
            // Filtra avisos tardíos de la pista anterior o de un reinicio reciente.
            if (playingTrack_ == 0 || parameter != playingTrack_ ||
                !time_reached(finishAllowedAt_)) break;
            playingTrack_ = 0;
            if (!playbackPending_ && repeat_ && requestedTrack_ == parameter) {
                playbackPending_ = true;
            }
            break;
        case kSdFileCount:
            std::printf("microSD: %u archivos detectados.\n", static_cast<unsigned>(parameter));
            break;
        case kError:
            errorPending_ = true;
            std::printf("DFPlayer: error %u.\n", static_cast<unsigned>(parameter));
            break;
    }
}
