#pragma once

#include "domain/vital-signs/VitalSigns.h"
#include "domain/vital-signs/VitalSignsSource.h"

#include <QElapsedTimer>
#include <QRandomGenerator>
#include <QTimer>

class MockVitalSignsSource : public VitalSignsSource
{
    Q_OBJECT

public:
    explicit MockVitalSignsSource(
        const VitalSigns& target,
        int deteriorationIntervalSeconds,
        QObject* parent = nullptr
    );

    void start() override;

private:
    void emitReading();

    VitalSigns m_target;
    int m_deteriorationIntervalSeconds;
    QTimer m_readingTimer;
    QElapsedTimer m_sinceLastDeterioration;
    QRandomGenerator m_random;
};
