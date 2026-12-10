#include "domain/prediction/PredictionHours.h"

#include <QTest>

namespace
{

constexpr qint64 Minute = 60'000;
constexpr qint64 FirstBlock = 1'700'000'000'000;

VitalsBlock blockAt(qint64 minutesFromFirst, double heartRate)
{
    VitalsBlock block;
    block.start = FirstBlock + minutesFromFirst * Minute;
    block[ModelVital::HeartRate] = heartRate;
    return block;
}

std::vector<VitalsBlock> blocksUntil(qint64 lastMinute)
{
    std::vector<VitalsBlock> blocks;
    for(qint64 minute = 0; minute <= lastMinute; minute += 5)
    {
        blocks.push_back(blockAt(minute, 60.0 + double(minute) / 5.0));
    }
    return blocks;
}

}

// Entrada do modelo: t é o último bloco fechado e t-1 o bloco de 1 h antes (ou o mais antigo,
// enquanto ainda não houver 1 h de blocos).
class PredictionHoursTest : public QObject
{
    Q_OBJECT

private slots:
    void test_nothingWithoutAnEarlierBlock();
    void test_withLessThanAnHourThePreviousIsTheOldestBlock();
    void test_previousIsTheBlockOneHourBeforeTheLatest();
    void test_vitalMissingInTheBlockKeepsTheLastMeasuredValue();
    void test_gapOneHourBeforeUsesTheLastBlockBeforeIt();
};

void PredictionHoursTest::test_nothingWithoutAnEarlierBlock()
{
    QVERIFY(PredictionHours::endingWith(blocksUntil(0), FirstBlock).empty());
    QVERIFY(PredictionHours::endingWith({}, FirstBlock + 60 * Minute).empty());
}

void PredictionHoursTest::test_withLessThanAnHourThePreviousIsTheOldestBlock()
{
    const std::vector<HourlyVitals> hours =
        PredictionHours::endingWith(blocksUntil(55), FirstBlock + 55 * Minute);

    QCOMPARE(hours[0].hourStart, FirstBlock);
    QCOMPARE(hours[0][ModelVital::HeartRate], 60.0);
    QCOMPARE(hours[1][ModelVital::HeartRate], 71.0);
}

void PredictionHoursTest::test_previousIsTheBlockOneHourBeforeTheLatest()
{
    const std::vector<HourlyVitals> hours =
        PredictionHours::endingWith(blocksUntil(75), FirstBlock + 75 * Minute);

    QCOMPARE(hours.size(), size_t(2));
    QCOMPARE(hours[0].hourStart, FirstBlock + 15 * Minute);
    QCOMPARE(hours[1].hourStart, FirstBlock + 75 * Minute);
    QCOMPARE(hours[0][ModelVital::HeartRate], 63.0);
    QCOMPARE(hours[1][ModelVital::HeartRate], 75.0);
}

void PredictionHoursTest::test_vitalMissingInTheBlockKeepsTheLastMeasuredValue()
{
    std::vector<VitalsBlock> blocks = blocksUntil(60);
    blocks.front()[ModelVital::SystolicPressure] = 125.0;

    const std::vector<HourlyVitals> hours =
        PredictionHours::endingWith(blocks, FirstBlock + 60 * Minute);

    QCOMPARE(hours[0][ModelVital::SystolicPressure], 125.0);
    QCOMPARE(hours[1][ModelVital::SystolicPressure], 125.0);
    QVERIFY(!hours[1][ModelVital::Temperature]);
}

void PredictionHoursTest::test_gapOneHourBeforeUsesTheLastBlockBeforeIt()
{
    // sem bloco aos 20 min (sem dedo): t-1 repete o bloco de 15 min
    std::vector<VitalsBlock> blocks = blocksUntil(80);
    blocks.erase(blocks.begin() + 4);

    const std::vector<HourlyVitals> hours =
        PredictionHours::endingWith(blocks, FirstBlock + 80 * Minute);

    QCOMPARE(hours[0].hourStart, FirstBlock + 20 * Minute);
    QCOMPARE(hours[0][ModelVital::HeartRate], 63.0);
}

QTEST_APPLESS_MAIN(PredictionHoursTest)
#include "tst_predictionhours.moc"
