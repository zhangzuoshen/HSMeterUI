import QtQuick

Item {
    id: root
    property real value: 0
    property real maxValue: 240
    property string unit: ""
    property string title: ""
    property color accent: "#35E08A"
    property color fg: "#E8F1FA"
    property color muted: "#798EA6"
    property color track: "#24344A"

    onValueChanged: canvas.requestPaint()
    onWidthChanged: canvas.requestPaint()
    onHeightChanged: canvas.requestPaint()
    onAccentChanged: canvas.requestPaint()
    onTrackChanged: canvas.requestPaint()
    onFgChanged: canvas.requestPaint()
    onMutedChanged: canvas.requestPaint()

    Canvas {
        id: canvas
        anchors.fill: parent
        antialiasing: true
        onPaint: {
            const ctx = getContext("2d");
            ctx.reset();
            const cx = width / 2;
            const cy = height / 2;
            const r = Math.min(width, height) * 0.43;
            const a0 = 135 * Math.PI / 180;
            const a1 = 405 * Math.PI / 180;
            const span = a1 - a0;

            ctx.lineCap = "Round";
            ctx.beginPath();
            ctx.arc(cx, cy, r, a0, a1);
            ctx.lineWidth = Math.max(4, r * 0.10);
            ctx.strokeStyle = root.track;
            ctx.stroke();

            const frac = Math.max(0, Math.min(1, root.value / root.maxValue));
            if (frac > 0.001) {
                ctx.beginPath();
                ctx.arc(cx, cy, r, a0, a0 + span * frac);
                ctx.strokeStyle = root.accent;
                ctx.stroke();
            }

            const majors = 12, minors = 4;
            for (let i = 0; i <= majors * minors; ++i) {
                const a = a0 + span * i / (majors * minors);
                const major = (i % minors) === 0;
                const rIn = r * (major ? 0.75 : 0.83);
                const rOut = r * 0.90;
                ctx.beginPath();
                ctx.moveTo(cx + Math.cos(a) * rIn, cy + Math.sin(a) * rIn);
                ctx.lineTo(cx + Math.cos(a) * rOut, cy + Math.sin(a) * rOut);
                ctx.lineWidth = major ? 2 : 1;
                ctx.strokeStyle = major ? root.fg : root.muted;
                ctx.stroke();
            }
        }
    }

    Column {
        anchors.centerIn: parent
        spacing: 1
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: Math.round(root.value)
            color: root.fg
            font.pixelSize: Math.max(16, Math.min(root.width, root.height) * 0.17)
            font.bold: true
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.unit
            color: root.muted
            font.pixelSize: Math.max(9, Math.min(root.width, root.height) * 0.065)
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.title
            color: root.muted
            font.pixelSize: Math.max(9, Math.min(root.width, root.height) * 0.06)
        }
    }
}
