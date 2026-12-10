#include "application/monitoring/PpgProcessor.h"

namespace
{

constexpr int BaselineDecimationFactor = 5;
}

PpgProcessor::Output PpgProcessor::addSample(const PpgSample& sample)
{
    Output output;
    if(m_fingerContact.update(sample.infrared))
    {
        output.hasFingerContactChanged = true;
        m_measurements = Measurements{};
    }
    if(!m_fingerContact.hasContact())
    {
        return output;
    }

    const PulseWaveAnalyzer::Result pulse = m_measurements.pulseWave.add(sample);
    output.plethysmographyDisplay =
        m_measurements.plethysmographyDisplay.value(pulse.filteredInfrared);
    if(pulse.beat)
    {
        onBeat(*pulse.beat);
    }

    m_measurements.baselineSum += sample.infrared;
    ++m_measurements.baselineCount;
    if(m_measurements.baselineCount == BaselineDecimationFactor)
    {
        processBaseline(output);
    }
    return output;
}

std::optional<int> PpgProcessor::oxygenSaturation() const
{
    return m_measurements.oxygenSaturation.oxygenSaturation();
}

std::optional<double> PpgProcessor::oxygenSaturationRatio() const
{
    return m_measurements.oxygenSaturation.ratio();
}

std::optional<int> PpgProcessor::respiratoryRate() const
{
    return m_measurements.respiratoryRate.respiratoryRate();
}

void PpgProcessor::onBeat(const PulseWaveAnalyzer::Beat& beat)
{
    const std::optional<double> typicalInterval =
        m_measurements.heartRate.typicalIntervalSeconds();
    m_measurements.heartRate.addInterval(beat.intervalSeconds);

    const double relativeAmplitude = beat.infraredAmplitude / beat.infraredDc;
    if(!m_measurements.beatRegularity.isRegular(
           beat.intervalSeconds, typicalInterval, relativeAmplitude
       ))
    {
        return;
    }
    m_measurements.oxygenSaturation.addBeat(
        beat.infraredAmplitude, beat.redAmplitude, beat.infraredDc, beat.redDc
    );
    m_measurements.respiratoryRate.addRegularBeat(
        beat.peakPosition / Ppg::SampleRateHz, relativeAmplitude, beat.intervalSeconds
    );
}

void PpgProcessor::processBaseline(Output& output)
{
    const double baseline = m_measurements.baselineSum / m_measurements.baselineCount;
    m_measurements.baselineSum = 0.0;
    m_measurements.baselineCount = 0;

    if(m_measurements.pulseWave.isWarmingUp())
    {
        m_measurements.respiratoryRate.skipBaselineSample();
        return;
    }
    output.respirationDisplay.push_back(m_measurements.respirationDisplay.value(-baseline));
    m_measurements.respiratoryRate.addBaselineSample(-baseline, heartRate());
}
