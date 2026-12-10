#pragma once

#include "domain/prediction/HourlyVitals.h"

#include <QtGlobal>

#include <optional>
#include <vector>

struct ForecastRun
{
    qint64 at = 0;
    // vazio quando o monitoramento ainda não tinha os dados que o modelo exige
    std::optional<double> probability;
    bool isAlert = false;
};

// O monitoramento em andamento, como gravado: o início, os blocos de 5 min já fechados e as predições.
struct StoredMonitoring
{
    qint64 startedAt = 0;
    std::vector<VitalsBlock> blocks;
    std::vector<ForecastRun> runs;
};

// Persistência do que a predição precisa para continuar depois de um reinício do equipamento:
// o modelo usa o bloco atual e o de 1 h antes, e perder os blocos fechados atrasaria a próxima
// predição em uma hora. Implementada em SQLite (infra).
class ForecastRepository
{
public:
    virtual ~ForecastRepository() = default;

    virtual void startMonitoring(qint64 startedAt) = 0;
    virtual void finishMonitoring() = 0;
    virtual void saveBlock(const VitalsBlock& block) = 0;
    virtual void saveRun(const ForecastRun& run) = 0;
    // o monitoramento iniciado e não finalizado, se houver
    virtual std::optional<StoredMonitoring> openMonitoring() const = 0;
};
