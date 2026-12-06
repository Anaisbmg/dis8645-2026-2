#pragma once

#include <cstddef>
#include <cstdint>

#include "hardware/i2c.h"
#include "pico/time.h"

class MPR121 {
public:
    struct Config {
        i2c_inst_t* bus;
        uint8_t address;
        uint sdaPin;
        uint sclPin;
        uint8_t electrodeCount;
    };

    struct Status {
        bool responding = false;
        bool overCurrent = false;
        uint8_t activeChannels = 0;
        uint16_t touches = 0;
    };

    explicit MPR121(Config config);
    void begin();
    uint16_t update();
    Status readStatus() const;
    bool hasError() const { return error_; }
    uint8_t electrodeCount() const { return config_.electrodeCount; }

private:
    bool configure() const;
    bool writeRegister(uint8_t reg, uint8_t value) const;
    bool readRegisters(uint8_t reg, uint8_t* data, std::size_t length) const;

    Config config_;
    absolute_time_t retryAt_ = nil_time;
    uint16_t touches_ = 0;
    unsigned consecutiveErrors_ = 0;
    bool ready_ = false;
    bool error_ = false;
};
