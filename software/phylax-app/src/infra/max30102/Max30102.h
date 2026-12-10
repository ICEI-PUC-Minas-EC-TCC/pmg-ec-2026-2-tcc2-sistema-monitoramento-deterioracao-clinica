#pragma once

#include "domain/ppg/PpgSensor.h"

#include <QString>

#include <cstdint>
#include <vector>

class Max30102 : public PpgSensor
{
public:
    static constexpr int FullRateHz = 100;

    explicit Max30102(QString devicePath = QStringLiteral("/dev/i2c-1"));
    ~Max30102() override;

    Max30102(const Max30102&) = delete;
    Max30102& operator=(const Max30102&) = delete;

    QString name() const override { return QStringLiteral("MAX30102"); }
    int sampleRateHz() const override { return FullRateHz; }

    bool open() override;
    void close() override;
    bool isOpen() const override { return m_fileDescriptor >= 0; }
    QString errorString() const override { return m_errorString; }

    bool readAvailableSamples(std::vector<PpgSample>& samples) override;

    uint64_t lostSampleCount() const override { return m_lostSampleCount; }

private:
    bool writeRegister(uint8_t reg, uint8_t value);
    bool readRegisters(uint8_t reg, uint8_t* destination, uint16_t length);
    bool fail(const QString& message);

    QString m_devicePath;
    int m_fileDescriptor = -1;
    QString m_errorString;
    uint64_t m_lostSampleCount = 0;
};
