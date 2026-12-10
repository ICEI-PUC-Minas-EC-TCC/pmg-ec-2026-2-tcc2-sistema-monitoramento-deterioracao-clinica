#pragma once

#include <deque>
#include <optional>

class BeatRegularity
{
public:
    bool isRegular(
        double intervalSeconds,
        std::optional<double> typicalIntervalSeconds,
        double relativeAmplitude
    );

private:
    std::deque<double> m_amplitudes;
};
