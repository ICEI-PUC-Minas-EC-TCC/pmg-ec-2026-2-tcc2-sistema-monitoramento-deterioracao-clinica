#include "application/prediction/DeteriorationForecast.h"
#include "infra/storage/SqliteForecastRepository.h"

#include <QTemporaryDir>
#include <QTest>

namespace
{

constexpr qint64 Block = DeteriorationForecast::BlockMilliseconds;
constexpr qint64 Minute = 60'000;
constexpr qint64 MonitoringStart = 1'700'000'000'000;

// Guarda cada pedido; o teste responde quando quiser, como o processo do modelo.
class PendingPredictor : public DeteriorationPredictor
{
public:
    void predict(const std::vector<HourlyVitals>& hours, Completion completion) override
    {
        requests.push_back(hours);
        m_completion = std::move(completion);
    }

    bool hasPending() const { return bool(m_completion); }

    void answer(std::optional<double> probability, bool isAlert = false)
    {
        DeteriorationPrediction prediction;
        prediction.probability = probability;
        prediction.isAlert = isAlert;
        if(!probability)
        {
            prediction.missing = {ModelVital::SystolicPressure};
        }
        Completion completion = std::move(m_completion);
        m_completion = nullptr;
        completion(prediction);
    }

    std::vector<std::vector<HourlyVitals>> requests;

private:
    Completion m_completion;
};

void measureBlock(DeteriorationForecast& forecast, int heartRate)
{
    for(int reading = 0; reading < 10; ++reading)
    {
        forecast.recordPulseOximetry(heartRate + reading % 3, 96, 16);
        forecast.recordTemperature(36.8);
    }
}

// Mede e fecha os blocos de first a last (o bloco k fecha em MonitoringStart + k × 5 min) com
// FC 60 + k. Os pedidos ao modelo são respondidos sem probabilidade, menos o do último bloco,
// que fica pendente.
void closeBlocks(DeteriorationForecast& forecast, PendingPredictor& predictor, int first, int last)
{
    for(int block = first; block <= last; ++block)
    {
        measureBlock(forecast, 60 + block);
        forecast.update(MonitoringStart + block * Block);
        if(block < last && predictor.hasPending())
        {
            predictor.answer(std::nullopt);
        }
    }
}

}

// A predição durante o monitoramento: 20 min de estabilização sem gravar, depois um bloco de 5 min
// fechado com a mediana de cada sinal vital, um pedido ao modelo por bloco a partir de 1 h 20, com
// o bloco de 1 h antes (t-1) e o que acabou de fechar (t), resposta assíncrona e retomada depois
// de reiniciar o equipamento.
class DeteriorationForecastTest : public QObject
{
    Q_OBJECT

private slots:
    void test_closedBlockCarriesTheMedianOfEachVital();
    void test_readingsOfTheStabilizationAreNotStored();
    void test_pressureTypedDuringTheStabilizationIsKept();
    void test_nothingIsAskedBeforeOneHourTwentyMinutes();
    void test_firstRunAtOneHourTwentyThenOneEveryFiveMinutes();
    void test_runGetsTheBlockOneHourBeforeAndTheLatestOne();
    void test_answerArrivesLaterAsACompletedRun();
    void test_supplementalOxygenEntersAsInspiredFraction();
    void test_blocksMissedWhileOffAreNotStoredAndAskedOnce();
    void test_doesNotOverlapARunStillWithoutAnswer();
    void test_answerFromAFinishedMonitoringIsIgnored();
    void test_resumesTheOpenMonitoringAfterRestart();
    void test_withoutModelNothingIsAsked();
};

void DeteriorationForecastTest::test_closedBlockCarriesTheMedianOfEachVital()
{
    PendingPredictor predictor;
    DeteriorationForecast forecast(&predictor, nullptr);
    forecast.startMonitoring(MonitoringStart);
    forecast.update(MonitoringStart + 4 * Block);
    forecast.recordSystolicPressure(118);
    measureBlock(forecast, 80);

    forecast.update(MonitoringStart + 5 * Block);

    QCOMPARE(forecast.blocks().size(), size_t(1));
    const VitalsBlock& block = forecast.blocks().front();
    QCOMPARE(block.start, MonitoringStart + 20 * Minute);
    QCOMPARE(block[ModelVital::HeartRate], 81.0);
    QCOMPARE(block[ModelVital::SystolicPressure], 118.0);
    QCOMPARE(block[ModelVital::Temperature], 36.8);
    // sem registro de O₂, o modelo usa ar ambiente por conta própria
    QVERIFY(!block[ModelVital::InspiredOxygenFraction]);
}

void DeteriorationForecastTest::test_readingsOfTheStabilizationAreNotStored()
{
    PendingPredictor predictor;
    DeteriorationForecast forecast(&predictor, nullptr);
    forecast.startMonitoring(MonitoringStart);

    closeBlocks(forecast, predictor, 1, 4);
    QVERIFY(forecast.blocks().empty());
    closeBlocks(forecast, predictor, 5, 5);

    QCOMPARE(forecast.blocks().size(), size_t(1));
    QCOMPARE(forecast.blocks().front().start, MonitoringStart + 20 * Minute);
    QCOMPARE(forecast.blocks().front()[ModelVital::HeartRate], 66.0);
}

void DeteriorationForecastTest::test_pressureTypedDuringTheStabilizationIsKept()
{
    PendingPredictor predictor;
    DeteriorationForecast forecast(&predictor, nullptr);
    forecast.startMonitoring(MonitoringStart);
    forecast.recordSystolicPressure(118);

    closeBlocks(forecast, predictor, 1, 5);

    QCOMPARE(forecast.blocks().front()[ModelVital::SystolicPressure], 118.0);
}

void DeteriorationForecastTest::test_nothingIsAskedBeforeOneHourTwentyMinutes()
{
    PendingPredictor predictor;
    DeteriorationForecast forecast(&predictor, nullptr);
    forecast.startMonitoring(MonitoringStart);
    QCOMPARE(forecast.nextRunAt(), MonitoringStart + 80 * Minute);
    QCOMPARE(forecast.earliestResultAt(), MonitoringStart + 80 * Minute);

    closeBlocks(forecast, predictor, 1, 15);

    QCOMPARE(forecast.blocks().size(), size_t(11));
    QVERIFY(predictor.requests.empty());
    QCOMPARE(forecast.nextRunAt(), MonitoringStart + 80 * Minute);
}

void DeteriorationForecastTest::test_firstRunAtOneHourTwentyThenOneEveryFiveMinutes()
{
    PendingPredictor predictor;
    DeteriorationForecast forecast(&predictor, nullptr);
    forecast.startMonitoring(MonitoringStart);

    closeBlocks(forecast, predictor, 1, 18);

    // à 1 h 20, com 1 h de blocos (de 0:20 a 1:20): t-1 é o primeiro e t, o último
    QCOMPARE(predictor.requests.size(), size_t(3));
    QCOMPARE(predictor.requests.front().size(), size_t(2));
    QCOMPARE(predictor.requests.front()[0].hourStart, MonitoringStart + 20 * Minute);
    QCOMPARE(predictor.requests.front()[1].hourStart, MonitoringStart + 75 * Minute);
    QCOMPARE(forecast.nextRunAt(), MonitoringStart + 95 * Minute);
}

void DeteriorationForecastTest::test_runGetsTheBlockOneHourBeforeAndTheLatestOne()
{
    PendingPredictor predictor;
    DeteriorationForecast forecast(&predictor, nullptr);
    forecast.startMonitoring(MonitoringStart);

    closeBlocks(forecast, predictor, 1, 30);

    // às 2 h 30: t-1 é o bloco [1:25, 1:30) e t, o bloco [2:25, 2:30)
    const std::vector<HourlyVitals>& hours = predictor.requests.back();
    QCOMPARE(hours.size(), size_t(2));
    QCOMPARE(hours[0].hourStart, MonitoringStart + 85 * Minute);
    QCOMPARE(hours[1].hourStart, MonitoringStart + 145 * Minute);
    QCOMPARE(hours[0][ModelVital::HeartRate], 79.0);
    QCOMPARE(hours[1][ModelVital::HeartRate], 91.0);
}

void DeteriorationForecastTest::test_answerArrivesLaterAsACompletedRun()
{
    PendingPredictor predictor;
    DeteriorationForecast forecast(&predictor, nullptr);
    forecast.startMonitoring(MonitoringStart);
    closeBlocks(forecast, predictor, 1, 16);
    QVERIFY(forecast.isPredicting());
    QVERIFY(forecast.takeCompletedRuns().empty());

    predictor.answer(0.62, true);

    QVERIFY(!forecast.isPredicting());
    const std::vector<DeteriorationForecast::Run> runs = forecast.takeCompletedRuns();
    QCOMPARE(runs.size(), size_t(1));
    QCOMPARE(runs.front().at, MonitoringStart + 80 * Minute);
    QCOMPARE(runs.front().probability, 0.62);
    QVERIFY(runs.front().isAlert);
    QCOMPARE(forecast.lastRun()->probability, 0.62);
    QVERIFY(forecast.takeCompletedRuns().empty());
}

void DeteriorationForecastTest::test_supplementalOxygenEntersAsInspiredFraction()
{
    PendingPredictor predictor;
    DeteriorationForecast forecast(&predictor, nullptr);
    forecast.startMonitoring(MonitoringStart);
    forecast.recordOxygen(true);
    forecast.update(MonitoringStart + 4 * Block);
    measureBlock(forecast, 80);

    forecast.update(MonitoringStart + 5 * Block);

    QCOMPARE(forecast.blocks().front()[ModelVital::InspiredOxygenFraction],
             DeteriorationForecast::SupplementalOxygenFraction);
}

void DeteriorationForecastTest::test_blocksMissedWhileOffAreNotStoredAndAskedOnce()
{
    PendingPredictor predictor;
    DeteriorationForecast forecast(&predictor, nullptr);
    forecast.startMonitoring(MonitoringStart);
    closeBlocks(forecast, predictor, 1, 16);
    predictor.answer(std::nullopt);

    forecast.update(MonitoringStart + 24 * Block + 10);

    QCOMPARE(forecast.blocks().size(), size_t(12));
    QCOMPARE(predictor.requests.size(), size_t(2));
    // t [1:55, 2:00) não foi medido: repete o último bloco medido, o de 1:15
    QCOMPARE(predictor.requests.back().back().hourStart, MonitoringStart + 115 * Minute);
    QCOMPARE(predictor.requests.back().back()[ModelVital::HeartRate], 77.0);
    QCOMPARE(forecast.nextRunAt(), MonitoringStart + 25 * Block);
}

void DeteriorationForecastTest::test_doesNotOverlapARunStillWithoutAnswer()
{
    PendingPredictor predictor;
    DeteriorationForecast forecast(&predictor, nullptr);
    forecast.startMonitoring(MonitoringStart);
    closeBlocks(forecast, predictor, 1, 16);

    measureBlock(forecast, 90);
    forecast.update(MonitoringStart + 17 * Block);

    QCOMPARE(predictor.requests.size(), size_t(1));
    QCOMPARE(forecast.blocks().size(), size_t(13));
}

void DeteriorationForecastTest::test_answerFromAFinishedMonitoringIsIgnored()
{
    PendingPredictor predictor;
    DeteriorationForecast forecast(&predictor, nullptr);
    forecast.startMonitoring(MonitoringStart);
    closeBlocks(forecast, predictor, 1, 16);

    forecast.finishMonitoring();
    forecast.startMonitoring(MonitoringStart + 2 * 60 * Minute);
    predictor.answer(0.9, true);

    QVERIFY(!forecast.lastRun());
    QVERIFY(forecast.takeCompletedRuns().empty());
}

void DeteriorationForecastTest::test_resumesTheOpenMonitoringAfterRestart()
{
    QTemporaryDir directory;
    const QString path = directory.filePath("forecast.sqlite");
    PendingPredictor predictor;
    {
        QString error;
        const auto repository = SqliteForecastRepository::open(path, error);
        DeteriorationForecast forecast(&predictor, repository.get());
        forecast.startMonitoring(MonitoringStart);
        closeBlocks(forecast, predictor, 1, 24);
        predictor.answer(0.41);
    }

    QString error;
    const auto repository = SqliteForecastRepository::open(path, error);
    DeteriorationForecast restarted(&predictor, repository.get());
    const std::optional<qint64> startedAt = restarted.resumeOpenMonitoring();
    measureBlock(restarted, 96);
    restarted.update(MonitoringStart + 25 * Block);

    QCOMPARE(startedAt, MonitoringStart);
    QCOMPARE(restarted.blocks().size(), size_t(21));
    QCOMPARE(restarted.lastRun()->probability, 0.41);
    // o bloco gravado 1 h antes entra como t-1 no primeiro pedido depois do reinício
    QCOMPARE(predictor.requests.back().size(), size_t(2));
    QCOMPARE(predictor.requests.back()[0][ModelVital::HeartRate], 74.0);
    QCOMPARE(restarted.nextRunAt(), MonitoringStart + 26 * Block);
}

void DeteriorationForecastTest::test_withoutModelNothingIsAsked()
{
    DeteriorationForecast forecast(nullptr, nullptr);
    forecast.startMonitoring(MonitoringStart);
    measureBlock(forecast, 80);
    forecast.update(MonitoringStart + 5 * 60 * Minute);

    QVERIFY(!forecast.isAvailable());
    QVERIFY(!forecast.isPredicting());
    QVERIFY(!forecast.lastRun());
}

QTEST_GUILESS_MAIN(DeteriorationForecastTest)
#include "tst_deteriorationforecast.moc"
