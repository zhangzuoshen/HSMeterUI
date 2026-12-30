#pragma once

#include "VehicleData.h"
#include <QObject>
#include <QMutex>
#include <QtQml/qqml.h>

class InstrumentModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
public:
    explicit InstrumentModel(QObject *parent = nullptr);

    // C++ data ingestion: validation, filtering, timeout and state judgement
    void applyRaw(const hs::RawVehicleFrame &raw);
    void copyLaneFrame(hs::LaneFrame *out) const;

    Q_PROPERTY(qreal speedKph READ speedKph NOTIFY valuesChanged)
    Q_PROPERTY(qreal rpm READ rpm NOTIFY valuesChanged)
    Q_PROPERTY(int gear READ gear NOTIFY valuesChanged)
    Q_PROPERTY(QString gearText READ gearText NOTIFY valuesChanged)
    Q_PROPERTY(qreal odometerKm READ odometerKm NOTIFY valuesChanged)
    Q_PROPERTY(qreal fuelPct READ fuelPct NOTIFY valuesChanged)
    Q_PROPERTY(qreal coolantC READ coolantC NOTIFY valuesChanged)
    Q_PROPERTY(quint32 warnings READ warnings NOTIFY valuesChanged)
    Q_PROPERTY(quint32 statusIcons READ statusIcons NOTIFY valuesChanged)
    Q_PROPERTY(bool degraded READ degraded NOTIFY valuesChanged)
    Q_PROPERTY(int laneStatus READ laneStatus NOTIFY valuesChanged)
    Q_PROPERTY(qreal laneCurvature READ laneCurvature NOTIFY valuesChanged)
    Q_PROPERTY(qreal laneOffset READ laneOffset NOTIFY valuesChanged)
    Q_PROPERTY(qreal laneConfidence READ laneConfidence NOTIFY valuesChanged)
    Q_PROPERTY(QColor laneColor READ laneColor NOTIFY valuesChanged)

    qreal speedKph() const { return m_speed; }
    qreal rpm() const { return m_rpm; }
    int gear() const { return m_gear; }
    QString gearText() const;
    qreal odometerKm() const { return m_odometer; }
    qreal fuelPct() const { return m_fuel; }
    qreal coolantC() const { return m_coolant; }
    quint32 warnings() const { return m_warnings; }
    quint32 statusIcons() const { return m_statusIcons; }
    bool degraded() const { return m_degraded; }

    int laneStatus() const;
    qreal laneCurvature() const;
    qreal laneOffset() const;
    qreal laneConfidence() const;
    QColor laneColor() const;

signals:
    void valuesChanged();
    void laneFrameChanged();

private:
    static qreal ema(qreal prev, qreal value, qreal tau, qreal dt);
    static QColor colorFor(hs::LaneStatus status);
    static float samplePrevX(
        const QVarLengthArray<QVector2D, hs::kMaxLanePoints> &prev, float z, bool *ok);

    mutable QMutex m_mutex;
    hs::LaneFrame m_laneFrame;
    qint64 m_lastVehicleMs = 0;
    qint64 m_lastLaneMs = 0;
    qint64 m_lastFrameMs = 0;
    qint64 m_lastLogMs = 0;

    qreal m_speed = 0.0;
    qreal m_rpm = 900.0;
    qreal m_curvature = 0.0;
    qreal m_offset = 0.0;
    double m_odometer = 0.0;
    qreal m_fuel = 70.0;
    qreal m_coolant = 88.0;
    int m_gear = 0;
    quint32 m_warnings = 0;
    quint32 m_statusIcons = 0;
    bool m_degraded = false;
    QVarLengthArray<QVector2D, hs::kMaxLanePoints> m_prevLine[hs::kMaxLaneLines];
    hs::LaneStatus m_lastStatus = hs::LaneStatus::Detecting;
    QColor m_displayColor = colorFor(hs::LaneStatus::Detecting);
    qreal m_displayConfidence = 0.25;
};
