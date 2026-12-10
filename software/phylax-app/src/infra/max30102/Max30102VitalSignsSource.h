#pragma once

#include "application/acquisition/AcquisitionTrace.h"
#include "domain/vital-signs/VitalSignsSource.h"
#include "infra/ds18b20/Ds18b20Thermometer.h"
#include "infra/max30102/Max30102.h"

#include <QThread>

#include <memory>

class PpgAcquisition;

class Max30102VitalSignsSource : public VitalSignsSource
{
    Q_OBJECT

public:
    explicit Max30102VitalSignsSource(QObject* parent = nullptr);
    ~Max30102VitalSignsSource() override;

    void start() override;

private:
    Max30102 m_sensor;
    std::unique_ptr<AcquisitionTrace> m_trace;
    QThread m_acquisitionThread;
    PpgAcquisition* m_acquisition;
    Ds18b20Thermometer m_thermometer;
};
