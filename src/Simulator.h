#pragma once

#include "InstrumentModel.h"
#include <QObject>
#include <QTimer>
#include <QtQml/qqml.h>

class Simulator : public QObject
{
    Q_OBJECT
    QML_ELEMENT
public:
    explicit Simulator(QObject *parent = nullptr);

    Q_PROPERTY(InstrumentModel *model READ model WRITE setModel NOTIFY modelChanged)
    Q_PROPERTY(bool running READ running WRITE setRunning NOTIFY runningChanged)
    Q_PROPERTY(int scenario READ scenario WRITE setScenario NOTIFY scenarioChanged)

    InstrumentModel *model() const { return m_model; }
    void setModel(InstrumentModel *model);

    bool running() const { return m_running; }
    void setRunning(bool running);

    int scenario() const { return m_scenario; }
    void setScenario(int scenario);

signals:
    void modelChanged();
    void runningChanged();
    void scenarioChanged();

private:
    void tick();

    InstrumentModel *m_model = nullptr;
    QTimer m_timer;
    bool m_running = false;
    int m_scenario = 0; // 0 normal, 1 weak, 2 lost, 3 fault, 4 takeover, 5 detecting
    qint64 m_lastTickMs = 0;
    double m_phase = 0.0;
    double m_speed = 0.0;
    double m_odometer = 12345.6;
};
