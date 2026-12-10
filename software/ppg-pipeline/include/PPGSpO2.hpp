#ifndef PPG_SPO2_HPP
#define PPG_SPO2_HPP

#include <optional>
#include "PPGBuffer.hpp"

constexpr double PPG_SPO2_CALIBRATION_A = 110.0;
constexpr double PPG_SPO2_CALIBRATION_B = 25.0;

constexpr double PPG_SPO2_MIN_PLAUSIBLE = 50.0;
constexpr double PPG_SPO2_MAX_PLAUSIBLE = 100.0;

std::optional<double> calculate_spo2(PPGWindowView window);

#endif
