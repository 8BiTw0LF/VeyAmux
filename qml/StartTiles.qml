import QtQuick

// The start screen's sources (capture card, Remote Play, games, media), laid out the way each theme would have it:
//   vice    - neon signs of dark glass, each in its own colour
//   code    - a terminal with a numbered list
//   inferno - tall banners that glow from below
//   retro   - a row of cartridges
// Every entry is one MouseArea, so the pointer and the controller's navigation (which goes by position) work the same.
Item {
    id: root
    property var model: []                 // [{ icon, title, sub, act }], title and sub are Strings.js keys
    property var tr: function (k) { return k }
    property real k: 1
    property real room: 1000               // the width there is
    property bool moving: false            // the background moves: the terminal's cursor may blink
    signal picked(int act)

    readonly property string theme: Theme.name
    readonly property int count: Math.max(1, model.length)
    width: view.item ? view.item.width : 0
    height: view.item ? view.item.height : 0

    // a white line icon in any colour (with Qt's software renderer it stays white: no shaders there)
    component Glyph: Image {
        id: glyph
        property color tint: "#ffffff"
        property real size: 40
        width: size; height: size; sourceSize: Qt.size(96, 96)
        layer.enabled: GraphicsInfo.api !== GraphicsInfo.Software
        layer.effect: ShaderEffect { property color tint: glyph.tint; fragmentShader: "qrc:/shaders/tint.frag.qsb" }
    }
    component Hit: MouseArea { anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor }

    Loader {
        id: view
        sourceComponent: root.theme === "code" ? terminal : root.theme === "inferno" ? banners : root.theme === "retro" ? cartridges : signs
    }

    // ---- Vice
    Component {
        id: signs
        Row {
            readonly property var neon: ["#ff4f9a", "#3fe0d0", "#ffa94d", "#b98cff"]
            spacing: 20 * root.k
            Repeater {
                model: root.model
                delegate: Item {
                    id: sign
                    required property var modelData
                    required property int index
                    readonly property color tube: neon[index % neon.length]
                    readonly property bool lit: signMa.containsMouse
                    width: Math.min(258 * root.k, (root.room - (root.count - 1) * 20 * root.k) / root.count); height: 196 * root.k
                    // the light around the tube: a few faint outlines, wider and fainter
                    Repeater {
                        model: 4
                        Rectangle { anchors { fill: parent; margins: -(index + 1) * 2.5 * root.k }
                            radius: 18 * root.k + (index + 1) * 2.5 * root.k; color: "transparent"
                            border.width: 2.5 * root.k; border.color: sign.tube; opacity: (sign.lit ? 0.34 : 0.17) / (index + 1) }
                    }
                    Rectangle {
                        anchors.fill: parent; radius: 18 * root.k
                        color: "#d90d0716"; border.width: 2 * root.k; border.color: sign.tube
                        Rectangle { anchors { fill: parent; margins: 2 * root.k } radius: 16 * root.k; color: sign.tube; opacity: sign.lit ? 0.2 : 0.07
                            Behavior on opacity { NumberAnimation { duration: 140 } } }
                    }
                    Column {
                        anchors { left: parent.left; right: parent.right; margins: 18 * root.k; verticalCenter: parent.verticalCenter }
                        spacing: 9 * root.k
                        Glyph { source: modelData.icon; size: 52 * root.k; tint: sign.tube; anchors.horizontalCenter: parent.horizontalCenter }
                        Text { width: parent.width; horizontalAlignment: Text.AlignHCenter; elide: Text.ElideRight; text: root.tr(modelData.title)
                            font.family: Theme.font; font.pixelSize: 21 * root.k; font.weight: Font.Bold; color: "#ffffff" }
                        Text { width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight
                            text: root.tr(modelData.sub); font.family: Theme.font; font.pixelSize: 14 * root.k; color: "#e0d3f5" }
                    }
                    Hit { id: signMa; objectName: index === 0 ? "padFirst" : ""; onClicked: root.picked(modelData.act) }
                }
            }
        }
    }

    // ---- Code
    Component {
        id: terminal
        Rectangle {
            width: Math.min(860 * root.k, root.room); height: termCol.height + 2
            color: "#ec020a04"; border.width: 1; border.color: Theme.accentLine; radius: 6 * root.k
            Column {
                id: termCol
                x: 1; y: 1; width: parent.width - 2
                Rectangle {   // the title bar
                    width: parent.width; height: 34 * root.k; color: "#0b2a13"; radius: 5 * root.k
                    Row { x: 14 * root.k; anchors.verticalCenter: parent.verticalCenter; spacing: 7 * root.k
                        Repeater { model: 3; Rectangle { width: 9 * root.k; height: width; radius: width / 2; color: index === 0 ? Theme.accent : "transparent"; border.width: 1; border.color: Theme.accent2 } } }
                    Text { anchors.centerIn: parent; text: "veyamux"; font.family: Theme.font; font.pixelSize: 13 * root.k; color: Theme.label }
                }
                Item {   // the question, with the cursor
                    width: parent.width; height: 58 * root.k
                    Row { x: 22 * root.k; anchors.verticalCenter: parent.verticalCenter; spacing: 10 * root.k
                        Text { text: "$"; font.family: Theme.font; font.pixelSize: 24 * root.k; font.weight: Font.Bold; color: Theme.accent }
                        Text { text: root.tr("startHeadline"); font.family: Theme.font; font.pixelSize: 24 * root.k; font.weight: Font.Bold; color: Theme.heading }
                        Rectangle { id: cur; width: 13 * root.k; height: 26 * root.k; anchors.verticalCenter: parent.verticalCenter; color: Theme.accent
                            Timer { interval: 530; repeat: true; running: root.moving; onTriggered: cur.opacity = cur.opacity > 0 ? 0 : 1; onRunningChanged: cur.opacity = 1 } }
                    }
                }
                Repeater {
                    model: root.model
                    delegate: Rectangle {
                        id: line
                        required property var modelData
                        required property int index
                        readonly property bool lit: lineMa.containsMouse
                        readonly property color ink: lit ? Theme.accentInk : Theme.heading
                        width: parent.width; height: 54 * root.k
                        color: lit ? Theme.accent : index % 2 ? "transparent" : "#1200ff41"
                        Text { id: num; x: 22 * root.k; anchors.verticalCenter: parent.verticalCenter; text: "[" + (line.index + 1) + "]"
                            font.family: Theme.font; font.pixelSize: 18 * root.k; font.weight: Font.Bold; color: line.lit ? Theme.accentInk : Theme.accent2 }
                        Glyph { id: lineIcon; x: 72 * root.k; anchors.verticalCenter: parent.verticalCenter; source: line.modelData.icon; size: 24 * root.k; tint: line.lit ? Theme.accentInk : Theme.accent }
                        Text { id: lineTitle; x: 112 * root.k; width: 190 * root.k; anchors.verticalCenter: parent.verticalCenter; elide: Text.ElideRight
                            text: root.tr(line.modelData.title); font.family: Theme.font; font.pixelSize: 18 * root.k; font.weight: Font.Bold; color: line.ink }
                        Text { anchors { left: lineTitle.right; right: parent.right; leftMargin: 12 * root.k; rightMargin: 18 * root.k; verticalCenter: parent.verticalCenter }
                            text: root.tr(line.modelData.sub); font.family: Theme.font; font.pixelSize: 14 * root.k; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight
                            color: line.lit ? Theme.accentInk : Theme.label }
                        Hit { id: lineMa; objectName: line.index === 0 ? "padFirst" : ""; onClicked: root.picked(line.modelData.act) }
                    }
                }
                Item { width: 1; height: 10 * root.k }
            }
        }
    }

    // ---- Inferno
    Component {
        id: banners
        Row {
            spacing: 22 * root.k
            Repeater {
                model: root.model
                delegate: Rectangle {
                    id: banner
                    required property var modelData
                    required property int index
                    readonly property bool lit: bannerMa.containsMouse
                    width: Math.min(224 * root.k, (root.room - (root.count - 1) * 22 * root.k) / root.count); height: 268 * root.k
                    border.width: 1; border.color: lit ? Theme.accent2 : "#5a2016"
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: "#f20d0504" }
                        GradientStop { position: 0.55; color: "#f21a0806" }
                        GradientStop { position: 1.0; color: banner.lit ? "#f2a3260c" : "#f24a120a"; Behavior on color { ColorAnimation { duration: 180 } } }
                    }
                    // the bar it hangs from, and a second line inside the edge
                    Rectangle { x: -7 * root.k; y: -4 * root.k; width: parent.width + 14 * root.k; height: 5 * root.k; color: banner.lit ? Theme.accent2 : "#8a3a1c" }
                    Rectangle { anchors { fill: parent; margins: 7 * root.k } color: "transparent"; border.width: 1; border.color: "#33ffb08a" }
                    Column {
                        anchors { left: parent.left; right: parent.right; margins: 18 * root.k; top: parent.top; topMargin: 34 * root.k }
                        spacing: 14 * root.k
                        Glyph { source: banner.modelData.icon; size: 64 * root.k; tint: banner.lit ? "#ffd9a0" : "#ff9a4a"; anchors.horizontalCenter: parent.horizontalCenter }
                        Text { width: parent.width; horizontalAlignment: Text.AlignHCenter; text: root.tr(banner.modelData.title); fontSizeMode: Text.HorizontalFit; minimumPixelSize: 12
                            font.family: Theme.headFont; font.pixelSize: 23 * root.k; font.weight: Font.Bold; color: Theme.heading }
                        Rectangle { width: 54 * root.k; height: 2; color: Theme.accent2; anchors.horizontalCenter: parent.horizontalCenter }
                        Text { width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap; maximumLineCount: 3; elide: Text.ElideRight
                            text: root.tr(banner.modelData.sub); font.family: Theme.font; font.pixelSize: 14 * root.k; color: "#f0d3c3" }
                    }
                    Hit { id: bannerMa; objectName: banner.index === 0 ? "padFirst" : ""; onClicked: root.picked(banner.modelData.act) }
                }
            }
        }
    }

    // ---- Retro
    Component {
        id: cartridges
        Row {
            spacing: 24 * root.k
            Repeater {
                model: root.model
                delegate: Item {
                    id: cart
                    required property var modelData
                    required property int index
                    readonly property bool lit: cartMa.containsMouse
                    width: Math.min(244 * root.k, (root.room - (root.count - 1) * 24 * root.k) / root.count); height: 238 * root.k
                    Rectangle { x: 6 * root.k; y: 8 * root.k; width: parent.width; height: parent.height - 14 * root.k; color: "#40302a20" }   // its hard shadow
                    Item {
                        width: parent.width; height: parent.height; y: cart.lit ? -5 * root.k : 0   // (pulled out a little)
                        Behavior on y { NumberAnimation { duration: 90 } }
                        Rectangle {   // the shell
                            width: parent.width; height: parent.height - 14 * root.k; color: "#565656"; border.width: 2; border.color: "#1c1c1c"
                            Rectangle { x: 2; y: 2; width: parent.width - 4; height: 3; color: "#50ffffff" }
                            // the grip
                            Column { x: 18 * root.k; y: 15 * root.k; spacing: 4 * root.k
                                Repeater { model: 4; Rectangle { width: cart.width - 36 * root.k; height: 3 * root.k; color: "#333333"; Rectangle { y: parent.height; width: parent.width; height: 1; color: "#30ffffff" } } } }
                            // the label
                            Rectangle {
                                x: 14 * root.k; y: 50 * root.k; width: parent.width - 28 * root.k; height: parent.height - 64 * root.k
                                color: cart.lit ? "#fffaf0" : "#e6dfcd"; border.width: 2; border.color: "#1c1c1c"
                                Rectangle { x: 2; y: 2; width: parent.width - 4; height: 30 * root.k; color: Theme.accent
                                    Text { anchors { fill: parent; leftMargin: 6 * root.k; rightMargin: 6 * root.k } horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                        text: root.tr(cart.modelData.title); fontSizeMode: Text.HorizontalFit; minimumPixelSize: 7
                                        font.family: Theme.headFont; font.pixelSize: 13 * root.k; font.capitalization: Font.AllUppercase; color: "#ffffff" } }
                                Glyph { source: cart.modelData.icon; size: 46 * root.k; tint: "#2b2b2b"; y: 42 * root.k; anchors.horizontalCenter: parent.horizontalCenter }
                                Text { anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 8 * root.k } horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap
                                    maximumLineCount: 3; elide: Text.ElideRight; text: root.tr(cart.modelData.sub); font.family: Theme.font; font.pixelSize: 13 * root.k; color: "#3a362e" }
                            }
                        }
                        Rectangle { x: 26 * root.k; y: parent.height - 15 * root.k; width: parent.width - 52 * root.k; height: 13 * root.k; color: "#444444"; border.width: 2; border.color: "#1c1c1c"
                            Row { anchors.centerIn: parent; spacing: 5 * root.k   // the contacts
                                Repeater { model: 12; Rectangle { width: 6 * root.k; height: 5 * root.k; color: "#c9a54a" } } } }
                    }
                    Hit { id: cartMa; objectName: cart.index === 0 ? "padFirst" : ""; onClicked: root.picked(cart.modelData.act) }
                }
            }
        }
    }
}
