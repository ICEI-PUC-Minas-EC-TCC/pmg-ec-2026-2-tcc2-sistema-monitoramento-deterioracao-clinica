#pragma once

#include "domain/ppg/Biquad.h"
#include "domain/ppg/PpgSample.h"

#include <cstdint>
#include <deque>
#include <optional>

class PulseWaveAnalyzer
{
public:
    struct Beat
    {
        double peakPosition = 0.0;
        double intervalSeconds = 0.0;
        double infraredAmplitude = 0.0;
        double redAmplitude = 0.0;
        double infraredDc = 0.0;
        double redDc = 0.0;
    };

    struct Result
    {
        double filteredInfrared = 0.0;
        std::optional<Beat> beat;
    };

    PulseWaveAnalyzer();

    Result add(const PpgSample& sample);

    bool isWarmingUp() const;

private:
    struct FilteredSample
    {
        double infrared = 0.0;
        double red = 0.0;
    };

    std::optional<Beat> detectBeat();

    int64_t m_sampleIndex = 0;
    Biquad m_infraredHighPass;
    Biquad m_infraredLowPass;
    Biquad m_redHighPass;
    Biquad m_redLowPass;
    double m_infraredDc = 0.0;
    double m_redDc = 0.0;
    std::deque<FilteredSample> m_recentFiltered;
    double m_amplitude = 0.0;
    std::optional<double> m_lastPeakPosition;
};
