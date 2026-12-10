#pragma once

#include "domain/prediction/DeteriorationPredictor.h"
#include "domain/prediction/ForecastRepository.h"
#include "domain/prediction/PredictionHours.h"
#include "domain/prediction/VitalsBlockAggregator.h"

#include <QtGlobal>

#include <memory>
#include <optional>
#include <vector>

// Predição de deterioração durante o monitoramento. Os primeiros 20 min do monitoramento são de
// estabilização das leituras: nada vai para a predição (só a PA digitada, levada adiante). Depois
// deles, a cada 5 min um bloco fecha com a mediana de cada sinal vital e vai para o repositório.
// Com 1 h de blocos gravados, 1 h 20 após o início, o modelo passa a rodar a cada bloco fechado,
// com o bloco atual (t) e o de 1 h antes (t-1, PredictionHours). A probabilidade só vem com
// todos os sinais vitais já medidos (a PA é digitada); antes disso a execução devolve o que
// falta. O modelo responde depois (roda fora do app). Blocos e execuções ficam gravados, para a predição continuar após um reinício.
class DeteriorationForecast
{
public:
    static constexpr qint64 BlockMilliseconds = 300'000;
    static constexpr qint64 HourMilliseconds = PredictionHours::HourMilliseconds;
    static constexpr qint64 StabilizationMilliseconds = 20 * 60'000;
    // FiO₂ para "O₂ suplementar": o registro manual não informa o fluxo. Valor provisório, de
    // uma cânula nasal a ~2 L/min, até o registro passar a pedir o fluxo ou a FiO₂.
    static constexpr double SupplementalOxygenFraction = 0.28;
    // FiO₂ de ar ambiente
    static constexpr double RoomAirOxygenFraction = 0.21;

    struct Run
    {
        // fim do bloco que a execução avaliou (a hora t)
        qint64 at = 0;
        std::optional<double> probability;
        bool isAlert = false;
        std::vector<ModelVital> missing;
        QString error;
    };

    // predictor nulo: predição desligada; repository nulo: sem persistência
    DeteriorationForecast(DeteriorationPredictor* predictor, ForecastRepository* repository);

    bool isAvailable() const { return m_predictor != nullptr; }
    bool isActive() const { return m_monitoringStartedAt.has_value(); }
    bool isPredicting() const { return m_pendingRunAt.has_value(); }

    // retoma o monitoramento gravado, se houver; devolve o início dele
    std::optional<qint64> resumeOpenMonitoring();
    void startMonitoring(qint64 now);
    void finishMonitoring();

    void recordPulseOximetry(int heartRate, int oxygenSaturation, int respiratoryRate);
    void recordTemperature(double celsius);
    void recordSystolicPressure(int systolic);
    void recordOxygen(bool isOnSupplementalOxygen);

    // fecha os blocos vencidos até now e pede a execução do último
    void update(qint64 now);
    // execuções que terminaram desde a chamada anterior
    std::vector<Run> takeCompletedRuns();

    const std::optional<Run>& lastRun() const { return m_lastRun; }
    std::optional<double> previousProbability() const { return m_previousProbability; }
    const std::vector<VitalsBlock>& blocks() const { return m_blocks; }
    qint64 monitoringStartedAt() const { return m_monitoringStartedAt.value_or(0); }
    qint64 nextRunAt() const;
    qint64 earliestResultAt() const;

private:
    void closeBlock(qint64 blockStart);
    // 20 min de estabilização mais 1 h de blocos gravados, contados do início do monitoramento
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
    // muda a cada monitoramento: a resposta de uma execução de um monitoramento anterior é
    // ignorada, e a de um objeto já destruído também (o weak_ptr não trava mais)
    std::shared_ptr<int> m_monitoringGeneration = std::make_shared<int>(0);
};
