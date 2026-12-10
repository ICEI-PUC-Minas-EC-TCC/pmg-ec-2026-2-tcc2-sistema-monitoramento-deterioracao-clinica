#pragma once

#include "domain/ppg/PpgSample.h"

#include <cstdint>
#include <optional>
#include <vector>

class AcquisitionTrace
{
public:
    struct Publication
    {
        int heartRate = 0;
        int oxygenSaturation = 0;
        int respiratoryRate = 0;
        int processorHeartRate = 0;
        double pipelineHeartRate = 0.0;
        int rawRespiratoryRate = 0;
        double sampleRateCorrection = 1.0;
        uint64_t lostSampleCount = 0;
    };

    virtual ~AcquisitionTrace() = default;

    virtual void recordSample(
        const PpgSample& sample,
        bool hasFingerContact,
        std::optional<double> plethysmographyDisplay,
        const std::vector<double>& respirationDisplay
    ) = 0;
    virtual void recordPublication(const Publication& publication) = 0;
};
