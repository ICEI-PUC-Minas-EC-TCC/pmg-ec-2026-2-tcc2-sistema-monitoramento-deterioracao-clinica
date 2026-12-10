#include "domain/ppg/BeatRegularity.h"
#include "domain/ppg/FingerContactDetector.h"
#include "domain/ppg/HeartRateEstimator.h"
#include "domain/ppg/OxygenSaturationEstimator.h"

#include <QTest>

// As peças do PPG isoladas; o conjunto, sobre PPG sintético, está em tst_ppgprocessor.
class PpgEstimatorsTest : public QObject
{
    Q_OBJECT

private slots:
    void test_contactNeedsTwelveSamplesAboveTheEntryThreshold();
    void test_contactStaysBetweenTheThresholds();
    void test_contactIsLostAfterEightSamplesBelowTheExitThreshold();

    void test_heartRateNeedsThreeIntervals();
    void test_heartRateIgnoresAMissedBeat();

    void test_saturationNeedsFourBeats();
    void test_saturationFollowsTheMaximCurve();
    void test_saturationDiscardsImplausibleRatios();
    void test_ratioIsTheMedianOfTheRecentBeats();

    void test_doubledIntervalIsNotRegular();
    void test_tripledAmplitudeIsNotRegular();
};

void PpgEstimatorsTest::test_contactNeedsTwelveSamplesAboveTheEntryThreshold()
{
    FingerContactDetector detector;

    for(int index = 0; index < 11; ++index)
    {
        QVERIFY(!detector.update(120000));
    }
    QVERIFY(detector.update(120000));
    QVERIFY(detector.hasContact());
}

void PpgEstimatorsTest::test_contactStaysBetweenTheThresholds()
{
    FingerContactDetector detector;
    for(int index = 0; index < 12; ++index)
    {
        detector.update(120000);
    }

    // 40000 fica entre a saída (30000) e a entrada (50000): o dedo leve não derruba o contato
    for(int index = 0; index < 50; ++index)
    {
        QVERIFY(!detector.update(40000));
    }
    QVERIFY(detector.hasContact());
}

void PpgEstimatorsTest::test_contactIsLostAfterEightSamplesBelowTheExitThreshold()
{
    FingerContactDetector detector;
    for(int index = 0; index < 12; ++index)
    {
        detector.update(120000);
    }

    for(int index = 0; index < 7; ++index)
    {
        QVERIFY(!detector.update(800));
    }
    QVERIFY(detector.update(800));
    QVERIFY(!detector.hasContact());
}

void PpgEstimatorsTest::test_heartRateNeedsThreeIntervals()
{
    HeartRateEstimator estimator;
    estimator.addInterval(0.8);
    estimator.addInterval(0.8);
    QVERIFY(!estimator.heartRate());

    estimator.addInterval(0.8);

    QCOMPARE(estimator.heartRate(), 75);
}

void PpgEstimatorsTest::test_heartRateIgnoresAMissedBeat()
{
    HeartRateEstimator estimator;
    for(double interval : {0.75, 0.75, 1.5, 0.75, 0.75})
    {
        estimator.addInterval(interval);
    }

    QCOMPARE(estimator.heartRate(), 80);
}

void PpgEstimatorsTest::test_saturationNeedsFourBeats()
{
    OxygenSaturationEstimator estimator;
    for(int beat = 0; beat < 3; ++beat)
    {
        estimator.addBeat(1000.0, 840.0, 120000.0, 140000.0);
    }
    QVERIFY(!estimator.oxygenSaturation());

    estimator.addBeat(1000.0, 840.0, 120000.0, 140000.0);

    QVERIFY(estimator.oxygenSaturation());
}

void PpgEstimatorsTest::test_saturationFollowsTheMaximCurve()
{
    // R = (340/100000) / (1000/100000) = 0,34; com o ganho, 0,34 × 1,74 = 0,5916 →
    // −45,060·0,5916² + 30,354·0,5916 + 94,845 ≈ 97
    OxygenSaturationEstimator estimator;
    for(int beat = 0; beat < 4; ++beat)
    {
        estimator.addBeat(1000.0, 340.0, 100000.0, 100000.0);
    }

    QCOMPARE(estimator.oxygenSaturation(), 97);
    QVERIFY(qAbs(*estimator.ratio() - 0.34) < 1e-9);
}

void PpgEstimatorsTest::test_saturationDiscardsImplausibleRatios()
{
    OxygenSaturationEstimator estimator;
    for(int beat = 0; beat < 4; ++beat)
    {
        // R = 3, fora de 0,2–2 (artefato, não oxigenação)
        estimator.addBeat(1000.0, 3500.0, 120000.0, 140000.0);
    }

    QVERIFY(!estimator.oxygenSaturation());
}

void PpgEstimatorsTest::test_ratioIsTheMedianOfTheRecentBeats()
{
    // R de cada batimento: 0,30, 0,60, 0,36 e 0,48 (IR com AC/DC = 1/100) → mediana 0,42
    OxygenSaturationEstimator estimator;
    estimator.addBeat(1000.0, 300.0, 100000.0, 100000.0);
    estimator.addBeat(1000.0, 600.0, 100000.0, 100000.0);
    estimator.addBeat(1000.0, 360.0, 100000.0, 100000.0);
    QVERIFY(!estimator.ratio());

    estimator.addBeat(1000.0, 480.0, 100000.0, 100000.0);

    QVERIFY(estimator.ratio());
    QVERIFY(qAbs(*estimator.ratio() - 0.42) < 1e-9);
}

void PpgEstimatorsTest::test_doubledIntervalIsNotRegular()
{
    BeatRegularity regularity;

    QVERIFY(!regularity.isRegular(1.6, 0.8, 0.01));
    QVERIFY(regularity.isRegular(0.85, 0.8, 0.01));
}

void PpgEstimatorsTest::test_tripledAmplitudeIsNotRegular()
{
    BeatRegularity regularity;
    for(int beat = 0; beat < 3; ++beat)
    {
        regularity.isRegular(0.8, 0.8, 0.01);
    }

    QVERIFY(!regularity.isRegular(0.8, 0.8, 0.03));
}

QTEST_APPLESS_MAIN(PpgEstimatorsTest)
#include "tst_ppgestimators.moc"
