#include "Sampler.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "hardware/adc.h"
#include "pico/stdlib.h"

namespace {
constexpr uint kSwitchDebounceMs = 30;
constexpr uint kVolumeSampleMs = 10;
constexpr int kAdcLow = 32;
constexpr int kAdcHigh = 4063;
constexpr int kAdcSpan = kAdcHigh - kAdcLow;
constexpr int kAdcHysteresis = 20;
constexpr uint kRapidBlinkMs = 100;
constexpr uint kStartupSweepMs = 100;
constexpr uint kAudioErrorBlinkMs = 1'000;

constexpr unsigned kPointsPerRoute = 5;
constexpr std::array<const char*, 4> kRouteLabels{
    "Nicolás :) / Micro",              // Puntos 01–05
    "Santiago Cifuentes Vélez / Bici", // Puntos 06–10
    "Francisca Palma / Metro",         // Puntos 11–15
    "Tomás / Colectivo",               // Puntos 16–20
};
constexpr std::array<std::size_t, 4> kStartupSweepOrder{1, 3, 0, 2};
constexpr uint8_t kSharedPoint = 21;
constexpr char kSharedPointLabel[] = "República";
static_assert(kSharedPoint == 1 + kRouteLabels.size() * kPointsPerRoute);

constexpr std::array<uint8_t, 8> kFixedVolumeTracks{4, 5, 10, 11, 14, 15, 19, kSharedPoint};
constexpr uint32_t kRoutePointMask = (1u << kPointsPerRoute) - 1;
constexpr uint32_t kSharedPointMask = 1u << (kSharedPoint - 1);

constexpr bool hasFixedVolume(uint8_t track) {
    for (const auto fixedTrack : kFixedVolumeTracks) {
        if (track == fixedTrack) return true;
    }
    return false;
}

constexpr const char* pointLabel(unsigned point) {
    if (point == kSharedPoint) return kSharedPointLabel;
    const auto route = (point - 1) / kPointsPerRoute;
    return route < kRouteLabels.size() ? kRouteLabels[route] : "Sin recorrido asignado";
}

constexpr bool routeTouched(uint32_t touches, std::size_t route) {
    const uint32_t points = kRoutePointMask << (route * kPointsPerRoute);
    return (touches & (points | kSharedPointMask)) != 0;
}

void initLed(uint pin) {
    gpio_init(pin);
    gpio_put(pin, false);
    gpio_set_dir(pin, GPIO_OUT);
}
}

Sampler::Sampler(Module first, Module second, DFPlayer& audio, uint volumePin,
                 std::array<uint, 4> routeLedPins, uint switchPin)
    : modules_{first, second}, audio_(audio), volumePin_(volumePin),
      routeLedPins_(routeLedPins), switchPin_(switchPin) {}

void Sampler::begin() {
    gpio_init(switchPin_);
    gpio_set_dir(switchPin_, GPIO_IN);
    gpio_pull_up(switchPin_);

    for (const auto& module : modules_) {
        initLed(module.ledPin);
        module.sensor.begin();
    }
    for (const uint pin : routeLedPins_) {
        initLed(pin);
    }

    adc_init();
    adc_gpio_init(volumePin_);
    adc_select_input(volumePin_ - ADC_BASE_PIN);
    sleep_ms(75); // Deja estabilizar el capacitor del cursor antes de leer.
    filteredAdc_ = adc_read();
    updateVolume();

    audio_.begin();
    std::puts("Te escucho sonar, Santiago. Envia 'e' para diagnosticar los sensores.");
}

void Sampler::update() {
    updatePowerSwitch();
    updateRouteLedSweep();
    if (enabled_) updateTouches();
    updateVolume();
    handleConsole();
    audio_.update();
    if (audio_.takeError()) {
        audioErrorUntil_ = make_timeout_time_ms(kAudioErrorBlinkMs);
    }
}

void Sampler::updatePowerSwitch() {
    const bool closed = !gpio_get(switchPin_);
    if (closed != switchClosed_) {
        switchClosed_ = closed;
        switchStableAt_ = make_timeout_time_ms(kSwitchDebounceMs);
    }
    if (switchClosed_ == enabled_ || !time_reached(switchStableAt_)) return;

    // Al volver a ON, el DFPlayer debe enviar primero la detención pendiente.
    if (switchClosed_ && audio_.stopPending()) return;

    enabled_ = switchClosed_;
    if (enabled_) {
        audio_.setVolume(knobVolume_, true);
        startRouteLedSweep();
        std::puts("Sampler encendido.");
        return;
    }

    audio_.stop();
    activeTrack_ = 0;
    routeLedSweepActive_ = false;
    routeLedBlinking_ = false;
    routeLedBlinkOn_ = false;
    for (const auto& module : modules_) {
        gpio_put(module.ledPin, false);
    }
    for (const uint pin : routeLedPins_) {
        gpio_put(pin, false);
    }
    std::puts("Sampler apagado.");
}

void Sampler::startRouteLedSweep() {
    for (const uint pin : routeLedPins_) {
        gpio_put(pin, false);
    }
    routeLedSweepIndex_ = 0;
    routeLedSweepActive_ = true;
    gpio_put(routeLedPins_[kStartupSweepOrder[routeLedSweepIndex_]], true);
    routeLedSweepAt_ = make_timeout_time_ms(kStartupSweepMs);
}

void Sampler::updateRouteLedSweep() {
    if (!routeLedSweepActive_ || !time_reached(routeLedSweepAt_)) return;

    gpio_put(routeLedPins_[kStartupSweepOrder[routeLedSweepIndex_]], false);
    ++routeLedSweepIndex_;
    if (routeLedSweepIndex_ == kStartupSweepOrder.size()) {
        routeLedSweepActive_ = false;
        return;
    }

    gpio_put(routeLedPins_[kStartupSweepOrder[routeLedSweepIndex_]], true);
    routeLedSweepAt_ = make_timeout_time_ms(kStartupSweepMs);
}

void Sampler::updateVolume() {
    if (!time_reached(volumeSampleAt_)) return;
    volumeSampleAt_ = make_timeout_time_ms(kVolumeSampleMs);

    filteredAdc_ += (static_cast<int>(adc_read()) - filteredAdc_) / 4;

    // Recorta los extremos para alcanzar 0 y 30 con el recorrido real de la perilla.
    const int position = std::clamp(filteredAdc_, kAdcLow, kAdcHigh) - kAdcLow;
    const int scaled = position * DFPlayer::kMaxVolume;
    const int nextVolume = (scaled + kAdcSpan / 2) / kAdcSpan;
    const int distance = std::abs(scaled - knobVolume_ * kAdcSpan);
    // Exige pasar el límite del nivel por un margen para evitar saltos cerca del borde.
    if (knobVolume_ < 0 || distance > kAdcSpan / 2 + kAdcHysteresis * DFPlayer::kMaxVolume) {
        knobVolume_ = nextVolume;
        if (!hasFixedVolume(activeTrack_)) audio_.setVolume(knobVolume_);
    }
}

void Sampler::updateTouches() {
    uint32_t touches = 0;
    unsigned offset = 0;
    bool sensorError = false;
    for (const auto& module : modules_) {
        const uint16_t localTouches = module.sensor.update();
        gpio_put(module.ledPin, localTouches != 0);
        sensorError |= module.sensor.hasError();
        touches |= uint32_t{localTouches} << offset;
        offset += module.sensor.electrodeCount();
    }
    const bool multipleTouches = (touches & (touches - 1u)) != 0;
    if (multipleTouches || sensorError || !time_reached(audioErrorUntil_)) {
        routeLedSweepActive_ = false;
        if (!routeLedBlinking_ || time_reached(routeLedBlinkAt_)) {
            routeLedBlinkOn_ = !routeLedBlinkOn_;
            routeLedBlinkAt_ = make_timeout_time_ms(kRapidBlinkMs);
        }
        routeLedBlinking_ = true;
        for (const uint pin : routeLedPins_) {
            gpio_put(pin, routeLedBlinkOn_);
        }
    } else {
        routeLedBlinking_ = false;
        routeLedBlinkOn_ = false;
        if (!routeLedSweepActive_) {
            for (std::size_t route = 0; route < routeLedPins_.size(); ++route) {
                gpio_put(routeLedPins_[route], routeTouched(touches, route));
            }
        }
    }
    uint8_t nextTrack = 0;
    if (touches != 0 && !multipleTouches) {
        nextTrack = 1;
        for (uint32_t mask = touches; (mask & 1u) == 0; mask >>= 1) {
            ++nextTrack;
        }
    }

    if (nextTrack == activeTrack_) return;
    // Mantiene el STOP en la cola aunque se suelte un punto antes de enviarlo.
    if (nextTrack != 0 && audio_.stopPending()) return;
    const bool fixedVolume = hasFixedVolume(nextTrack);
    const bool volumeTransition = fixedVolume != hasFixedVolume(activeTrack_);
    activeTrack_ = nextTrack;
    if (volumeTransition) audio_.setVolume(fixedVolume ? DFPlayer::kMaxVolume : knobVolume_, true);
    if (activeTrack_ == 0) {
        audio_.stop();
        return;
    }

    const unsigned index = activeTrack_ - 1;
    const unsigned firstCount = modules_[0].sensor.electrodeCount();
    const unsigned module = index < firstCount ? 0u : 1u;
    const unsigned electrode = module == 0 ? index : index - firstCount;
    std::printf("MPR121 %u / I2C%u / ELE%u -> pista %02u. %s\n",
                module + 1, module, electrode, index + 1, pointLabel(index + 1));
    audio_.play(activeTrack_, true);
}

void Sampler::handleConsole() {
    const int command = getchar_timeout_us(0);
    switch (command) {
        case 'e':
        case 'E':
            printDiagnostics();
            break;
        case '?':
            std::puts("e: diagnostico MPR121 | ?: microSD | v: perilla | +/-: ajuste temporal");
            audio_.queryCard();
            break;
        case 'v':
        case 'V':
            std::printf("Perilla GP%u: ADC=%d/4095 | nivel=%d/%d | volumen solicitado=%d/%d\n",
                        volumePin_, filteredAdc_, knobVolume_, DFPlayer::kMaxVolume,
                        audio_.volume(), DFPlayer::kMaxVolume);
            break;
        case '+':
        case '-':
            if (!hasFixedVolume(activeTrack_)) audio_.adjustVolume(command == '+' ? 1 : -1);
            break;
    }
}

void Sampler::printDiagnostics() const {
    for (std::size_t module = 0; module < modules_.size(); ++module) {
        const auto& sensor = modules_[module].sensor;
        const auto status = sensor.readStatus();
        const unsigned number = static_cast<unsigned>(module);
        if (!status.responding) {
            std::printf("MPR121 %u / I2C%u | responde=no | canales activos=? | OVCF=?\n",
                        number + 1, number);
            continue;
        }

        std::printf("MPR121 %u / I2C%u | responde=si | canales activos=%u/%u | OVCF=%u\n",
                    number + 1, number, static_cast<unsigned>(status.activeChannels),
                    static_cast<unsigned>(sensor.electrodeCount()),
                    static_cast<unsigned>(status.overCurrent));
    }
}
