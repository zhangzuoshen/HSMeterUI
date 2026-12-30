#include "Simulator.h"

#include <QDebug>
#include <QLoggingCategory>
#include <algorithm>
#include <cmath>

Q_LOGGING_CATEGORY(lcSimulator, "hsmeter.simulator")

Simulator::Simulator(QObject *parent)
    : QObject(parent)
{
    m_timer.setInterval(50); // 20 Hz
    connect(&m_timer, &QTimer::timeout, this, &Simulator::tick);
}

void Simulator::setModel(InstrumentModel *model)
{
    if (m_model == model) return;
    m_model = model;
    emit modelChanged();
}

void Simulator::setRunning(bool running)
{
    if (m_running == running) return;
    m_running = running;
    if (running) {
        m_lastTickMs = 0;
        m_timer.start();
    } else {
        m_timer.stop();
    }
    emit runningChanged();
}

void Simulator::setScenario(int scenario)
{
    scenario = qBound(0, scenario, 5);
    if (m_scenario == scenario) return;
    m_scenario = scenario;
    qCInfo(lcSimulator) << "[Simulator][INFO] scenario=" << scenario;
    emit scenarioChanged();
}

void Simulator::tick()
{
    if (!m_model) return;
    const qint64 now = hs::steadyNowMs();
    const double dt = m_lastTickMs > 0 ? std::min(0.25, (now - m_lastTickMs) / 1000.0) : 0.05;
    m_lastTickMs = now;
    m_phase += dt;

    hs::RawVehicleFrame f;
    f.timestampMs = now;

    const double targetSpeed = 72.0 + 40.0 * std::sin(m_phase * 0.22);
    m_speed += (targetSpeed - m_speed) * std::min(1.0, dt * 0.8);
    f.speedKph = float(m_speed);
    f.gear = m_speed < 2.0 ? 0 : qBound(1, int(m_speed / 22.0) + 1, 6);
    f.rpm = float(900.0 + f.gear * 180.0 + m_speed * 11.0 + 60.0 * std::sin(m_phase * 3.0));
    m_odometer += m_speed * dt / 3600.0;
    f.odometerKm = m_odometer;
    f.fuelPct = float(68.0 - (m_odometer - 12345.6) * 0.02);
    f.coolantC = float(88.0 + 3.0 * std::sin(m_phase * 0.1));
    f.statusIcons = hs::StatusAbs | hs::StatusEsp | hs::StatusCruise | hs::StatusLaneAssist;
    if (std::sin(m_phase * 0.4) > 0.0) f.statusIcons |= hs::StatusHeadlight;

    // ---- Lane geometry from an analytic road model: x(z) = d + 0.5 * c * z^2 ----
    hs::RawLaneFrame &lane = f.lane;
    lane.timestampMs = now;
    lane.statusCode = 1;
    lane.curvature = float(0.0018 * std::sin(m_phase * 0.35)); // 1/m
    lane.lateralOffset = float(0.22 * std::sin(m_phase * 0.5));
    lane.confidence = float(0.93 + 0.04 * std::sin(m_phase * 0.7));

    switch (m_scenario) {
    case 1: // weak recognition + single outlier point
        lane.statusCode = 2;
        lane.confidence = 0.45f;
        break;
    case 2: // lost: stale timestamp forces timeout downgrade in model
        lane.statusCode = 3;
        lane.timestampMs = 0;
        lane.confidence = 0.0f;
        break;
    case 3: // camera/radar fault
        lane.statusCode = 4;
        lane.confidence = 0.0f;
        break;
    case 4: // takeover request
        lane.statusCode = 5;
        lane.lateralOffset = 1.7f;
        lane.confidence = 0.80f;
        f.warnings |= hs::WarningLaneDepart;
        break;
    case 5: // detecting
        lane.statusCode = 0;
        lane.confidence = 0.20f;
        break;
    default:
        break;
    }

    if (m_scenario == 2 || m_scenario == 3) {
        m_model->applyRaw(f);
        return;
    }

    const float laneWidth = 3.5f;
    const float offsets[hs::kMaxLaneLines] = {
        -1.5f * laneWidth, -0.5f * laneWidth, 0.5f * laneWidth, 1.5f * laneWidth
    };
    const bool dashed[hs::kMaxLaneLines] = { true, false, false, true };
    const int pointCount = (m_scenario == 5) ? 40 : hs::kMaxLanePoints;

    for (int li = 0; li < hs::kMaxLaneLines; ++li) {
        hs::RawLaneLine line;
        line.dashed = dashed[li];
        for (int pi = 0; pi < pointCount; ++pi) {
            // Quadratic spacing: dense near the camera, ~1-2 px screen-space per segment
            const float u = float(pi) / float(pointCount - 1);
            const float z = 2.0f + 81.0f * u * u;
            float x = lane.lateralOffset + 0.5f * lane.curvature * z * z + offsets[li];
            if (m_scenario == 1 && li == 0 && pi == 20) x += 3.0f; // outlier, filtered by model
            line.points.append(QVector2D(x, z));
        }
        lane.lines.append(line);
    }

    m_model->applyRaw(f);
}
