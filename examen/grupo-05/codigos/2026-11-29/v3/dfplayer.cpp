#include "dfplayer.h"

#include <algorithm>
#include <cstdio>

#include "hardware/uart.h"
#include "pico/stdlib.h"

namespace {
constexpr uint TX_PIN = 0;
constexpr uint RX_PIN = 1;
constexpr uint8_t MAX_VOLUME = 14;
constexpr uint8_t PLAY_BY_INDEX = 0x03;
constexpr uint8_t SET_VOLUME = 0x06;
constexpr uint8_t SELECT_SOURCE = 0x09;
constexpr uint8_t STOP = 0x16;
constexpr uint8_t TRACK_FINISHED = 0x3D;
constexpr uint8_t ERROR = 0x40;
constexpr uint8_t PLAYBACK_STATE = 0x42;
constexpr uint8_t SD_FILE_COUNT = 0x48;
constexpr uint16_t MICRO_SD = 2;
constexpr uint COMMAND_GAP_MS = 100;

using Frame = std::array<uint8_t, 10>;

// Mismo formato UART y suma de verificación de la prueba del DFPlayer.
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

constexpr auto FIRST_TRACK = makeFrame(PLAY_BY_INDEX, 1);
static_assert(FIRST_TRACK[7] == 0xFE && FIRST_TRACK[8] == 0xF7);

void send(uint8_t command, uint16_t parameter = 0) {
    const Frame frame = makeFrame(command, parameter);
    uart_write_blocking(uart0, frame.data(), frame.size());
}
} // namespace

void DFPlayer::begin() {
    uart_init(uart0, 9600);
    gpio_set_function(TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(RX_PIN, GPIO_FUNC_UART);

    sleep_ms(1800);
    send(SELECT_SOURCE, MICRO_SD);
    sleep_ms(200);
    send(SET_VOLUME, volume_);
    commandReadyAt_ = make_timeout_time_ms(COMMAND_GAP_MS);
}

void DFPlayer::play(uint8_t track, bool repeat) {
    restartPending_ = track == playingTrack_;
    requestedTrack_ = track;
    repeat_ = repeat;
}

void DFPlayer::stop() {
    requestedTrack_ = 0;
    repeat_ = false;
}

void DFPlayer::adjustVolume(int step) {
    const auto volume = static_cast<uint8_t>(
        std::clamp(static_cast<int>(volume_) + step, 0, static_cast<int>(MAX_VOLUME)));
    volumePending_ |= volume != volume_;
    volume_ = volume;
    std::printf("Volumen DFPlayer: %u de 30 (tope de prueba: %u).\n",
                volume_, MAX_VOLUME);
}

void DFPlayer::queryCard() {
    cardQueryPending_ = true;
}

void DFPlayer::update() {
    readUart();
    if (!time_reached(commandReadyAt_)) return;

    if (requestedTrack_ != playingTrack_ || restartPending_) {
        if (requestedTrack_ == 0) {
            send(STOP);
            statusAt_ = nil_time;
            std::puts("DFPlayer: orden de detener.");
        } else {
            send(PLAY_BY_INDEX, requestedTrack_);
            std::printf("DFPlayer: orden para pista %02u.\n", requestedTrack_);
            statusAt_ = make_timeout_time_ms(300);
            finishAllowedAt_ = make_timeout_time_ms(150);
        }
        playingTrack_ = requestedTrack_;
        restartPending_ = false;
    } else if (volumePending_) {
        send(SET_VOLUME, volume_);
        volumePending_ = false;
    } else if (cardQueryPending_) {
        send(SD_FILE_COUNT);
        cardQueryPending_ = false;
    } else if (!is_nil_time(statusAt_) && time_reached(statusAt_)) {
        send(PLAYBACK_STATE);
        statusAt_ = nil_time;
    } else {
        return;
    }

    commandReadyAt_ = make_timeout_time_ms(COMMAND_GAP_MS);
}

void DFPlayer::readUart() {
    while (uart_is_readable(uart0)) {
        const auto byte = static_cast<uint8_t>(uart_getc(uart0));
        if (receivedLength_ == 0 && byte != 0x7E) continue;
        received_[receivedLength_++] = byte;
        if (receivedLength_ != received_.size()) continue;

        const uint16_t check = (static_cast<uint16_t>(received_[7]) << 8) | received_[8];
        if (received_[1] == 0xFF && received_[2] == 6 &&
            received_[9] == 0xEF && check == checksum(received_)) {
            const uint16_t parameter = (static_cast<uint16_t>(received_[5]) << 8) |
                                       received_[6];
            report(received_[3], parameter);
        }
        receivedLength_ = 0;
    }
}

void DFPlayer::report(uint8_t command, uint16_t parameter) {
    switch (command) {
        case SD_FILE_COUNT:
            std::printf("microSD: %u archivos detectados.\n", parameter);
            break;
        case PLAYBACK_STATE:
            if ((parameter & 0xFF) == 1) {
                std::puts("DFPlayer confirma que esta reproduciendo.");
            }
            break;
        case TRACK_FINISHED:
            std::printf("DFPlayer termino la pista %02u.\n", parameter);
            if (playingTrack_ != 0 && parameter == playingTrack_ &&
                time_reached(finishAllowedAt_)) {
                restartPending_ = true;
                if (!repeat_ && requestedTrack_ == playingTrack_) requestedTrack_ = 0;
            }
            break;
        case ERROR:
            std::printf("DFPlayer devolvio el error %u.\n", parameter);
            break;
    }
}
