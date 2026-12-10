#pragma once

#include <deque>
#include <optional>

class HeartRateEstimator
{
public:
    void addInterval(double intervalSeconds);

    std::optional<double> typicalIntervalSeconds() const;
    std::optional<int> heartRate() const;

private:
    std::deque<double> m_intervals;
};
