#ifndef PPG_QUALITY_HPP
#define PPG_QUALITY_HPP

#include <vector>
#include "PPGBuffer.hpp"
#include "PPGPeaks.hpp"

constexpr double PPG_QUALITY_MIN_PERFUSION_INDEX = 0.004;
constexpr double PPG_QUALITY_MAX_PERFUSION_INDEX = 0.15;

struct PPGPerfusionIndex {
    double red;
    double ir;
};

PPGPerfusionIndex calculate_perfusion_index(PPGWindowView window);

struct PPGQualityResult {
    bool usable_for_hr;
    bool usable_for_spo2;
    bool usable_for_rr;
};

PPGQualityResult assess_window_quality(PPGWindowView window_30s, PPGWindowView window_60s, bool raw_intensity);

constexpr double PPG_PULSE_PERIOD_MIN_MS = 230.0;
constexpr double PPG_PULSE_PERIOD_MAX_MS = 2400.0;

bool has_pulse_period_artifact(const std::vector<PPGPeak>& peaks, int sample_rate_hz);

#endif
