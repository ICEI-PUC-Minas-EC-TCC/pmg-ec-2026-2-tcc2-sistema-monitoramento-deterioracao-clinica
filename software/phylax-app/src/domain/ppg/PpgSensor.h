#pragma once

#include "domain/ppg/PpgSample.h"

#include <QString>

#include <cstdint>
#include <vector>

class PpgSensor
{
public:
    virtual ~PpgSensor() = default;

    virtual QString name() const = 0;
    virtual int sampleRateHz() const = 0;

    virtual bool open() = 0;
    virtual void close() = 0;
    virtual bool isOpen() const = 0;
    virtual QString errorString() const = 0;

    virtual bool readAvailableSamples(std::vector<PpgSample>& samples) = 0;
    virtual uint64_t lostSampleCount() const = 0;
};
