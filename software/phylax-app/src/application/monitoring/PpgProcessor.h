#pragma once

#include "application/monitoring/PlethysmographyDisplay.h"
#include "application/monitoring/RespirationDisplay.h"
#include "domain/ppg/BeatRegularity.h"
#include "domain/ppg/FingerContactDetector.h"
#include "domain/ppg/HeartRateEstimator.h"
#include "domain/ppg/OxygenSaturationEstimator.h"
#include "domain/ppg/PpgSample.h"
#include "domain/ppg/PulseWaveAnalyzer.h"
#include "domain/ppg/RespiratoryRateEstimator.h"

#include <optional>
#include <vector>

class PpgProcessor
{
public:
    static constexpr double SampleRateHz = Ppg::SampleRateHz;
    static constexpr double RespirationSampleRateHz = Ppg::RespirationSampleRateHz;

    struct Output
    {
        bool hasFingerContactChanged = false;
        std::optional<double> plethysmographyDisplay;
        std::vector<double> respirationDisplay;
    };

    Output addSample(const PpgSample& sample);

    bool hasFingerContact() const { return m_fingerContact.hasContact(); }
    std::optional<int> heartRate() const { return m_measurements.heartRate.heartRate(); }
    std::optional<int> oxygenSaturation() const;
    std::optional<double> oxygenSaturationRatio() const;
    std::optional<int> respiratoryRate() const;

private:
    struct Measurements
    {
        PulseWaveAnalyzer pulseWave;
        HeartRateEstimator heartRate;
        BeatRegularity beatRegularity;
        OxygenSaturationEstimator oxygenSaturation;
        RespiratoryRateEstimator respiratoryRate;
        PlethysmographyDisplay plethysmographyDisplay;
        RespirationDisplay respirationDisplay;
        double baselineSum = 0.0;
        int baselineCount = 0;
    };

    void onBeat(const PulseWaveAnalyzer::Beat& beat);
    void processBaseline(Output& output);

    FingerContactDetector m_fingerContact;
    Measurements m_measurements;
};
