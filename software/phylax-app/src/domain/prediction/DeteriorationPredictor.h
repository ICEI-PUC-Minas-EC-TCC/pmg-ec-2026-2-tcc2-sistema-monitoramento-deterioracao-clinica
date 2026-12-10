#pragma once

#include "domain/prediction/HourlyVitals.h"

#include <QString>

#include <functional>
#include <optional>
#include <vector>

struct DeteriorationPrediction
{
    std::optional<double> probability;
    bool isAlert = false;
    double alertThreshold = 0.0;
    std::vector<ModelVital> missing;
    QString error;
};

class DeteriorationPredictor
{
public:
    using Completion = std::function<void(const DeteriorationPrediction&)>;

    virtual ~DeteriorationPredictor() = default;

    virtual void predict(const std::vector<HourlyVitals>& hours, Completion completion) = 0;
};
