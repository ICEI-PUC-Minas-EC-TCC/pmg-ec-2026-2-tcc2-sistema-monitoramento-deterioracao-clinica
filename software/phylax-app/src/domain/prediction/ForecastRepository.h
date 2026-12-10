#pragma once

#include "domain/prediction/HourlyVitals.h"

#include <QtGlobal>

#include <optional>
#include <vector>

struct ForecastRun
{
    qint64 at = 0;
    std::optional<double> probability;
    bool isAlert = false;
};

struct StoredMonitoring
{
    qint64 startedAt = 0;
    std::vector<VitalsBlock> blocks;
    std::vector<ForecastRun> runs;
};

class ForecastRepository
{
public:
    virtual ~ForecastRepository() = default;

    virtual void startMonitoring(qint64 startedAt) = 0;
    virtual void finishMonitoring() = 0;
    virtual void saveBlock(const VitalsBlock& block) = 0;
    virtual void saveRun(const ForecastRun& run) = 0;
    virtual std::optional<StoredMonitoring> openMonitoring() const = 0;
};
