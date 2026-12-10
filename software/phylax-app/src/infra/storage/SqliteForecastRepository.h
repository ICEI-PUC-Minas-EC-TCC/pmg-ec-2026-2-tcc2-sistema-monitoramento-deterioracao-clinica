#pragma once

#include "domain/prediction/ForecastRepository.h"

#include <QString>

#include <memory>

// Monitoramento, blocos de 5 min fechados e predições num arquivo SQLite. Um monitoramento finalizado
// continua no arquivo (finished_at preenchido), mas não é mais o monitoramento aberto.
class SqliteForecastRepository : public ForecastRepository
{
public:
    // nulo, com o motivo em error, se o arquivo não abre ou o esquema não é criado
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
