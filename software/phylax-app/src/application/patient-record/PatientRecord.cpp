#include "application/patient-record/PatientRecord.h"

#include <algorithm>

PatientRecord::PatientRecord(PatientSession session)
    : m_session(std::move(session))
{
}

void PatientRecord::resume(qint64 startedAt)
{
    clearRecords();
    m_session.monitoringStartedAt = startedAt;
}

void PatientRecord::start(qint64 now)
{
    clearRecords();
    m_session.monitoringStartedAt = now;
}

void PatientRecord::finish()
{
    clearRecords();
    m_session.monitoringStartedAt.reset();
}

void PatientRecord::clearRecords()
{
    m_session.pressureHistory.clear();
    m_session.oxygen.reset();
    m_session.events.clear();
    m_session.scoreLog.clear();
    m_session.vitalHistory.clear();
}

void PatientRecord::addEvent(qint64 at, const QString& text, EventKind kind)
{
    if(isActive())
    {
        m_session.events.append({at, text, kind});
    }
}

void PatientRecord::logScore(const News2::Snapshot& snapshot)
{
    if(isActive())
    {
        m_session.scoreLog.append({
            snapshot.takenAt,
            snapshot.total,
            snapshot.isComplete,
            News2::monitoringIntervalMinutes(snapshot)
        });
    }
}

void PatientRecord::recordVitalSample(const VitalSample& sample)
{
    if(isActive())
    {
        m_session.vitalHistory.append(sample);
    }
}

void PatientRecord::recordManualEntry(int systolic, bool isOnSupplementalOxygen, qint64 at)
{
    m_session.pressureHistory.append({systolic, at});
    m_session.oxygen = OxygenRecord{isOnSupplementalOxygen, at};
}

std::optional<PressureRecord> PatientRecord::lastPressure() const
{
    if(m_session.pressureHistory.isEmpty())
    {
        return std::nullopt;
    }
    return m_session.pressureHistory.last();
}

int PatientRecord::lastCompleteIntervalMinutes() const
{
    const auto lastComplete = std::find_if(
        m_session.scoreLog.crbegin(), m_session.scoreLog.crend(),
        [](const ScoreLogEntry& entry) { return entry.isComplete; }
    );
    return lastComplete != m_session.scoreLog.crend() ? lastComplete->intervalMinutes : 240;
}

int PatientRecord::highestScoreIn(qint64 slotStart, qint64 slotLength) const
{
    int highest = -1;
    for(const ScoreLogEntry& entry : m_session.scoreLog)
    {
        if(entry.at >= slotStart && entry.at < slotStart + slotLength)
        {
            highest = std::max(highest, entry.total);
        }
    }
    return highest;
}

int PatientRecord::highestScore() const
{
    int highest = -1;
    for(const ScoreLogEntry& entry : m_session.scoreLog)
    {
        highest = std::max(highest, entry.total);
    }
    return highest;
}

int PatientRecord::alarmCount() const
{
    return int(std::count_if(
        m_session.events.cbegin(), m_session.events.cend(),
        [](const ClinicalEvent& event) { return event.kind == EventKind::Alarm; }
    ));
}
