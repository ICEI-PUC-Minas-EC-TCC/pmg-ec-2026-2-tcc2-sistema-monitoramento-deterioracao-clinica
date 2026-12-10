#include "SyntheticPpg.h"
#include "domain/ppg/PipelineVitalsEstimator.h"

#include <QTest>

namespace
{

void feed(PipelineVitalsEstimator& estimator, SyntheticPpg& signal, double seconds)
{
    const int sampleCount = int(seconds * signal.sampleRateHz);
    for(int index = 0; index < sampleCount; ++index)
    {
        estimator.addSample(signal.next());
    }
}
}

class PipelineVitalsEstimatorTest : public QObject
{
    Q_OBJECT

private slots:
    void test_noReadingBeforeThirtySeconds();
    void test_cardiacReadingsAfterThirtySecondsRespiratoryOnlyAfterSixty();
    void test_heartRateMatchesPulse_data();
    void test_heartRateMatchesPulse();
    void test_oxygenSaturationFollowsLinearCalibration();
    void test_resetDiscardsTheCurrentWindow();
    void test_heartRateOnlyAtOneHundredHertz();
};

void PipelineVitalsEstimatorTest::test_noReadingBeforeThirtySeconds()
{
    PipelineVitalsEstimator estimator;
    SyntheticPpg signal;

    feed(estimator, signal, 29.0);

    QVERIFY(!estimator.heartRate());
    QVERIFY(!estimator.oxygenSaturation());
    QVERIFY(!estimator.respiratoryRate());
}

void PipelineVitalsEstimatorTest::test_cardiacReadingsAfterThirtySecondsRespiratoryOnlyAfterSixty()
{
    PipelineVitalsEstimator estimator;
    SyntheticPpg signal;

    feed(estimator, signal, 36.0);

    QVERIFY(estimator.heartRate());
    QVERIFY2(std::abs(*estimator.heartRate() - 72) <= 3,
             qPrintable(QString::number(*estimator.heartRate())));
    QVERIFY(estimator.oxygenSaturation());
    QVERIFY(!estimator.respiratoryRate());
}

void PipelineVitalsEstimatorTest::test_heartRateMatchesPulse_data()
{
    QTest::addColumn<double>("heartRate");
    QTest::newRow("bradicardia 50") << 50.0;
    QTest::newRow("repouso 72") << 72.0;
    QTest::newRow("taquicardia 115") << 115.0;
}

void PipelineVitalsEstimatorTest::test_heartRateMatchesPulse()
{
    QFETCH(double, heartRate);
    PipelineVitalsEstimator estimator;
    SyntheticPpg signal;
    signal.heartRate = heartRate;

    feed(estimator, signal, 65.0);

    QVERIFY(estimator.heartRate());
    QVERIFY2(std::abs(*estimator.heartRate() - heartRate) <= 3.0,
             qPrintable(QString::number(*estimator.heartRate())));
}

void PipelineVitalsEstimatorTest::test_oxygenSaturationFollowsLinearCalibration()
{
    PipelineVitalsEstimator estimator;
    SyntheticPpg signal;
    signal.ratio = 0.6;

    feed(estimator, signal, 65.0);

    QVERIFY(estimator.oxygenSaturation());
    QVERIFY2(std::abs(*estimator.oxygenSaturation() - 95) <= 2,
             qPrintable(QString::number(*estimator.oxygenSaturation())));
}

void PipelineVitalsEstimatorTest::test_resetDiscardsTheCurrentWindow()
{
    PipelineVitalsEstimator estimator;
    SyntheticPpg signal;
    feed(estimator, signal, 65.0);
    QVERIFY(estimator.heartRate());

    estimator.reset();
    feed(estimator, signal, 29.0);

    QVERIFY(!estimator.heartRate());
}

void PipelineVitalsEstimatorTest::test_heartRateOnlyAtOneHundredHertz()
{
    PipelineVitalsEstimator estimator(100, PipelineVitalsEstimator::Outputs::HeartRateOnly);
    SyntheticPpg signal;
    signal.sampleRateHz = 100.0;
    signal.heartRate = 73.0;

    feed(estimator, signal, 40.0);

    QVERIFY(estimator.preciseHeartRate());
    QVERIFY2(std::abs(*estimator.preciseHeartRate() - 73.0) <= 1.0,
             qPrintable(QString::number(*estimator.preciseHeartRate())));
    QVERIFY(!estimator.oxygenSaturation());
    QVERIFY(!estimator.respiratoryRate());
}

QTEST_APPLESS_MAIN(PipelineVitalsEstimatorTest)
#include "tst_pipelinevitalsestimator.moc"
