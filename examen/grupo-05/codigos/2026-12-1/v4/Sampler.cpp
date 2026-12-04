#include "Sampler.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "hardware/adc.h"
#include "pico/stdlib.h"

namespace {
constexpr uint kVolumeSampleMs = 10;
constexpr int kAdcLow = 32;
constexpr int kAdcHigh = 4063;
constexpr int kAdcSpan = kAdcHigh - kAdcLow;
constexpr int kAdcHysteresis = 20;

constexpr unsigned kPointsPerRoute = 5;
constexpr std::array<const char*, 4> kRouteLabels{
    "Nicolas :) / Micro",              // Puntos 01–05
    "Santiago Cifuentes Vélez / Bici", // Puntos 06–10
    "Francisca Palma / Metro",         // Puntos 11–15
    "Tomaz / Colectivo",               // Puntos 16–20
};
constexpr uint8_t kSharedPoint = 21;
constexpr char kSharedPointLabel[] = "República";
static_assert(kSharedPoint == 1 + kRouteLabels.size() * kPointsPerRoute);

constexpr std::array<uint8_t, 8> kFixedVolumeTracks{4, 5, 10, 11, 14, 15, 19, kSharedPoint};
constexpr int kFixedTrackVolume = 17;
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
                 std::array<uint, 4> routeLedPins)
    : modules_{first, second}, audio_(audio), volumePin_(volumePin), routeLedPins_(routeLedPins) {}

void Sampler::begin() {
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
    updateTouches();
    updateVolume();
    handleConsole();
    audio_.update();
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
    for (const auto& module : modules_) {
        const uint16_t localTouches = module.sensor.update();
        gpio_put(module.ledPin, localTouches != 0);
        touches |= uint32_t{localTouches} << offset;
        offset += module.sensor.electrodeCount();
    }
    if (touches == previousTouches_) return;

    for (std::size_t route = 0; route < routeLedPins_.size(); ++route) {
        gpio_put(routeLedPins_[route], routeTouched(touches, route));
    }

    const uint32_t newTouches = touches & ~previousTouches_;
    previousTouches_ = touches;

    uint8_t nextTrack = 0;
    uint64_t latestPress = 0;
    unsigned index = 0;
    for (std::size_t module = 0; module < modules_.size(); ++module) {
        const unsigned count = modules_[module].sensor.electrodeCount();
        for (unsigned electrode = 0; electrode < count; ++electrode, ++index) {
            const uint32_t bit = 1u << index;
            if ((touches & bit) == 0) continue;

            // En el mismo barrido, gana el último contacto según el orden de lectura.
            if (newTouches & bit) {
                pressOrder_[index] = ++pressNumber_;
                std::printf("MPR121 %u / I2C%u / ELE%u -> pista %02u. %s\n",
                            static_cast<unsigned>(module + 1), static_cast<unsigned>(module),
                            electrode, index + 1, pointLabel(index + 1));
            }

            if (pressOrder_[index] > latestPress) {
                latestPress = pressOrder_[index];
                nextTrack = static_cast<uint8_t>(index + 1);
            }
        }
    }

    if (nextTrack == activeTrack_) return;
    const bool fixedVolume = hasFixedVolume(nextTrack);
    const bool volumeTransition = fixedVolume != hasFixedVolume(activeTrack_);
    activeTrack_ = nextTrack;
    if (volumeTransition) audio_.setVolume(fixedVolume ? kFixedTrackVolume : knobVolume_, true);
    if (activeTrack_ == 0) {
        audio_.stop();
        pressNumber_ = 0;
    } else {
        audio_.play(activeTrack_, true);
    }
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
