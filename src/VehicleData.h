#pragma once

#include <QColor>
#include <QElapsedTimer>
#include <QVarLengthArray>
#include <QVector2D>
#include <QtGlobal>

namespace hs {

constexpr int kMaxLanePoints = 96;
constexpr int kMaxLaneLines = 4;
constexpr qint64 kLaneTimeoutMs = 300;

enum class LaneStatus : int {
    Detecting = 0,
    Normal,
    Weak,
    Lost,
    Fault,
    Takeover
};

enum : quint32 {
    WarningLowFuel      = 1u << 0,
    WarningCoolantHigh  = 1u << 1,
    WarningLaneDepart   = 1u << 2,
    WarningSpeedLimit   = 1u << 3,
    WarningSensorFault  = 1u << 4,
    WarningSystemFault  = 1u << 5,
    WarningTakeover     = 1u << 6
};

enum : quint32 {
    StatusAbs       = 1u << 0,
    StatusEsp       = 1u << 1,
    StatusCruise    = 1u << 2,
    StatusLaneAssist= 1u << 3,
    StatusHeadlight = 1u << 4
};

// Raw lane polyline: (x lateral [m], z forward [m])
struct RawLaneLine {
    QVarLengthArray<QVector2D, kMaxLanePoints> points;
    bool dashed = false;
};

struct RawLaneFrame {
    qint64 timestampMs = 0;
    int statusCode = 0;       // 0 detecting, 1 normal, 2 weak, 3 lost, 4 fault, 5 takeover
    float curvature = 0.0f;   // 1/m
    float lateralOffset = 0.0f; // m
    float confidence = 0.0f;  // 0..1
    QVarLengthArray<RawLaneLine, kMaxLaneLines> lines;
};

struct RawVehicleFrame {
    qint64 timestampMs = 0;
    float speedKph = 0.0f;
    float rpm = 0.0f;
    int gear = 0;             // -1 = R, 0 = N, 1..6
    double odometerKm = 0.0;
    float fuelPct = 0.0f;
    float coolantC = 0.0f;
    quint32 warnings = 0;
    quint32 statusIcons = 0;
    RawLaneFrame lane;
};

// Validated/filtered data passed to the OpenGL layer
struct LanePoint {
    float x = 0.0f;
    float z = 0.0f;
};

struct LaneLine {
    QVarLengthArray<LanePoint, kMaxLanePoints> points;
    bool dashed = false;
};

struct LaneFrame {
    qint64 timestampMs = 0;
    LaneStatus status = LaneStatus::Detecting;
    float curvature = 0.0f;
    float lateralOffset = 0.0f;
    float confidence = 0.0f;
    QColor color;
    QVarLengthArray<LaneLine, kMaxLaneLines> lines;
};

inline qint64 steadyNowMs()
{
    static const QElapsedTimer timer = [] {
        QElapsedTimer t;
        t.start();
        return t;
    }();
    return timer.elapsed();
}

} // namespace hs
