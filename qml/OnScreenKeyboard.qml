// VeyAmux: the on-screen keyboard for a controller (as on Steam Deck and other handhelds: X opens it). It types into
// a TextInput of the dialog or page the controller steers; what is typed is shown in its own line above the keys,
// so it can always be read, wherever the field itself is. D-pad / left stick: the keys; A: the key; B: delete;
// Y: space; LB / RB: the cursor; X: closes. ✓ (or Enter) accepts the field, as Return would.
import QtQuick

Rectangle {
    id: osk
    property Item target: null          // the TextInput typed into
    property var inputs: []             // every TextInput of the scope (⇥ goes to the next)
    property string label: ""           // what the field asks for (its placeholder)
    property bool shift: false
    property int row: 1
    property int col: 0
    readonly property real k: Math.min(1.4, Math.max(0.7, width / 1280))
    readonly property var rows: [
        ["1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "-", "⌫"],
        ["q", "w", "e", "r", "t", "y", "u", "i", "o", "p", "å", "@"],
        ["a", "s", "d", "f", "g", "h", "j", "k", "l", "æ", "ø", ":"],
        ["⇧", "z", "x", "c", "v", "b", "n", "m", ",", ".", "/", "_"],
        ["⇥", "←", "space", "→", "✓"]
    ]
    property var tr: function (k) { return k }
    signal done()

    visible: false
    z: 3000
    anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
    height: keysCol.implicitHeight + echo.height + 40 * k
    color: Theme.bg
    border.color: Theme.border
    border.width: Math.max(1, Theme.edge)
    MouseArea { anchors.fill: parent }   // (clicks stay on the keyboard)

    function open(t, all, hint) {
        target = t; inputs = all || [t]; label = hint || ""
        row = 1; col = 0; shift = false
        visible = true
        if (target) { target.forceActiveFocus(); target.cursorPosition = target.text.length }
    }
    function close() { visible = false; done() }
    function keyText(k) { return k.length === 1 && shift ? k.toUpperCase() : k }
    function type(k) {
        if (!target) return
        if (k === "⌫") { if (target.cursorPosition > 0) target.remove(target.cursorPosition - 1, target.cursorPosition) }
        else if (k === "⇧") shift = !shift
        else if (k === "space") target.insert(target.cursorPosition, " ")
        else if (k === "←") target.cursorPosition = Math.max(0, target.cursorPosition - 1)
        else if (k === "→") target.cursorPosition = Math.min(target.text.length, target.cursorPosition + 1)
        else if (k === "⇥") {
            if (inputs.length < 2) return
            const i = (inputs.indexOf(target) + 1) % inputs.length
            target = inputs[i]; target.forceActiveFocus(); target.cursorPosition = target.text.length
        }
        else if (k === "✓") { const t = target; close(); t.accepted() }
        else { target.insert(target.cursorPosition, keyText(k)); if (shift) shift = false }
    }
    // a button of the controller (Main.qml hands them here while the keyboard is open)
    function press(name) {
        const r = rows[row]
        if (name === "up" || name === "down") {
            const nr = Math.max(0, Math.min(rows.length - 1, row + (name === "up" ? -1 : 1)))
            col = Math.round(col / Math.max(1, rows[row].length - 1) * (rows[nr].length - 1)); row = nr
        }
        else if (name === "left") col = (col + r.length - 1) % r.length
        else if (name === "right") col = (col + 1) % r.length
        else if (name === "a") type(rows[row][col])
        else if (name === "b") type("⌫")
        else if (name === "y") type("space")
        else if (name === "lb") type("←")
        else if (name === "rb") type("→")
        else if (name === "x") close()
    }

    // what is typed, above the keys
    Rectangle {
        id: echo
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 * osk.k }
        height: 52 * osk.k; radius: 10 * Theme.round
        color: Theme.surfaceDeep; border.color: Theme.accentLine; border.width: Math.max(1, Theme.edge)
        Text {
            id: echoLabel
            anchors { left: parent.left; leftMargin: 14 * osk.k; verticalCenter: parent.verticalCenter }
            visible: osk.label !== ""; text: osk.label + ":"; color: Theme.muted; font.family: Theme.font; font.pixelSize: 15 * osk.k
        }
        Text {
            anchors { left: echoLabel.visible ? echoLabel.right : parent.left; leftMargin: 14 * osk.k; right: parent.right; rightMargin: 14 * osk.k
                      verticalCenter: parent.verticalCenter }
            elide: Text.ElideLeft; color: Theme.text; font.family: Theme.font; font.pixelSize: 20 * osk.k
            text: {
                if (!osk.target) return ""
                const s = osk.target.echoMode === TextInput.Password ? "•".repeat(osk.target.text.length) : osk.target.text
                const c = osk.target.cursorPosition
                return s.slice(0, c) + "▏" + s.slice(c)
            }
        }
    }
    Column {
        id: keysCol
        anchors { top: echo.bottom; topMargin: 10 * osk.k; horizontalCenter: parent.horizontalCenter }
        spacing: 6 * osk.k
        Repeater {
            model: osk.rows
            delegate: Row {
                id: keyRow
                required property var modelData
                required property int index
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 6 * osk.k
                Repeater {
                    model: keyRow.modelData
                    delegate: Rectangle {
                        required property string modelData
                        required property int index
                        readonly property bool sel: osk.row === keyRow.index && osk.col === index
                        width: (modelData === "space" ? 380 : modelData.length > 1 || "⇧⇥✓⌫←→".indexOf(modelData) >= 0 ? 74 : 62) * osk.k
                        height: 50 * osk.k; radius: 8 * Theme.round
                        color: sel ? Theme.accent : (modelData === "⇧" && osk.shift) ? Theme.accentSoft : keyMa.containsMouse ? Theme.surfaceHover : Theme.surface
                        border.color: sel ? Theme.accentLine : Theme.border; border.width: Math.max(1, Theme.edge)
                        Text {
                            anchors.centerIn: parent; color: parent.sel ? Theme.accentInk : Theme.text; font.family: Theme.font; font.pixelSize: 20 * osk.k
                            text: parent.modelData === "space" ? "␣" : osk.keyText(parent.modelData)
                        }
                        MouseArea { id: keyMa; anchors.fill: parent; hoverEnabled: true
                            onClicked: { osk.row = keyRow.index; osk.col = parent.index; osk.type(parent.modelData) } }
                    }
                }
            }
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            color: Theme.muted; font.family: Theme.font; font.pixelSize: 12 * osk.k
            text: "A " + tr("oskType") + " · B ⌫ · Y ␣ · LB/RB ←→ · X " + tr("oskClose")
        }
    }
}
