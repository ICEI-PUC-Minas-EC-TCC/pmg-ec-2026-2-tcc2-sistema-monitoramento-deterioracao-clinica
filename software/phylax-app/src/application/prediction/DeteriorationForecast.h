#pragma once

#include "domain/prediction/DeteriorationPredictor.h"
#include "domain/prediction/ForecastRepository.h"
#include "domain/prediction/PredictionHours.h"
#include "domain/prediction/VitalsBlockAggregator.h"

#include <QtGlobal>

#include <memory>
#include <optional>
#include <vector>

class DeteriorationForecast
{
public:
    static constexpr qint64 BlockMilliseconds = 300'000;
    static constexpr qint64 HourMilliseconds = PredictionHours::HourMilliseconds;
    static constexpr qint64 StabilizationMilliseconds = 20 * 60'000;
    static constexpr double SupplementalOxygenFraction = 0.28;
    static constexpr double RoomAirOxygenFraction = 0.21;

    struct Run
    {
        qint64 at = 0;
        std::optional<double> probability;
        bool isAlert = false;
        std::vector<ModelVital> missing;
        QString error;
    };

    DeteriorationForecast(DeteriorationPredictor* predictor, ForecastRepository* repository);

    bool isAvailable() const { return m_predictor != nullptr; }
    bool isActive() const { return m_monitoringStartedAt.has_value(); }
    bool isPredicting() const { return m_pendingRunAt.has_value(); }

    std::optional<qint64> resumeOpenMonitoring();
    void startMonitoring(qint64 now);
    void finishMonitoring();

    void recordPulseOximetry(int heartRate, int oxygenSaturation, int respiratoryRate);
    void recordTemperature(double celsius);
    void recordSystolicPressure(int systolic);
    void recordOxygen(bool isOnSupplementalOxygen);

    void update(qint64 now);
    std::vector<Run> takeCompletedRuns();

    const std::optional<Run>& lastRun() const { return m_lastRun; }
    std::optional<double> previousProbability() const { return m_previousProbability; }
    const std::vector<VitalsBlock>& blocks() const { return m_blocks; }
    qint64 monitoringStartedAt() const { return m_monitoringStartedAt.value_or(0); }
    qint64 nextRunAt() const;
    qint64 earliestResultAt() const;

private:
    void closeBlock(qint64 blockStart);
    qint64 firstRunAt() const;
    void requestRun(qint64 at);
    void complete(qint64 at, const DeteriorationPrediction& prediction);
    void rememberRun(const Run& run);

    DeteriorationPredictor* m_predictor;
    ForecastRepository* m_repository;
    std::optional<qint64> m_monitoringStartedAt;
    qint64 m_currentBlockStart = 0;
    VitalsBlockAggregator m_aggregator;
    std::vector<VitalsBlock> m_blocks;
    std::optional<bool> m_isOnSupplementalOxygen;
    std::optional<qint64> m_pendingRunAt;
    std::vector<Run> m_completedRuns;
    std::optional<Run> m_lastRun;
    std::optional<double> m_previousProbability;
    std::shared_ptr<int> m_monitoringGeneration = std::make_shared<int>(0);
};
