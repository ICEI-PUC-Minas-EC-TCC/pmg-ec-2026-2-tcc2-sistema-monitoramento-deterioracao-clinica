#pragma once

#include "domain/prediction/ForecastRepository.h"

#include <QString>

#include <memory>

class SqliteForecastRepository : public ForecastRepository
{
public:
    static std::unique_ptr<SqliteForecastRepository> open(const QString& path, QString& error);
    ~SqliteForecastRepository() override;

    void startMonitoring(qint64 startedAt) override;
    void finishMonitoring() override;
    void saveBlock(const VitalsBlock& block) override;
    void saveRun(const ForecastRun& run) override;
    std::optional<StoredMonitoring> openMonitoring() const override;

private:
    explicit SqliteForecastRepository(QString connectionName);

    std::optional<qint64> openMonitoringId() const;

    QString m_connectionName;
};
