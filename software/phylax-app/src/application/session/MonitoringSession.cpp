#include "application/session/MonitoringSession.h"

#include "application/formatting/TimeFormat.h"
#include "domain/alarm/AlarmIndicator.h"
#include "domain/alarm/AlarmPolicy.h"

#include <algorithm>
#include <cmath>

using News2::ResponseLevel;

namespace
{

constexpr qint64 SamplePeriod = TimeFormat::Minute;

QString alarmEventText(ResponseLevel level)
{
    switch(level)
    {
        case ResponseLevel::SingleParameter:
            return QStringLiteral("Alarme: parâmetro único em 3");
        case ResponseLevel::Urgent:
            return QStringLiteral("Alarme: resposta urgente");
        case ResponseLevel::Emergency:
            return QStringLiteral("Alarme: emergência");
        case ResponseLevel::None:
            break;
    }
    return {};
}

QString oxygenDescription(bool isOnSupplementalOxygen)
{
    return isOnSupplementalOxygen ? QStringLiteral("O₂ suplementar")
                                  : QStringLiteral("ar ambiente");
}

}

MonitoringSession::MonitoringSession(
    PatientSession session,
    DeteriorationForecast& forecast,
    AlarmIndicator& alarmIndicator
)
    : m_record(std::move(session))
    , m_forecast(forecast)
    , m_alarmIndicator(alarmIndicator)
{
}

void MonitoringSession::start(qint64 now)
{
    m_lastSampleAt = now;
    if(const std::optional<qint64> startedAt = m_forecast.resumeOpenMonitoring())
    {
        m_record.resume(*startedAt);
        m_record.addEvent(
            now,
            QStringLiteral("Monitoramento retomado após reinício (iniciado às %1)")
                .arg(TimeFormat::hoursMinutes(*startedAt)),
            EventKind::Technical
        );
        takeSnapshot(now);
        return;
    }
    beginMonitoring(now, QStringLiteral("Monitoramento iniciado"));
}

void MonitoringSession::tick(qint64 now)
{
    const bool hasSubscoreChanged =
        News2::evaluate(currentInputs(), now).subscores != m_assessment.snapshot().subscores;
    if(hasSubscoreChanged || now - m_assessment.snapshot().takenAt >= SnapshotPeriod)
    {
        takeSnapshot(now);
    }
    if(!m_record.isActive())
    {
        return;
    }
    m_forecast.update(now);
    for(const DeteriorationForecast::Run& run : m_forecast.takeCompletedRuns())
    {
        if(!run.error.isEmpty())
        {
            m_record.addEvent(now, QStringLiteral("Predição falhou: %1").arg(run.error),
                             EventKind::Technical);
            continue;
        }
        if(run.probability)
        {
            const int percent = int(std::lround(*run.probability * 100.0));
            m_record.addEvent(
                now,
                run.isAlert ? QStringLiteral("Predição 6 h: risco de piora (%1%)").arg(percent)
                            : QStringLiteral("Predição 6 h: sem alerta (%1%)").arg(percent),
                EventKind::Prediction
            );
        }
    }
    if(now - m_lastSampleAt >= SamplePeriod)
    {
        recordVitalSample(now);
    }
}

void MonitoringSession::recordPulseOximetry(
    int heartRate,
    int oxygenSaturation,
    int respiratoryRate,
    qint64 now
)
{
    const bool wasMeasuring = m_vitals.isMeasuring();
    if(!m_vitals.recordPulseOximetry(heartRate, oxygenSaturation, respiratoryRate, now))
    {
        return;
    }
    m_forecast.recordPulseOximetry(heartRate, oxygenSaturation, respiratoryRate);
    // fim do minuto de medição: o NEWS2 fecha com os valores que acabaram de aparecer
    if(wasMeasuring)
    {
        takeSnapshot(now);
    }
}

void MonitoringSession::recordTemperature(double celsius)
{
    m_vitals.recordTemperature(celsius);
    if(m_vitals.hasStabilized())
    {
        m_forecast.recordTemperature(celsius);
    }
}

bool MonitoringSession::recordFingerContact(bool hasFingerContact, qint64 now)
{
    const qint64 lostAt = m_vitals.contactLostAt();
    switch(m_vitals.recordFingerContact(hasFingerContact, now))
    {
        case VitalSignsMonitor::ContactChange::Unchanged:
            return false;
        case VitalSignsMonitor::ContactChange::Initial:
            return true;
        case VitalSignsMonitor::ContactChange::Reconnected:
            m_record.addEvent(
                now,
                QStringLiteral("Sensor reconectado após %1")
                    .arg(TimeFormat::minutesSeconds(now - lostAt)),
                EventKind::Technical
            );
            break;
        case VitalSignsMonitor::ContactChange::Lost:
            m_record.addEvent(
                now,
                QStringLiteral("Sensor de dedo sem contato — FC, SpO₂, FR suspensos"),
                EventKind::Technical
            );
            break;
    }
    takeSnapshot(now);
    return true;
}

News2Assessment::MuteChange MonitoringSession::toggleMute(qint64 now)
{
    const News2Assessment::MuteChange change = m_assessment.toggleMute(now);
    switch(change)
    {
        case News2Assessment::MuteChange::Refused:
            break;
        case News2Assessment::MuteChange::Unmuted:
            m_record.addEvent(now, QStringLiteral("Som reativado manualmente"), EventKind::Staff);
            break;
        case News2Assessment::MuteChange::Muted:
            m_record.addEvent(
                now,
                QStringLiteral("Som silenciado por %1 min")
                    .arg((m_assessment.muteUntil() - now) / TimeFormat::Minute),
                EventKind::Staff
            );
            break;
    }
    return change;
}

void MonitoringSession::recordManualEntry(int systolic, bool isOnSupplementalOxygen, qint64 now)
{
    m_record.recordManualEntry(systolic, isOnSupplementalOxygen, now);
    m_forecast.recordSystolicPressure(systolic);
    m_forecast.recordOxygen(isOnSupplementalOxygen);
    m_record.addEvent(
        now,
        QStringLiteral("PA %1 registrada · %2")
            .arg(systolic).arg(oxygenDescription(isOnSupplementalOxygen)),
        EventKind::Registration
    );
    takeSnapshot(now);
}

void MonitoringSession::startNewPatient(qint64 now)
{
    m_record.finish();
    m_forecast.finishMonitoring();
    beginMonitoring(now, QStringLiteral("Novo paciente: histórico zerado"));
}

void MonitoringSession::beginMonitoring(qint64 now, const QString& eventText)
{
    m_record.start(now);
    m_forecast.startMonitoring(now);
    m_lastSampleAt = now;
    m_record.addEvent(now, eventText, EventKind::Staff);
    recordVitalSample(now);
    takeSnapshot(now);
}

void MonitoringSession::applyAlarmIndicator(qint64 now, bool isNightMode)
{
    const AlarmPolicy::Indication indication = AlarmPolicy::indication(
        m_assessment.level(), m_assessment.isMuted(now), m_vitals.isContactLost(), isNightMode
    );
    m_alarmIndicator.apply(indication.led, indication.buzzer);
}

News2::Inputs MonitoringSession::currentInputs() const
{
    News2::Inputs inputs;
    m_vitals.fillNews2Inputs(inputs);
    if(const auto pressure = m_record.lastPressure())
    {
        inputs.systolicPressure = pressure->systolic;
    }
    if(m_record.oxygen())
    {
        inputs.isOnSupplementalOxygen = m_record.oxygen()->isOnSupplementalOxygen;
    }
    inputs.useOxygenScale2 = m_record.useOxygenScale2();
    return inputs;
}

int MonitoringSession::effectiveIntervalMinutes() const
{
    const News2::Snapshot& snapshot = m_assessment.snapshot();
    const int intervalMinutes = News2::monitoringIntervalMinutes(snapshot);
    if(snapshot.isComplete)
    {
        return intervalMinutes;
    }
    return std::min(intervalMinutes, m_record.lastCompleteIntervalMinutes());
}

void MonitoringSession::takeSnapshot(qint64 now)
{
    const News2Assessment::Outcome outcome = m_assessment.assess(currentInputs(), now);
    m_record.logScore(m_assessment.snapshot());
    if(outcome.scoreChange)
    {
        m_record.addEvent(
            now,
            QStringLiteral("NEWS2 %1 → %2")
                .arg(outcome.scoreChange->first).arg(outcome.scoreChange->second),
            EventKind::Score
        );
    }
    if(outcome.raisedLevel)
    {
        m_record.addEvent(now, alarmEventText(*outcome.raisedLevel), EventKind::Alarm);
    }
    if(outcome.isAlarmCleared)
    {
        m_record.addEvent(now, QStringLiteral("Alarme clínico encerrado"), EventKind::Staff);
    }
}

void MonitoringSession::recordVitalSample(qint64 now)
{
    m_lastSampleAt = now;
    m_record.recordVitalSample(m_vitals.sample(now));
}
