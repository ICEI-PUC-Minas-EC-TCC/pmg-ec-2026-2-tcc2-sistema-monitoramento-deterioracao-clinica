#pragma once

#include <QObject>

class VitalSignsSource : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;
    ~VitalSignsSource() override = default;

    virtual void start() = 0;

signals:
    void pulseOximetryMeasured(int heartRate, int oxygenSaturation, int respiratoryRate);
    void temperatureMeasured(double celsius);
    void fingerContactChanged(bool hasFingerContact);
};
