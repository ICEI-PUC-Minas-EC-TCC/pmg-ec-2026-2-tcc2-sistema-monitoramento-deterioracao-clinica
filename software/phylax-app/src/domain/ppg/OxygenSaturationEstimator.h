#pragma once

#include <deque>
#include <optional>

class OxygenSaturationEstimator
{
public:
    void addBeat(double infraredAmplitude, double redAmplitude, double infraredDc, double redDc);

    std::optional<int> oxygenSaturation() const;

    static constexpr double RatioGain = 1.74;

    std::optional<double> ratio() const;

private:
    std::deque<double> m_ratios;
};
