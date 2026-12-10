#pragma once

#include <QtGlobal>

#include <array>
#include <optional>

enum class ModelVital
{
    RespiratoryRate,
    OxygenSaturation,
    SystolicPressure,
    HeartRate,
    Temperature,
    InspiredOxygenFraction
};

constexpr int ModelVitalCount = 6;

constexpr std::array<ModelVital, ModelVitalCount> AllModelVitals = {
    ModelVital::RespiratoryRate,
    ModelVital::OxygenSaturation,
    ModelVital::SystolicPressure,
    ModelVital::HeartRate,
    ModelVital::Temperature,
    ModelVital::InspiredOxygenFraction
};

struct VitalsMedians
{
    std::array<std::optional<double>, ModelVitalCount> values{};

    std::optional<double>& operator[](ModelVital vital) { return values[size_t(vital)]; }
    const std::optional<double>& operator[](ModelVital vital) const
    {
        return values[size_t(vital)];
    }
};

struct VitalsBlock : VitalsMedians
{
    qint64 start = 0;
};

struct HourlyVitals : VitalsMedians
{
    qint64 hourStart = 0;
};
