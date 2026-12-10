#ifndef PPG_RESPIRATORY_RATE_HPP
#define PPG_RESPIRATORY_RATE_HPP

#include <cstddef>
#include <optional>
#include <vector>
#include "PPGBuffer.hpp"
#include "PPGPeaks.hpp"
#include "PPGRespiratorySignal.hpp"

constexpr size_t PPG_RR_MIN_PEAKS = 20;

constexpr double PPG_RESPIRATORY_RESAMPLE_RATE_HZ = 4.0;
constexpr double PPG_RESPIRATORY_RESAMPLE_PERIOD_S = 1.0 / PPG_RESPIRATORY_RESAMPLE_RATE_HZ;

PPGRespiratorySignal extract_amplitude_modulation(const std::vector<PPGPeak>& peaks, PPGWindowView window,
                                                    int sample_rate_hz);

PPGRespiratorySignal extract_frequency_modulation(const std::vector<PPGPeak>& peaks, int sample_rate_hz);

PPGRespiratorySignal extract_baseline_modulation(const std::vector<PPGPeak>& peaks, PPGWindowView window,
                                                   int sample_rate_hz);

constexpr double PPG_RR_FUSION_MAX_DISAGREEMENT_RPM = 4.0;

struct PPGRespiratoryRateEstimates {
    std::optional<double> amplitude_rpm;
    std::optional<double> frequency_rpm;
    std::optional<double> baseline_rpm;
    bool pulse_period_artifact = false;
    std::optional<double> fused_rpm;
};

PPGRespiratoryRateEstimates calculate_respiratory_rate(PPGWindowView window, int sample_rate_hz);

#endif
