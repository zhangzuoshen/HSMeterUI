import QtQuick
import HSMeterUI

Item {
    id: root
    property InstrumentModel model
    property QtObject colors
    property bool night: true
    property real s: 1

    readonly property var statusNames: [
        qsTr("Detecting"), qsTr("Lane Keep Normal"), qsTr("Weak Detection"),
        qsTr("Lane Lost"), qsTr("System Fault"), qsTr("Take Over Now")
    ]

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: root.night ? "#0A1522" : "#D8E3EE" }
            GradientStop { position: 1; color: root.night ? "#162638" : "#B7C8D9" }
        }
    }

    Rectangle {
        anchors { left: parent.left; right: parent.right; top: parent.top; topMargin: parent.height * 0.08 }
        height: 1
        color: root.colors ? root.colors.line : "transparent"
    }

    LaneLineItem {
        id: lanes
        anchors.fill: parent
        clip: true
        model: root.model
    }

    // Ego vehicle marker
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: parent.height * 0.72
        width: 22 * root.s
        height: 38 * root.s
        radius: 5 * root.s
        color: root.colors ? root.colors.accent : "#35E08A"
        Rectangle {
            anchors { horizontalCenter: parent.horizontalCenter; top: parent.top; topMargin: 4 * root.s }
            width: 12 * root.s
            height: 9 * root.s
            radius: 2 * root.s
            color: root.night ? "#0A1522" : "#FFFFFF"
        }
    }

    Rectangle {
        anchors { top: parent.top; left: parent.left; right: parent.right; margins: 6 * root.s }
        height: 30 * root.s
        radius: 4 * root.s
        color: root.model ? root.model.laneColor : "transparent"
        opacity: 0.22
    }

    Text {
        anchors { top: parent.top; left: parent.left; right: parent.right; topMargin: 12 * root.s }
        horizontalAlignment: Text.AlignHCenter
        text: root.model ? root.statusNames[root.model.laneStatus] : ""
        color: root.colors ? root.colors.fg : "#FFFFFF"
        font.pixelSize: Math.max(11, 15 * root.s)
        font.bold: true
    }

    Row {
        anchors { left: parent.left; bottom: parent.bottom; margins: 8 * root.s }
        spacing: 14 * root.s
        Text {
            text: qsTr("Curvature") + ": " + (root.model ? root.model.laneCurvature.toFixed(4) : "0.0000")
            color: root.colors ? root.colors.fg : "#FFFFFF"
            font.pixelSize: Math.max(9, 11 * root.s)
        }
        Text {
            text: qsTr("Offset") + ": " + (root.model ? root.model.laneOffset.toFixed(2) + " m" : "0.00 m")
            color: root.colors ? root.colors.fg : "#FFFFFF"
            font.pixelSize: Math.max(9, 11 * root.s)
        }
        Text {
            text: qsTr("Confidence") + ": " + (root.model ? Math.round(root.model.laneConfidence * 100) + "%" : "0%")
            color: root.colors ? root.colors.fg : "#FFFFFF"
            font.pixelSize: Math.max(9, 11 * root.s)
        }
    }
}
