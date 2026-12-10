#pragma once

#include "application/monitoring/VitalSignsMonitor.h"
#include "application/prediction/DeteriorationForecast.h"
#include "application/scoring/News2Assessment.h"
#include "application/patient-record/PatientRecord.h"

#include <QtGlobal>

class AlarmIndicator;

class MonitoringSession
{
public:
    static constexpr qint64 SnapshotPeriod = 30'000;

    MonitoringSession(
        PatientSession session,
        DeteriorationForecast& forecast,
        AlarmIndicator& alarmIndicator
    );

    void start(qint64 now);
    void tick(qint64 now);

    void recordPulseOximetry(int heartRate, int oxygenSaturation, int respiratoryRate, qint64 now);
    void recordTemperature(double celsius);
    bool recordFingerContact(bool hasFingerContact, qint64 now);

    News2Assessment::MuteChange toggleMute(qint64 now);
    void recordManualEntry(int systolic, bool isOnSupplementalOxygen, qint64 now);
    void startNewPatient(qint64 now);

    void applyAlarmIndicator(qint64 now, bool isNightMode);

    News2::Inputs currentInputs() const;
    int effectiveIntervalMinutes() const;

    const VitalSignsMonitor& vitals() const { return m_vitals; }
    const News2Assessment& assessment() const { return m_assessment; }
    const PatientRecord& record() const { return m_record; }
    const DeteriorationForecast& forecast() const { return m_forecast; }

private:
    void beginMonitoring(qint64 now, const QString& eventText);
    void takeSnapshot(qint64 now);
    void recordVitalSample(qint64 now);

    VitalSignsMonitor m_vitals;
    News2Assessment m_assessment;
    PatientRecord m_record;
    DeteriorationForecast& m_forecast;
    AlarmIndicator& m_alarmIndicator;
    qint64 m_lastSampleAt = 0;
};
