#include "application/session/MonitoringSession.h"
#include "domain/alarm/AlarmIndicator.h"

#include <QTest>

namespace
{

constexpr qint64 Start = 1'700'000'000'000;
// o dedo encosta em Start: as leituras valem a partir do fim do minuto de medição
constexpr qint64 Measured = Start + VitalSignsMonitor::StabilizationMilliseconds;

// Responde na hora, com a probabilidade dada, e guarda as horas recebidas.
class ImmediatePredictor : public DeteriorationPredictor
{
public:
    void predict(const std::vector<HourlyVitals>& hours, Completion completion) override
    {
        lastHours = hours;
        DeteriorationPrediction prediction;
        if(hours.size() >= 2)
        {
            prediction.probability = probability;
            prediction.isAlert = probability >= 0.4585;
        }
        completion(prediction);
    }

    double probability = 0.87;
    std::vector<HourlyVitals> lastHours;
};

class RecordingAlarmIndicator : public AlarmIndicator
{
public:
    void apply(LedPattern ledPattern, BuzzerPattern buzzerPattern) override
    {
        led = ledPattern;
        buzzer = buzzerPattern;
    }

    LedPattern led = LedPattern::Off;
    BuzzerPattern buzzer = BuzzerPattern::Silent;
};

QStringList eventTexts(const MonitoringSession& session)
{
    QStringList texts;
    for(const ClinicalEvent& event : session.record().events())
    {
        texts << event.text;
    }
    return texts;
}

}

// O monitoramento de um leito: leituras, NEWS2, log do monitoramento e LED/buzzer.
class MonitoringSessionTest : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void test_scoresAReadingAsSoonAsItsSubscoreChanges();
    void test_keepsTheSnapshotWhileNoSubscoreChanges();
    void test_logsScoreChangeAndAlarmDuringTheMonitoring();
    void test_monitoringStartsWhenTheAppOpens();
    void test_fingerLeavingTheSensorIsATechnicalAlarm();
    void test_waitingForTheFirstFingerIsNotAnAlarm();
    void test_manualPressureCompletesTheScore();
    void test_newPatientClearsTheHistory();
    void test_readingsOfTheStabilizationDoNotReachTheForecast();
    void test_scoresAsSoonAsTheMeasuringMinuteEnds();
    void test_logsAPredictionEveryFiveMinutesFromOneHourTwenty();

private:
    RecordingAlarmIndicator* m_indicator = nullptr;
    DeteriorationForecast* m_forecast = nullptr;
    MonitoringSession* m_session = nullptr;
};

void MonitoringSessionTest::init()
{
    m_indicator = new RecordingAlarmIndicator;
    m_forecast = new DeteriorationForecast(nullptr, nullptr);
    m_session = new MonitoringSession(PatientSession{}, *m_forecast, *m_indicator);
    m_session->start(Start);
    m_session->recordFingerContact(false, Start);
    m_session->recordFingerContact(true, Start);
}

void MonitoringSessionTest::cleanup()
{
    delete m_session;
    delete m_forecast;
    delete m_indicator;
}

void MonitoringSessionTest::test_scoresAReadingAsSoonAsItsSubscoreChanges()
{
    m_session->recordPulseOximetry(80, 97, 16, Measured);
    m_session->tick(Measured);
    QCOMPARE(m_session->assessment().snapshot().subscore(News2::Parameter::HeartRate), 0);

    m_session->recordPulseOximetry(120, 97, 16, Measured + 1000);
    m_session->tick(Measured + 1000);
    QCOMPARE(m_session->assessment().snapshot().subscore(News2::Parameter::HeartRate), 2);
    QCOMPARE(m_session->assessment().snapshot().takenAt, Measured + 1000);
}

void MonitoringSessionTest::test_keepsTheSnapshotWhileNoSubscoreChanges()
{
    m_session->recordPulseOximetry(80, 97, 16, Measured);
    m_session->tick(Measured);

    m_session->recordPulseOximetry(85, 98, 17, Measured + 1000);
    m_session->tick(Measured + 29'000);
    QCOMPARE(m_session->assessment().snapshot().takenAt, Measured);

    m_session->tick(Measured + 30'000);
    QCOMPARE(m_session->assessment().snapshot().takenAt, Measured + 30'000);
}

void MonitoringSessionTest::test_logsScoreChangeAndAlarmDuringTheMonitoring()
{
    m_session->recordManualEntry(120, false, Start);
    m_session->recordTemperature(37.0);
    m_session->recordPulseOximetry(80, 97, 16, Measured);
    m_session->tick(Measured);

    // FR 26 vale 3: parâmetro único em 3
    m_session->recordPulseOximetry(80, 97, 26, Measured + 1000);
    m_session->tick(Measured + 30'000);

    const QStringList texts = eventTexts(*m_session);
    QVERIFY(texts.contains(QStringLiteral("Monitoramento iniciado")));
    QVERIFY(texts.contains(QStringLiteral("NEWS2 0 → 3")));
    QVERIFY(texts.contains(QStringLiteral("Alarme: parâmetro único em 3")));
}

void MonitoringSessionTest::test_monitoringStartsWhenTheAppOpens()
{
    QVERIFY(m_session->record().isActive());
    QCOMPARE(m_session->record().startedAt(), Start);
    QVERIFY(eventTexts(*m_session).contains(QStringLiteral("Monitoramento iniciado")));
    QCOMPARE(m_session->forecast().monitoringStartedAt(), Start);
}

void MonitoringSessionTest::test_fingerLeavingTheSensorIsATechnicalAlarm()
{
    m_session->recordPulseOximetry(80, 97, 16, Measured);

    QVERIFY(m_session->recordFingerContact(false, Measured + 5000));
    m_session->applyAlarmIndicator(Measured + 5000, false);

    QVERIFY(m_session->vitals().isContactLost());
    QCOMPARE(m_indicator->led, LedPattern::SteadyWhite);
    QCOMPARE(m_indicator->buzzer, BuzzerPattern::LowPriority);
    QVERIFY(eventTexts(*m_session).contains(
        QStringLiteral("Sensor de dedo sem contato — FC, SpO₂, FR suspensos")
    ));

    m_session->recordFingerContact(true, Measured + 65'000);
    QVERIFY(eventTexts(*m_session).contains(QStringLiteral("Sensor reconectado após 1:00")));
}

void MonitoringSessionTest::test_waitingForTheFirstFingerIsNotAnAlarm()
{
    RecordingAlarmIndicator indicator;
    DeteriorationForecast forecast(nullptr, nullptr);
    MonitoringSession session(PatientSession{}, forecast, indicator);
    session.start(Start);
    session.recordFingerContact(false, Start);
    session.applyAlarmIndicator(Start, false);

    QVERIFY(session.vitals().isWaitingForFinger());
    QCOMPARE(indicator.led, LedPattern::SteadyGreen);
    QCOMPARE(indicator.buzzer, BuzzerPattern::Silent);
}

void MonitoringSessionTest::test_manualPressureCompletesTheScore()
{
    m_session->recordPulseOximetry(80, 97, 16, Measured);
    m_session->recordTemperature(37.0);
    m_session->tick(Measured);
    QVERIFY(!m_session->assessment().snapshot().isComplete);

    m_session->recordManualEntry(95, false, Measured + 1000);

    QVERIFY(m_session->assessment().snapshot().isComplete);
    QCOMPARE(m_session->assessment().snapshot().total, 2);
}

void MonitoringSessionTest::test_newPatientClearsTheHistory()
{
    m_session->recordManualEntry(120, false, Measured);
    QVERIFY(m_session->record().lastPressure());

    m_session->startNewPatient(Measured + 1000);

    QVERIFY(m_session->record().isActive());
    QCOMPARE(m_session->record().startedAt(), Measured + 1000);
    QVERIFY(!m_session->record().lastPressure());
    QCOMPARE(eventTexts(*m_session),
             QStringList{QStringLiteral("Novo paciente: histórico zerado")});
    QCOMPARE(m_session->forecast().monitoringStartedAt(), Measured + 1000);
}

void MonitoringSessionTest::test_readingsOfTheStabilizationDoNotReachTheForecast()
{
    m_session->recordTemperature(35.0);
    m_session->recordPulseOximetry(140, 85, 30, Start + 30'000);
    m_session->recordPulseOximetry(80, 97, 16, Measured);
    m_session->tick(Start + DeteriorationForecast::StabilizationMilliseconds);
    QVERIFY(m_session->forecast().blocks().empty());

    const qint64 stabilized = Start + DeteriorationForecast::StabilizationMilliseconds;
    m_session->recordPulseOximetry(90, 97, 16, stabilized);
    m_session->recordTemperature(36.8);
    m_session->tick(Start + DeteriorationForecast::StabilizationMilliseconds
                    + DeteriorationForecast::BlockMilliseconds);

    const VitalsBlock& block = m_session->forecast().blocks().front();
    QCOMPARE(block.start, Start + DeteriorationForecast::StabilizationMilliseconds);
    QCOMPARE(block[ModelVital::HeartRate], 90.0);
    QCOMPARE(block[ModelVital::Temperature], 36.8);
}

void MonitoringSessionTest::test_scoresAsSoonAsTheMeasuringMinuteEnds()
{
    m_session->tick(Measured - 1000);
    m_session->recordPulseOximetry(80, 97, 16, Measured - 500);
    QVERIFY(!m_session->assessment().snapshot().subscore(News2::Parameter::HeartRate));

    m_session->recordPulseOximetry(80, 97, 16, Measured);

    QCOMPARE(m_session->assessment().snapshot().subscore(News2::Parameter::HeartRate), 0);
    QCOMPARE(m_session->assessment().snapshot().takenAt, Measured);
}

void MonitoringSessionTest::test_logsAPredictionEveryFiveMinutesFromOneHourTwenty()
{
    ImmediatePredictor predictor;
    RecordingAlarmIndicator indicator;
    DeteriorationForecast forecast(&predictor, nullptr);
    MonitoringSession session(PatientSession{}, forecast, indicator);
    session.start(Start);
    session.recordManualEntry(105, true, Start);

    constexpr qint64 Minute = 60'000;
    const auto runUntil = [&](qint64 firstMinute, qint64 lastMinute) {
        for(qint64 minute = firstMinute; minute <= lastMinute; ++minute)
        {
            session.recordPulseOximetry(100 + int(minute / 6), 93, 22, Start + minute * Minute);
            session.recordTemperature(38.2);
            session.tick(Start + minute * Minute);
        }
    };
    // 20 min de estabilização e 1 h de blocos: a primeira predição sai à 1 h 20
    runUntil(0, 79);
    QVERIFY(!eventTexts(session).join('\n').contains(QStringLiteral("Predição 6 h")));

    runUntil(80, 80);
    QCOMPARE(predictor.lastHours.size(), size_t(2));
    // a PA digitada na estabilização vale para t-1 e, repetida, para t
    QCOMPARE(predictor.lastHours[0][ModelVital::SystolicPressure], 105.0);
    QCOMPARE(predictor.lastHours[1][ModelVital::SystolicPressure], 105.0);
    runUntil(81, 85);

    QCOMPARE(eventTexts(session).count(QStringLiteral("Predição 6 h: risco de piora (87%)")), 2);
}

QTEST_APPLESS_MAIN(MonitoringSessionTest)
#include "tst_monitoringsession.moc"
