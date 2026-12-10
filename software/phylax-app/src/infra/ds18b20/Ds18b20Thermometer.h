#pragma once

#include <QObject>
#include <QString>
#include <QThread>

#include <optional>

class Ds18b20Thermometer : public QObject
{
    Q_OBJECT

public:
    explicit Ds18b20Thermometer(
        QString devicesDirectory = QStringLiteral("/sys/bus/w1/devices"),
        int intervalMilliseconds = 10000,
        QObject* parent = nullptr
    );
    ~Ds18b20Thermometer() override;

    void start();

    static std::optional<double> readOnce(const QString& devicesDirectory);

signals:
    void temperatureMeasured(double celsius);

private:
    QString m_devicesDirectory;
    int m_intervalMilliseconds;
    QThread m_thread;
};
