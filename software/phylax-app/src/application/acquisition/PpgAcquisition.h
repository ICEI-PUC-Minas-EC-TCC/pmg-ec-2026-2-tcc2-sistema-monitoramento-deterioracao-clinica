#pragma once

#include "application/monitoring/PpgProcessor.h"
#include "domain/ppg/PipelineVitalsEstimator.h"
#include "domain/ppg/PpgDecimator.h"

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>

class AcquisitionTrace;
class PpgSensor;

class PpgAcquisition : public QObject
{
    Q_OBJECT

public:
    PpgAcquisition(PpgSensor& sensor, AcquisitionTrace* trace, QObject* parent = nullptr);
    ~PpgAcquisition() override;

public slots:
    void start();

signals:
    void pulseOximetryMeasured(int heartRate, int oxygenSaturation, int respiratoryRate);
    void fingerContactChanged(bool hasFingerContact);

private:
    void openSensor();
    void poll();
    void processSample(const PpgSample& sample);
    void publishReading();
    void onFingerContactChanged();
    void handleSensorFailure(const QString& reason);
    void trackSampleRate(size_t newSampleCount);
    double sampleRateCorrection() const;

    PpgSensor& m_sensor;
    AcquisitionTrace* m_trace;
    PpgDecimator m_decimator;
    QElapsedTimer m_sinceLastSample;
    PpgProcessor m_processor;
    PipelineVitalsEstimator m_heartRateEstimator;
    uint64_t m_reportedLostSampleCount = 0;
    QElapsedTimer m_sampleRateClock;
    long m_samplesSinceFirstBatch = 0;
    QTimer m_pollTimer{this};
    QTimer m_publishTimer{this};
    QTimer m_reconnectTimer{this};
};
