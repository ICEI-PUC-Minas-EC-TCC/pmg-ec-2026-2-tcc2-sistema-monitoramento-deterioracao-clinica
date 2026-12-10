#ifndef PPG_PEAKS_HPP
#define PPG_PEAKS_HPP

#include <cstddef>
#include <vector>
#include "PPGBuffer.hpp"

struct PPGPeak {
    size_t position;
    double amplitude;
};

struct PPGPeakDetectionResult {
    std::vector<PPGPeak> peaks;
    std::vector<size_t> onsets;
};

PPGPeakDetectionResult detect_peaks(PPGWindowView window, PPGChannel channel, int sample_rate_hz);

#endif
