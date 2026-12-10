#pragma once

#include "domain/ppg/PpgSample.h"

#include <PPGBuffer.hpp>
#include <PPGFilter.hpp>

#include <cstddef>
#include <optional>

class PipelineVitalsEstimator
{
public:
    enum class Outputs
    {
        All,
        HeartRateOnly
    };

    explicit PipelineVitalsEstimator(
        int sampleRateHz = int(Ppg::SampleRateHz),
        Outputs outputs = Outputs::All
    );

    void reset();
    void addSample(const PpgSample& sample);

    std::optional<int> heartRate() const;
    std::optional<double> preciseHeartRate() const { return m_heartRate; }
    std::optional<int> oxygenSaturation() const { return m_oxygenSaturation; }
    std::optional<int> respiratoryRate() const { return m_respiratoryRate; }

private:
    void evaluateWindow();
    void evaluateCardiacWindowWhileFilling();

    static constexpr bool IsRawIntensity = true;

    int m_sampleRateHz;
    Outputs m_outputs;
    std::optional<PPGBandpassFilter> m_redFilter;
    std::optional<PPGBandpassFilter> m_infraredFilter;
    PPGBuffer m_buffer;
    size_t m_heartRateWindowSamples = 0;
    std::optional<double> m_heartRate;
    std::optional<int> m_oxygenSaturation;
    std::optional<int> m_respiratoryRate;
};
