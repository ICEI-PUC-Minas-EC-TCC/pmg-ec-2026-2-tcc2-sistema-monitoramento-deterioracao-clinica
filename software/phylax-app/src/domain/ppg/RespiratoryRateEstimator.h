#pragma once

#include "domain/ppg/Biquad.h"
#include "domain/ppg/PpgSample.h"

#include <cstdint>
#include <deque>
#include <optional>
#include <vector>

class RespiratoryRateEstimator
{
public:
    void skipBaselineSample();
    void addBaselineSample(double invertedBaseline, std::optional<int> heartRate);
    void addRegularBeat(double beatSeconds, double relativeAmplitude, double intervalSeconds);

    std::optional<int> respiratoryRate() const;

private:
    struct Modulation
    {
        Biquad highPass = Biquad::highPass(0.13, Ppg::RespirationSampleRateHz);
        Biquad lowPass = Biquad::lowPass(0.6, Ppg::RespirationSampleRateHz);
        bool isPrimed = false;
        int sampleCount = 0;
        std::deque<double> window;

        void add(double value);
    };

    struct RegularBeat
    {
        double seconds = 0.0;
        double amplitude = 0.0;
        double interval = 0.0;
    };

    void estimate(std::optional<int> heartRate);
    bool publish(const std::vector<double>& spectrum);
    void expireHeldRate();

    static std::vector<double> normalizedSpectrum(const std::deque<double>& window);
    static std::optional<double> breathRateFromSpectrum(const std::vector<double>& spectrum);

    Modulation m_baseline;
    Modulation m_amplitude;
    Modulation m_interval;
    std::optional<RegularBeat> m_lastRegularBeat;
    double m_beatGridSeconds = 0.0;
    int64_t m_sampleIndex = 0;
    std::vector<double> m_averagedSpectrum;
    std::deque<double> m_recentRates;
    std::optional<double> m_rate;
    int64_t m_rateAt = 0;
};
