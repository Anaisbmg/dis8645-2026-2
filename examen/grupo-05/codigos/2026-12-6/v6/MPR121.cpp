#include "MPR121.h"

#include <array>

#include "pico/stdlib.h"

namespace {
constexpr uint8_t kTouchThreshold = 80;
constexpr uint8_t kReleaseThreshold = 30;
constexpr uint kBusFrequency = 400'000;
constexpr uint kIoTimeoutUs = 2'000;
constexpr uint kRetryMs = 1'000;
constexpr unsigned kReadErrorLimit = 3;

constexpr uint8_t kTouchStatus = 0x00;
constexpr uint8_t kBaselineStart = 0x2B;
constexpr uint8_t kThresholdStart = 0x41;
constexpr uint8_t kDebounce = 0x5B;
constexpr uint8_t kConfig1 = 0x5C;
constexpr uint8_t kConfig2 = 0x5D;
constexpr uint8_t kElectrodeConfig = 0x5E;
constexpr uint8_t kSoftReset = 0x80;
constexpr uint8_t kOverCurrentBit = 0x80;
constexpr uint8_t kLoadInitialBaseline = 0x80;
constexpr uint8_t kFilterConfig = 0x20;

// Filtros de línea base del main.cpp original, en orden de registro.
constexpr std::array<uint8_t, 11> kBaselineFilters{
    0x01, 0x01, 0x00, 0x00, // Ascendente
    0x01, 0x01, 0xFF, 0x02, // Descendente
    0x00, 0x00, 0x00,       // Durante el toque
};
}

MPR121::MPR121(Config config) : config_(config) {}

void MPR121::begin() {
    i2c_init(config_.bus, kBusFrequency);
    gpio_set_function(config_.sdaPin, GPIO_FUNC_I2C);
    gpio_set_function(config_.sclPin, GPIO_FUNC_I2C);
    gpio_pull_up(config_.sdaPin);
    gpio_pull_up(config_.sclPin);
}

bool MPR121::configure() const {
    if (!writeRegister(kSoftReset, 0x63)) return false;
    sleep_ms(5);
    if (!writeRegister(kElectrodeConfig, 0x00)) return false;

    for (std::size_t offset = 0; offset < kBaselineFilters.size(); ++offset) {
        if (!writeRegister(kBaselineStart + offset, kBaselineFilters[offset])) return false;
    }

    for (uint8_t electrode = 0; electrode < config_.electrodeCount; ++electrode) {
        const uint8_t reg = kThresholdStart + 2 * electrode;
        if (!writeRegister(reg, kTouchThreshold) ||
            !writeRegister(reg + 1, kReleaseThreshold)) return false;
    }

    const uint8_t runMode = kLoadInitialBaseline | config_.electrodeCount;
    if (!writeRegister(kDebounce, 0x00) ||
        !writeRegister(kConfig1, 0x10) ||
        !writeRegister(kConfig2, kFilterConfig) ||
        !writeRegister(kElectrodeConfig, runMode)) return false;

    uint8_t filter = 0;
    return readRegisters(kConfig2, &filter, 1) && filter == kFilterConfig;
}

uint16_t MPR121::update() {
    if (!ready_) {
        if (!time_reached(retryAt_)) return 0;
        retryAt_ = make_timeout_time_ms(kRetryMs);

        // Reinicia solo el controlador local. Conserva OVCF para el diagnóstico.
        i2c_init(config_.bus, kBusFrequency);
        const Status before = readStatus();
        if (!before.responding || before.overCurrent || !configure()) {
            error_ = true;
            return 0;
        }
        ready_ = true;
        error_ = false;
    }

    const Status status = readStatus();
    if (!status.responding) {
        if (++consecutiveErrors_ < kReadErrorLimit) return touches_;
    } else if (!status.overCurrent && status.activeChannels == config_.electrodeCount) {
        consecutiveErrors_ = 0;
        touches_ = status.touches;
        return touches_;
    }

    ready_ = false;
    consecutiveErrors_ = 0;
    touches_ = 0;
    error_ = true;
    retryAt_ = make_timeout_time_ms(kRetryMs);
    return 0;
}

MPR121::Status MPR121::readStatus() const {
    uint8_t touch[2]{};
    uint8_t ecr = 0;
    if (!readRegisters(kTouchStatus, touch, sizeof(touch)) ||
        !readRegisters(kElectrodeConfig, &ecr, 1)) return {};

    const uint8_t count = ecr & 0x0F;
    const uint16_t mask = (1u << config_.electrodeCount) - 1u;
    return {
        true,
        (touch[1] & kOverCurrentBit) != 0,
        static_cast<uint8_t>(count > 12 ? 12 : count),
        static_cast<uint16_t>(((uint16_t{touch[1]} << 8) | touch[0]) & mask),
    };
}

bool MPR121::writeRegister(uint8_t reg, uint8_t value) const {
    const uint8_t data[] = {reg, value};
    return i2c_write_timeout_us(config_.bus, config_.address, data, sizeof(data),
                                false, kIoTimeoutUs) == static_cast<int>(sizeof(data));
}

bool MPR121::readRegisters(uint8_t reg, uint8_t* data, std::size_t length) const {
    if (i2c_write_timeout_us(config_.bus, config_.address, &reg, 1, true, kIoTimeoutUs) != 1) {
        return false;
    }
    return i2c_read_timeout_us(config_.bus, config_.address, data, length,
                               false, kIoTimeoutUs) == static_cast<int>(length);
}
