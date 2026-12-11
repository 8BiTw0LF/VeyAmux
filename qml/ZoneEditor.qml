import QtQuick

// Protected areas for frame generation (up to 4 rectangles on the picture): drag to draw one, ✕ removes it. Generated
// frames show the real frame there, so a HUD, a minimap or subtitles never warp or ghost. Mouse or touch; B, Esc or
// Done closes.
Item {
    id: ed
    property var tr: function (k) { return k }
    property real aspect: 16 / 9
    signal done()
    property var zones: []
    function load() { zones = player.hudZones.map(function (z) { return z.slice() }) }
    function save() { player.hudZones = zones }
    function add(z) { if (zones.length >= 4) return; var a = zones.slice(); a.push(z); zones = a; save() }
    function removeAt(i) { var a = zones.slice(); a.splice(i, 1); zones = a; save() }
    onVisibleChanged: if (visible) { load(); forceActiveFocus() }
    Keys.onPressed: (e) => { if (e.key === Qt.Key_Escape || e.key === Qt.Key_Return || e.key === Qt.Key_Enter) { ed.done(); e.accepted = true } }

    // where the picture lies (as VeyAmux fits it)
    readonly property real pw: Math.min(width, height * aspect)
    readonly property real ph: pw / aspect
    Item {
        id: pic
        x: (ed.width - ed.pw) / 2; y: (ed.height - ed.ph) / 2; width: ed.pw; height: ed.ph
        Rectangle { anchors.fill: parent; color: "transparent"; border.color: Theme.accentLine; border.width: 2 }
        MouseArea {
            id: draw
            anchors.fill: parent
            enabled: ed.zones.length < 4
            cursorShape: Qt.CrossCursor
            property real sx: 0
            property real sy: 0
            onPressed: (m) => { sx = m.x; sy = m.y; rubber.visible = true; upd(m) }
            onPositionChanged: (m) => upd(m)
            function upd(m) {
                const cx = Math.max(0, Math.min(width, m.x)), cy = Math.max(0, Math.min(height, m.y))
                rubber.x = Math.min(sx, cx); rubber.y = Math.min(sy, cy)
                rubber.width = Math.abs(cx - sx); rubber.height = Math.abs(cy - sy)
            }
            onReleased: {
                rubber.visible = false
                if (rubber.width > width * 0.02 && rubber.height > height * 0.02)
                    ed.add([rubber.x / width, rubber.y / height, rubber.width / width, rubber.height / height])
            }
        }
        Rectangle { id: rubber; visible: false; color: Qt.rgba(1, 1, 1, 0.12); border.color: Theme.accent; border.width: 2 }
        Repeater {
            model: ed.zones
            delegate: Rectangle {
                required property var modelData
                required property int index
                x: modelData[0] * pic.width; y: modelData[1] * pic.height
                width: modelData[2] * pic.width; height: modelData[3] * pic.height
                color: Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.22); border.color: Theme.accent; border.width: 2
                Rectangle {
                    anchors { right: parent.right; top: parent.top; margins: 4 }
                    width: 34; height: 34; radius: 17; color: xMa.containsMouse ? Theme.accentHover : Theme.accent
                    Text { anchors.centerIn: parent; text: "✕"; color: Theme.accentInk; font.pixelSize: 17; font.bold: true }
                    MouseArea { id: xMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: ed.removeAt(index) }
                }
            }
        }
    }

    // the bar on top: what to do, quick areas, clear, done
    Rectangle {
        anchors { top: parent.top; horizontalCenter: parent.horizontalCenter; topMargin: 16 }
        width: Math.min(parent.width - 32, barCol.implicitWidth + 32); height: barCol.implicitHeight + 24
        radius: 14 * Theme.round; color: Theme.panel; border.color: Theme.border
        Column {
            id: barCol
            anchors.centerIn: parent; spacing: 10
            Text { font.family: Theme.font; anchors.horizontalCenter: parent.horizontalCenter; text: tr("zonesTitle") + "  (" + ed.zones.length + " / 4)"
                color: Theme.heading; font.pixelSize: 18; font.weight: Font.Bold }
            Text { font.family: Theme.font; width: Math.min(640, ed.width - 64); wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter
                text: tr("zonesEditHint"); color: Theme.muted; font.pixelSize: 14 }
            Flow {
                width: Math.min(640, ed.width - 64); spacing: 8
                Repeater {
                    // quick areas: subtitles / a bottom HUD, and the four corners (minimaps, health bars)
                    model: [{ k: "zoneBottom", z: [0, 0.8, 1, 0.2] }, { k: "zoneTL", z: [0, 0, 0.25, 0.25] }, { k: "zoneTR", z: [0.75, 0, 0.25, 0.25] },
                            { k: "zoneBL", z: [0, 0.75, 0.25, 0.25] }, { k: "zoneBR", z: [0.75, 0.75, 0.25, 0.25] }]
                    delegate: Rectangle {
                        required property var modelData
                        width: qT.implicitWidth + 22; height: 34; radius: 10 * Theme.round
                        opacity: ed.zones.length < 4 ? 1 : 0.4
                        color: qMa.containsMouse ? Theme.surfaceHover : Theme.surface; border.color: Theme.border
                        Text { id: qT; anchors.centerIn: parent; font.family: Theme.font; text: "+ " + tr(modelData.k); color: Theme.text; font.pixelSize: 14 }
                        MouseArea { id: qMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: ed.add(modelData.z.slice()) }
                    }
                }
                Rectangle {
                    visible: ed.zones.length > 0
                    width: cT.implicitWidth + 22; height: 34; radius: 10 * Theme.round
                    color: cMa.containsMouse ? Theme.surfaceHover : Theme.surface; border.color: Theme.border
                    Text { id: cT; anchors.centerIn: parent; font.family: Theme.font; text: tr("zonesClear"); color: Theme.warn; font.pixelSize: 14 }
                    MouseArea { id: cMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: { ed.zones = []; ed.save() } }
                }
                Rectangle {
                    width: dT.implicitWidth + 28; height: 34; radius: 10 * Theme.round
                    color: dMa.containsMouse ? Theme.accentHover : Theme.accent
                    Text { id: dT; anchors.centerIn: parent; font.family: Theme.font; text: tr("zonesDone"); color: Theme.accentInk; font.pixelSize: 14; font.weight: Font.DemiBold }
                    MouseArea { id: dMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: ed.done() }
                }
            }
        }
    }
}
