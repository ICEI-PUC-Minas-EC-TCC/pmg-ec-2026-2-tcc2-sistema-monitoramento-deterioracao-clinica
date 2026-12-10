#ifndef PPG_RESPIRATORY_SIGNAL_HPP
#define PPG_RESPIRATORY_SIGNAL_HPP

#include <optional>
#include <vector>

struct PPGRespiratorySignal {
    std::vector<double> values;
    double sampling_period_s;
};

constexpr double PPG_RR_MIN_RPM = 6.0;
constexpr double PPG_RR_MAX_RPM = 30.0;
constexpr double PPG_RR_MIN_FREQUENCY_HZ = PPG_RR_MIN_RPM / 60.0;
constexpr double PPG_RR_MAX_FREQUENCY_HZ = PPG_RR_MAX_RPM / 60.0;

std::optional<double> measure_respiratory_frequency_rpm(const PPGRespiratorySignal& signal);

#endif
