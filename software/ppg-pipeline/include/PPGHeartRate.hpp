#ifndef PPG_HEART_RATE_HPP
#define PPG_HEART_RATE_HPP

#include <cstddef>
#include <optional>
#include "PPGBuffer.hpp"

constexpr double PPG_HEART_RATE_MIN_BPM = 30.0;
constexpr double PPG_HEART_RATE_MAX_BPM = 240.0;
constexpr size_t PPG_HEART_RATE_MIN_PEAKS = 3;

struct PPGHeartRateResult {
    std::optional<double> bpm;
    size_t peak_count = 0;
};

PPGHeartRateResult calculate_heart_rate(PPGWindowView window, int sample_rate_hz);

#endif
