#pragma once

#include "domain/patient/PatientSession.h"

#include <QtGlobal>

#include <optional>

class PatientRecord
{
public:
    explicit PatientRecord(PatientSession session);

    bool isActive() const { return m_session.monitoringStartedAt.has_value(); }
    std::optional<qint64> startedAt() const { return m_session.monitoringStartedAt; }
    void resume(qint64 startedAt);
    void start(qint64 now);
    void finish();

    void addEvent(qint64 at, const QString& text, EventKind kind);
    void logScore(const News2::Snapshot& snapshot);
    void recordVitalSample(const VitalSample& sample);
    void recordManualEntry(int systolic, bool isOnSupplementalOxygen, qint64 at);

    const PatientInfo& patient() const { return m_session.patient; }
    bool useOxygenScale2() const { return m_session.useOxygenScale2; }
    std::optional<PressureRecord> lastPressure() const;
    const std::optional<OxygenRecord>& oxygen() const { return m_session.oxygen; }
    const QVector<PressureRecord>& pressureHistory() const { return m_session.pressureHistory; }
    const QVector<VitalSample>& vitalHistory() const { return m_session.vitalHistory; }
    const QVector<ClinicalEvent>& events() const { return m_session.events; }

    int lastCompleteIntervalMinutes() const;
    int highestScoreIn(qint64 slotStart, qint64 slotLength) const;
    int highestScore() const;
    int alarmCount() const;

private:
    void clearRecords();

    PatientSession m_session;
};
