#include "infra/storage/SqliteForecastRepository.h"

#include <QTemporaryDir>
#include <QTest>

namespace
{

VitalsBlock blockWithHeartRate(qint64 blockStart, double heartRate)
{
    VitalsBlock block;
    block.start = blockStart;
    block[ModelVital::HeartRate] = heartRate;
    block[ModelVital::Temperature] = 36.9;
    return block;
}

}

// O que a predição precisa para continuar após um reinício fica no arquivo.
class SqliteForecastRepositoryTest : public QObject
{
    Q_OBJECT

private slots:
    void test_withoutMonitoringThereIsNothingOpen();
    void test_keepsTheOpenMonitoringAcrossReopening();
    void test_finishedMonitoringIsNoLongerOpen();
    void test_newMonitoringStartsEmpty();
    void test_rejectsAPathThatCannotBeCreated();
};

void SqliteForecastRepositoryTest::test_withoutMonitoringThereIsNothingOpen()
{
    QTemporaryDir directory;
    QString error;
    const auto repository =
        SqliteForecastRepository::open(directory.filePath("forecast.sqlite"), error);

    QVERIFY2(repository, qPrintable(error));
    QVERIFY(!repository->openMonitoring());
}

void SqliteForecastRepositoryTest::test_keepsTheOpenMonitoringAcrossReopening()
{
    QTemporaryDir directory;
    const QString path = directory.filePath("forecast.sqlite");
    QString error;
    {
        const auto repository = SqliteForecastRepository::open(path, error);
        repository->startMonitoring(1000);
        repository->saveBlock(blockWithHeartRate(1000, 82.0));
        repository->saveRun({301000, std::nullopt});
        repository->saveBlock(blockWithHeartRate(301000, 88.5));
        repository->saveRun({601000, 0.37, false});
    }

    const auto reopened = SqliteForecastRepository::open(path, error);
    const std::optional<StoredMonitoring> monitoring = reopened->openMonitoring();

    QVERIFY(monitoring);
    QCOMPARE(monitoring->startedAt, 1000);
    QCOMPARE(monitoring->blocks.size(), size_t(2));
    QCOMPARE(monitoring->blocks[1].start, 301000);
    QCOMPARE(monitoring->blocks[1][ModelVital::HeartRate], 88.5);
    QVERIFY(!monitoring->blocks[1][ModelVital::SystolicPressure]);
    QCOMPARE(monitoring->runs.size(), size_t(2));
    QVERIFY(!monitoring->runs[0].probability);
    QCOMPARE(monitoring->runs[1].probability, 0.37);
    QVERIFY(!monitoring->runs[1].isAlert);
}

void SqliteForecastRepositoryTest::test_finishedMonitoringIsNoLongerOpen()
{
    QTemporaryDir directory;
    QString error;
    const auto repository =
        SqliteForecastRepository::open(directory.filePath("forecast.sqlite"), error);
    repository->startMonitoring(1000);
    repository->saveBlock(blockWithHeartRate(1000, 82.0));

    repository->finishMonitoring();

    QVERIFY(!repository->openMonitoring());
}

void SqliteForecastRepositoryTest::test_newMonitoringStartsEmpty()
{
    QTemporaryDir directory;
    QString error;
    const auto repository =
        SqliteForecastRepository::open(directory.filePath("forecast.sqlite"), error);
    repository->startMonitoring(1000);
    repository->saveBlock(blockWithHeartRate(1000, 82.0));

    repository->startMonitoring(9000);

    QCOMPARE(repository->openMonitoring()->startedAt, 9000);
    QVERIFY(repository->openMonitoring()->blocks.empty());
}

void SqliteForecastRepositoryTest::test_rejectsAPathThatCannotBeCreated()
{
    QString error;
    const auto repository =
        SqliteForecastRepository::open(QStringLiteral("/nao/existe/forecast.sqlite"), error);

    QVERIFY(!repository);
    QVERIFY(!error.isEmpty());
}

QTEST_GUILESS_MAIN(SqliteForecastRepositoryTest)
#include "tst_sqliteforecastrepository.moc"
