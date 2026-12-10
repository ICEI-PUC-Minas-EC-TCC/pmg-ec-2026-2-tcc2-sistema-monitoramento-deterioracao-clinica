#pragma once

#include "domain/news2/News2Score.h"
#include "domain/vital-signs/TrendTracker.h"
#include "domain/vital-signs/VitalSigns.h"

#include <QtGlobal>

#include <optional>

class VitalSignsMonitor
{
public:
    static constexpr qint64 StabilizationMilliseconds = 60'000;

    struct OpticalReading
    {
        int heartRate = 0;
        int oxygenSaturation = 0;
        int respiratoryRate = 0;
        qint64 at = 0;
    };

    enum class ContactChange
    {
        Unchanged,
        Initial,
        Lost,
        Reconnected
    };

    VitalSignsMonitor();

    bool recordPulseOximetry(int heartRate, int oxygenSaturation, int respiratoryRate, qint64 now);
    void recordTemperature(double celsius);
    ContactChange recordFingerContact(bool hasFingerContact, qint64 now);

    bool hasFingerContact() const { return m_hasFingerContact; }
    bool hasOpticalReading() const { return m_hasFingerContact && m_lastOptical.has_value(); }
    bool isMeasuring() const { return m_hasFingerContact && !m_lastOptical; }
    std::optional<qint64> measuringUntil() const;
    bool hasStabilized() const { return m_hasStabilized; }
    bool isWaitingForFinger() const { return !m_hasFingerContact && !m_hasEverHadContact; }
    bool isContactLost() const { return !m_hasFingerContact && m_hasEverHadContact; }
    qint64 contactLostAt() const { return m_contactLostAt; }

    const std::optional<OpticalReading>& lastOptical() const { return m_lastOptical; }
    std::optional<double> temperature() const;

    const TrendTracker& heartRateTrend() const { return m_heartRateTrend; }
    const TrendTracker& oxygenSaturationTrend() const { return m_oxygenSaturationTrend; }
    const TrendTracker& respiratoryRateTrend() const { return m_respiratoryRateTrend; }

    void fillNews2Inputs(News2::Inputs& inputs) const;
    VitalSample sample(qint64 now) const;

private:
    std::optional<OpticalReading> m_lastOptical;
    std::optional<double> m_temperature;
    bool m_hasFingerContact = true;
    bool m_hasEverHadContact = false;
    qint64 m_contactLostAt = 0;
    std::optional<qint64> m_contactStartedAt;
    bool m_hasStabilized = false;
    TrendTracker m_heartRateTrend;
    TrendTracker m_oxygenSaturationTrend;
    TrendTracker m_respiratoryRateTrend;
};
