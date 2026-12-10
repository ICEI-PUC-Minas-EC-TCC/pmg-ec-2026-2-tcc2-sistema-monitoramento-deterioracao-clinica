#pragma once

#include "domain/prediction/DeteriorationPredictor.h"

#include <QObject>
#include <QString>

class PythonProcessPredictor : public QObject, public DeteriorationPredictor
{
    Q_OBJECT

public:
    PythonProcessPredictor(
        QString pythonExecutable,
        QString scriptPath,
        int timeoutMilliseconds = 120'000,
        QObject* parent = nullptr
    );

    void predict(const std::vector<HourlyVitals>& hours, Completion completion) override;

    static QByteArray inputJson(const std::vector<HourlyVitals>& hours);
    static DeteriorationPrediction parseOutput(const QByteArray& output);

private:
    QString m_pythonExecutable;
    QString m_scriptPath;
    int m_timeoutMilliseconds;
};
