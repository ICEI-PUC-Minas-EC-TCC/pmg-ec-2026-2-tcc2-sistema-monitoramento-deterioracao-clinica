#pragma once

#include "domain/prediction/HourlyVitals.h"

#include <array>
#include <vector>

class VitalsBlockAggregator
{
public:
    void add(ModelVital vital, double value);

    VitalsBlock close(qint64 blockStart);

private:
    std::array<std::vector<double>, ModelVitalCount> m_readings;
};
