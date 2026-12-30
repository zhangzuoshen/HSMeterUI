import QtQuick
import QtQuick.Controls
import HSMeterUI

Window {
    id: win
    visible: true
    width: 1280
    height: 480
    minimumWidth: 640
    minimumHeight: 300
    title: qsTr("HSMeter Vehicle Cluster")
    color: theme.bg

    property bool night: (typeof initialNight !== "undefined") ? initialNight : true
    property real s: Math.min(width / 1280, height / 480)
    property string timeText: Qt.formatTime(new Date(), "HH:mm")
    property string localeName: (typeof initialLocale !== "undefined" && initialLocale === "zh_CN") ? "zh_CN" : "en_US"
    signal languageChanged(string locale)

    function toggleLanguage() {
        localeName = (localeName === "zh_CN") ? "en_US" : "zh_CN";
        languageChanged(localeName);
    }

    QtObject {
        id: theme
        property color bg: win.night ? "#0B1018" : "#E8EDF2"
        property color panel: win.night ? "#121B28" : "#FFFFFF"
        property color fg: win.night ? "#E8F1FA" : "#132030"
        property color muted: win.night ? "#798EA6" : "#5A6B7C"
        property color accent: win.night ? "#35E08A" : "#0E8A50"
        property color line: win.night ? "#24344A" : "#C9D4DF"
    }

    InstrumentModel { id: instrument }
    Simulator { id: sim; model: instrument; running: true; scenario: 0 }

    Timer {
        interval: 1000
        running: true
        repeat: true
        onTriggered: timeText = Qt.formatTime(new Date(), "HH:mm")
    }

    Shortcut { sequence: "Esc"; onActivated: win.close() }

    Item {
        id: rootItem
        anchors.fill: parent
        focus: true

        Keys.onPressed: function (event) {
            if (event.key === Qt.Key_N) win.night = !win.night;
            else if (event.key === Qt.Key_L) win.toggleLanguage();
            else if (event.key >= Qt.Key_1 && event.key <= Qt.Key_6) sim.scenario = event.key - Qt.Key_1;
            else return;
            event.accepted = true;
        }

        // ---------------- Top status bar ----------------
        Rectangle {
            id: topBar
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 10 * win.s }
            height: 38 * win.s
            color: theme.panel
            radius: 6 * win.s

            Row {
                anchors { left: parent.left; verticalCenter: parent.verticalCenter; leftMargin: 10 * win.s }
                spacing: 6 * win.s
                Repeater {
                    model: [
                        { bit: 1,  label: qsTr("LOW FUEL"),  color: "#FF5A5F" },
                        { bit: 2,  label: qsTr("HIGH TEMP"), color: "#FF5A5F" },
                        { bit: 4,  label: qsTr("LDW"),       color: "#FFB020" },
                        { bit: 8,  label: qsTr("LIMIT"),     color: "#FFB020" },
                        { bit: 16, label: qsTr("FAULT"),     color: "#FF3B30" },
                        { bit: 64, label: qsTr("TAKEOVER"),  color: "#FF6B35" }
                    ]
                    Rectangle {
                        visible: (instrument.warnings & modelData.bit) !== 0
                        width: 56 * win.s
                        height: 22 * win.s
                        radius: 3 * win.s
                        color: modelData.color
                        Text {
                            anchors.centerIn: parent
                            text: modelData.label
                            color: "#FFFFFF"
                            font.pixelSize: Math.max(8, 9 * win.s)
                            font.bold: true
                        }
                    }
                }
                Repeater {
                    model: [
                        { bit: 1,  label: "ABS" },
                        { bit: 2,  label: "ESP" },
                        { bit: 4,  label: "CRUISE" },
                        { bit: 8,  label: "LANE" },
                        { bit: 16, label: "LIGHT" }
                    ]
                    Rectangle {
                        visible: (instrument.statusIcons & modelData.bit) !== 0
                        width: 46 * win.s
                        height: 22 * win.s
                        radius: 3 * win.s
                        color: "transparent"
                        border { color: theme.line; width: 1 }
                        Text {
                            anchors.centerIn: parent
                            text: modelData.label
                            color: theme.muted
                            font.pixelSize: Math.max(8, 9 * win.s)
                        }
                    }
                }
            }

            Row {
                anchors { right: parent.right; verticalCenter: parent.verticalCenter; rightMargin: 10 * win.s }
                spacing: 10 * win.s
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: win.timeText + (instrument.degraded ? "  !" : "")
                    color: theme.fg
                    font.pixelSize: Math.max(12, 16 * win.s)
                    font.bold: true
                }
                Button {
                    text: win.night ? qsTr("Day") : qsTr("Night")
                    onClicked: win.night = !win.night
                    background: Rectangle { color: theme.line; radius: 3 * win.s }
                    contentItem: Text {
                        text: parent.text
                        color: theme.fg
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        font.pixelSize: Math.max(9, 10 * win.s)
                    }
                }
                Button {
                    text: win.localeName === "zh_CN" ? "中文" : "EN"
                    onClicked: win.toggleLanguage()
                    background: Rectangle { color: theme.line; radius: 3 * win.s }
                    contentItem: Text {
                        text: parent.text
                        color: theme.fg
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        font.pixelSize: Math.max(9, 10 * win.s)
                    }
                }
            }
        }

        // ---------------- Main content ----------------
        Item {
            anchors {
                left: parent.left; right: parent.right
                top: topBar.bottom; bottom: parent.bottom
                margins: 10 * win.s
                topMargin: 4 * win.s
            }

            Row {
                anchors.fill: parent
                spacing: 10 * win.s

                // Left: speed + gear + odometer
                Rectangle {
                    width: parent.width * 0.28
                    height: parent.height
                    color: theme.panel
                    radius: 8 * win.s
                    Gauge {
                        id: speedGauge
                        anchors { horizontalCenter: parent.horizontalCenter; top: parent.top; topMargin: 6 * win.s }
                        width: Math.min(parent.width * 0.92, parent.height * 0.80)
                        height: width
                        value: instrument.speedKph
                        maxValue: 240
                        title: qsTr("SPEED")
                        unit: "km/h"
                        accent: theme.accent
                        fg: theme.fg; muted: theme.muted; track: theme.line
                    }
                    Row {
                        anchors { bottom: parent.bottom; horizontalCenter: parent.horizontalCenter; bottomMargin: 10 * win.s }
                        spacing: 16 * win.s
                        Text {
                            text: qsTr("GEAR") + " " + instrument.gearText
                            color: theme.accent
                            font.pixelSize: Math.max(12, 16 * win.s)
                            font.bold: true
                        }
                        Text {
                            text: qsTr("ODO") + " " + instrument.odometerKm.toFixed(1) + " km"
                            color: theme.fg
                            font.pixelSize: Math.max(10, 13 * win.s)
                        }
                    }
                }

                // Center: lane assist OpenGL view + scenario buttons
                Rectangle {
                    width: parent.width * 0.40
                    height: parent.height
                    color: theme.panel
                    radius: 8 * win.s

                    LaneAssistView {
                        id: laneView
                        anchors {
                            left: parent.left; right: parent.right; top: parent.top
                            bottom: scenarioRow.top
                            margins: 4 * win.s
                        }
                        model: instrument
                        colors: theme
                        night: win.night
                        s: win.s
                    }

                    Row {
                        id: scenarioRow
                        anchors { bottom: parent.bottom; horizontalCenter: parent.horizontalCenter; bottomMargin: 4 * win.s }
                        height: 24 * win.s
                        spacing: 3 * win.s
                        Repeater {
                            model: [
                                qsTr("Normal"), qsTr("Weak"), qsTr("Lost"),
                                qsTr("Fault"), qsTr("Takeover"), qsTr("Detecting")
                            ]
                            Button {
                                id: btn
                                text: modelData
                                onClicked: sim.scenario = index
                                background: Rectangle {
                                    color: sim.scenario === index ? theme.accent : theme.line
                                    radius: 3 * win.s
                                }
                                contentItem: Text {
                                    text: btn.text
                                    color: sim.scenario === index ? "#FFFFFF" : theme.fg
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                    font.pixelSize: Math.max(8, 9 * win.s)
                                }
                            }
                        }
                    }
                }

                // Right: rpm + fuel + coolant
                Rectangle {
                    width: parent.width * 0.28
                    height: parent.height
                    color: theme.panel
                    radius: 8 * win.s
                    Gauge {
                        id: rpmGauge
                        anchors { horizontalCenter: parent.horizontalCenter; top: parent.top; topMargin: 6 * win.s }
                        width: Math.min(parent.width * 0.92, parent.height * 0.70)
                        height: width
                        value: instrument.rpm
                        maxValue: 8000
                        title: qsTr("RPM")
                        unit: "r/min"
                        accent: theme.accent
                        fg: theme.fg; muted: theme.muted; track: theme.line
                    }
                    Column {
                        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 10 * win.s }
                        spacing: 5 * win.s
                        Row {
                            width: parent.width
                            spacing: 6 * win.s
                            Text { width: 60 * win.s; text: qsTr("FUEL"); color: theme.muted; font.pixelSize: Math.max(9, 10 * win.s) }
                            Rectangle {
                                width: parent.width - 120 * win.s
                                height: 8 * win.s
                                radius: 4 * win.s
                                color: theme.line
                                Rectangle {
                                    width: parent.width * Math.max(0, Math.min(1, instrument.fuelPct / 100))
                                    height: parent.height
                                    radius: 4 * win.s
                                    color: instrument.fuelPct < 15 ? "#FF5A5F" : "#FFB020"
                                }
                            }
                            Text { width: 46 * win.s; text: Math.round(instrument.fuelPct) + "%"; color: theme.fg; font.pixelSize: Math.max(9, 10 * win.s) }
                        }
                        Row {
                            width: parent.width
                            spacing: 6 * win.s
                            Text { width: 60 * win.s; text: qsTr("COOLANT"); color: theme.muted; font.pixelSize: Math.max(9, 10 * win.s) }
                            Rectangle {
                                width: parent.width - 120 * win.s
                                height: 8 * win.s
                                radius: 4 * win.s
                                color: theme.line
                                Rectangle {
                                    width: parent.width * Math.max(0, Math.min(1, instrument.coolantC / 130))
                                    height: parent.height
                                    radius: 4 * win.s
                                    color: instrument.coolantC > 105 ? "#FF5A5F" : "#FF6B4A"
                                }
                            }
                            Text { width: 46 * win.s; text: Math.round(instrument.coolantC) + "°C"; color: theme.fg; font.pixelSize: Math.max(9, 10 * win.s) }
                        }
                    }
                }
            }
        }
    }
}
