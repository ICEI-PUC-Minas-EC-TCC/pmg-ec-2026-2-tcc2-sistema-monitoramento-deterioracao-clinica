#pragma once

#include "application/acquisition/AcquisitionTrace.h"

#include <QElapsedTimer>
#include <QFile>
#include <QTextStream>

#include <memory>

class CsvAcquisitionTrace : public AcquisitionTrace
{
public:
    static std::unique_ptr<CsvAcquisitionTrace> open(const QString& path);

    void recordSample(
        const PpgSample& sample,
        bool hasFingerContact,
        std::optional<double> plethysmographyDisplay,
        const std::vector<double>& respirationDisplay
    ) override;
    void recordPublication(const Publication& publication) override;

private:
    explicit CsvAcquisitionTrace(std::unique_ptr<QFile> file);

    std::unique_ptr<QFile> m_file;
    QTextStream m_stream;
    QElapsedTimer m_clock;
};
