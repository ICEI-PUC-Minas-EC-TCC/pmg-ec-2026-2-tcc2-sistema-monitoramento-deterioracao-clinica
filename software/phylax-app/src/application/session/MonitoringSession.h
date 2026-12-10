#pragma once

#include "application/monitoring/VitalSignsMonitor.h"
#include "application/prediction/DeteriorationForecast.h"
#include "application/scoring/News2Assessment.h"
#include "application/patient-record/PatientRecord.h"

#include <QtGlobal>

class AlarmIndicator;

// O monitoramento de um leito: liga os casos de uso às leituras dos sensores, aos comandos da
// enfermagem e ao relógio. O monitoramento começa sozinho quando o app abre e só recomeça com um
// novo paciente. A cada tique fecha o NEWS2 assim que algum ponto muda (e de 30 em 30 s), grava uma amostra dos sinais por
// minuto e pede a predição a cada bloco de 5 min fechado; registra no log as mudanças de escore,
// os alarmes, o sensor e a predição; e acende LED e buzzer. As leituras do primeiro minuto de cada contato do dedo não entram (VitalSignsMonitor).
class MonitoringSession
{
public:
    static constexpr qint64 SnapshotPeriod = 30'000;

    MonitoringSession(
        PatientSession session,
        DeteriorationForecast& forecast,
        AlarmIndicator& alarmIndicator
    );

    // começa o monitoramento, ou retoma o gravado se o equipamento reiniciou, e fecha o 1º NEWS2
    void start(qint64 now);
    void tick(qint64 now);

    void recordPulseOximetry(int heartRate, int oxygenSaturation, int respiratoryRate, qint64 now);
    void recordTemperature(double celsius);
    // false quando nada mudou
    bool recordFingerContact(bool hasFingerContact, qint64 now);

    News2Assessment::MuteChange toggleMute(qint64 now);
    void recordManualEntry(int systolic, bool isOnSupplementalOxygen, qint64 now);
    // apaga o histórico do paciente anterior e recomeça o monitoramento a partir de agora
    void startNewPatient(qint64 now);

    void applyAlarmIndicator(qint64 now, bool isNightMode);

    News2::Inputs currentInputs() const;
    // intervalo de aferição em vigor: com o NEWS2 incompleto, o menor entre o parcial e o do
    // último completo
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
