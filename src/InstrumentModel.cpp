#include "InstrumentModel.h"

#include <QDebug>
#include <QLoggingCategory>
#include <QVector2D>
#include <algorithm>
#include <cmath>
#include <cstring>

Q_LOGGING_CATEGORY(lcInstrument, "hsmeter.instrument")

namespace {

constexpr qreal kSpeedMax = 300.0;
constexpr qreal kRpmMax = 9000.0;

bool validVehicle(const hs::RawVehicleFrame &f)
{
    return std::isfinite(f.speedKph) && std::isfinite(f.rpm)
        && std::isfinite(f.fuelPct) && std::isfinite(f.coolantC)
        && std::isfinite(f.odometerKm)
        && f.speedKph >= 0.0f && f.speedKph <= kSpeedMax
        && f.rpm >= 0.0f && f.rpm <= kRpmMax;
}

} // namespace

InstrumentModel::InstrumentModel(QObject *parent)
    : QObject(parent)
{
    QMutexLocker lock(&m_mutex);
    m_laneFrame.status = hs::LaneStatus::Detecting;
    m_laneFrame.color = colorFor(hs::LaneStatus::Detecting);
}

QString InstrumentModel::gearText() const
{
    if (m_gear < 0) return QStringLiteral("R");
    if (m_gear == 0) return QStringLiteral("N");
    return QString::number(m_gear);
}

int InstrumentModel::laneStatus() const
{
    QMutexLocker lock(&m_mutex);
    return int(m_laneFrame.status);
}

qreal InstrumentModel::laneCurvature() const
{
    QMutexLocker lock(&m_mutex);
    return m_laneFrame.curvature;
}

qreal InstrumentModel::laneOffset() const
{
    QMutexLocker lock(&m_mutex);
    return m_laneFrame.lateralOffset;
}

qreal InstrumentModel::laneConfidence() const
{
    QMutexLocker lock(&m_mutex);
    return m_laneFrame.confidence;
}

QColor InstrumentModel::laneColor() const
{
    QMutexLocker lock(&m_mutex);
    return m_laneFrame.color;
}

void InstrumentModel::copyLaneFrame(hs::LaneFrame *out) const
{
    if (!out) return;
    QMutexLocker lock(&m_mutex);
    *out = m_laneFrame;
}

qreal InstrumentModel::ema(qreal prev, qreal value, qreal tau, qreal dt)
{
    const qreal a = 1.0 - std::exp(-dt / tau);
    return prev + (value - prev) * a;
}

QColor InstrumentModel::colorFor(hs::LaneStatus status)
{
    switch (status) {
    case hs::LaneStatus::Detecting: return QColor(110, 165, 210, 150);
    case hs::LaneStatus::Normal:    return QColor(60, 230, 150, 240);
    case hs::LaneStatus::Weak:      return QColor(255, 185, 60, 190);
    case hs::LaneStatus::Lost:      return QColor(130, 145, 160, 0);
    case hs::LaneStatus::Fault:     return QColor(255, 70, 70, 220);
    case hs::LaneStatus::Takeover:  return QColor(255, 120, 50, 240);
    }
    return QColor(130, 145, 160, 0);
}

void InstrumentModel::applyRaw(const hs::RawVehicleFrame &raw)
{
    const qint64 now = hs::steadyNowMs();
    const qreal dt = m_lastFrameMs > 0 ? qMin(0.25, (now - m_lastFrameMs) / 1000.0) : 0.05;
    m_lastFrameMs = now;

    if (!validVehicle(raw)) {
        m_warnings |= hs::WarningSensorFault;
        m_degraded = true;
        qCWarning(lcInstrument) << "[Instrument][WARN] reason=invalid_vehicle_frame"
                                << "speed=" << raw.speedKph << "rpm=" << raw.rpm;
        emit valuesChanged();
        return;
    }

    m_warnings &= ~hs::WarningSensorFault;
    m_degraded = (now - m_lastVehicleMs > 500);
    m_lastVehicleMs = raw.timestampMs > 0 ? raw.timestampMs : now;

    m_speed = ema(m_speed, qBound(0.0, qreal(raw.speedKph), kSpeedMax), 0.08, dt);
    m_rpm = ema(m_rpm, qBound(0.0, qreal(raw.rpm), kRpmMax), 0.12, dt);
    m_odometer = raw.odometerKm;
    m_fuel = qBound(0.0, qreal(raw.fuelPct), 100.0);
    m_coolant = qBound(-20.0, qreal(raw.coolantC), 130.0);
    m_gear = qBound(-1, raw.gear, 6);

    quint32 warnings = raw.warnings;
    if (m_fuel < 15.0) warnings |= hs::WarningLowFuel;
    if (m_coolant > 105.0) warnings |= hs::WarningCoolantHigh;
    m_warnings = warnings;
    m_statusIcons = raw.statusIcons;

    // ---- Lane validation, timeout downgrade and status judgement ----
    const hs::RawLaneFrame &rl = raw.lane;
    const bool sampleFresh = rl.timestampMs > 0
        && (now - rl.timestampMs) <= hs::kLaneTimeoutMs;
    const bool streamAlive = (now - m_lastLaneMs) <= hs::kLaneTimeoutMs;
    const bool laneFresh = sampleFresh && streamAlive;
    if (sampleFresh) m_lastLaneMs = now;

    hs::LaneStatus status = hs::LaneStatus::Lost;
    if (!laneFresh) {
        status = hs::LaneStatus::Lost;
    } else if (rl.statusCode == 4) {
        status = hs::LaneStatus::Fault;
    } else if (rl.statusCode == 5) {
        status = hs::LaneStatus::Takeover;
    } else if (rl.statusCode == 0) {
        status = hs::LaneStatus::Detecting;
    } else {
        const float conf = std::isfinite(rl.confidence) ? qBound(0.0f, rl.confidence, 1.0f) : 0.0f;
        int validLines = 0;
        for (const auto &line : rl.lines) {
            if (line.points.size() >= 4) ++validLines;
        }
        if (conf < 0.25f || validLines < 2) status = hs::LaneStatus::Lost;
        else if (conf < 0.65f) status = hs::LaneStatus::Weak;
        else status = hs::LaneStatus::Normal;
    }

    hs::LaneFrame lf;
    lf.timestampMs = now;
    lf.status = status;
    lf.color = colorFor(status);

    const bool drawable = status == hs::LaneStatus::Normal || status == hs::LaneStatus::Weak
        || status == hs::LaneStatus::Takeover || status == hs::LaneStatus::Detecting;

    if (drawable) {
        for (int li = 0; li < rl.lines.size() && li < hs::kMaxLaneLines; ++li) {
            hs::LaneLine out;
            out.dashed = rl.lines[li].dashed;
            float lastZ = -1.0f;
            for (int pi = 0; pi < rl.lines[li].points.size() && pi < hs::kMaxLanePoints; ++pi) {
                const QVector2D p = rl.lines[li].points[pi];
                // Outlier rejection: NaN/Inf, out-of-range, non-monotonic z, absurd lateral x
                if (!std::isfinite(p.x()) || !std::isfinite(p.y())) continue;
                if (p.y() < 1.0f || p.y() > 100.0f || p.y() <= lastZ || std::abs(p.x()) > 8.0f) continue;
                lastZ = p.y();
                float x = p.x();
                if (m_prevValid[li][pi]) {
                    x = float(0.65 * m_prevX[li][pi] + 0.35 * x); // temporal smoothing
                }
                m_prevX[li][pi] = x;
                m_prevValid[li][pi] = true;
                out.points.append({x, p.y()});
            }
            if (out.points.size() >= 2) lf.lines.append(out);
        }
    } else {
        std::memset(m_prevValid, 0, sizeof(m_prevValid));
    }

    const float c = std::isfinite(rl.curvature) ? qBound(-0.02f, rl.curvature, 0.02f) : 0.0f;
    const float d = std::isfinite(rl.lateralOffset) ? qBound(-3.0f, rl.lateralOffset, 3.0f) : 0.0f;
    const bool curveValid = status != hs::LaneStatus::Lost && status != hs::LaneStatus::Fault;
    lf.curvature = curveValid ? float(ema(m_curvature, c, 0.15, dt)) : 0.0f;
    lf.lateralOffset = curveValid ? float(ema(m_offset, d, 0.15, dt)) : 0.0f;
    lf.confidence = curveValid && std::isfinite(rl.confidence)
        ? qBound(0.0f, rl.confidence, 1.0f) : 0.0f;
    m_curvature = lf.curvature;
    m_offset = lf.lateralOffset;

    m_warnings &= ~(hs::WarningSystemFault | hs::WarningTakeover);
    if (status == hs::LaneStatus::Fault) m_warnings |= hs::WarningSystemFault;
    if (status == hs::LaneStatus::Takeover) m_warnings |= hs::WarningTakeover;

    {
        QMutexLocker lock(&m_mutex);
        m_laneFrame = lf;
    }

    if (now - m_lastLogMs >= 500) {
        m_lastLogMs = now;
        qCInfo(lcInstrument) << "[Instrument][INFO] speed=" << qRound(m_speed)
                             << "rpm=" << qRound(m_rpm) << "gear=" << m_gear
                             << "laneStatus=" << int(status)
                             << "confidence=" << qRound(lf.confidence * 100);
    }

    emit valuesChanged();
    emit laneFrameChanged();
}
