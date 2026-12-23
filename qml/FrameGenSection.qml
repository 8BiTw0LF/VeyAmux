import QtQuick

// Frame generation: Off (optionally VRR pacing) / Lossless Scaling (Fixed 2x, Fixed 3x) / VeyAmux's own 2x-4x (free, the default since 2.5).
Column {
    id: root
    property var tr: function (k) { return k }
    signal editZones()
    spacing: 6

    readonly property string ls: player.lsfgState
    readonly property bool lsUsable: ls === "active" || ls === "ready"
    readonly property bool lsMode: [2, 3, 8, 9].indexOf(player.frameGenMode) >= 0   // Lossless Scaling 2x / 3x / 4x / Auto

    component Option: Rectangle {
        id: opt
        property int mode
        property string title
        property string detail
        property bool usable: true
        readonly property bool sel: player.frameGenMode === mode
        width: root.width
        height: col.implicitHeight + 14
        radius: 9 * Theme.round
        opacity: usable ? 1 : 0.45
        color: sel ? Theme.accentSoft : (ma.containsMouse && usable ? Theme.border : Theme.surface)
        border.color: sel ? Theme.accent : "transparent"
        Row {
            x: 10; anchors.verticalCenter: parent.verticalCenter
            spacing: 10
            Rectangle {   // radio dot
                width: 14; height: 14; radius: 7 * Theme.round; anchors.verticalCenter: parent.verticalCenter
                color: "transparent"; border.color: opt.sel ? Theme.accent : Theme.dim; border.width: 2
                Rectangle { anchors.centerIn: parent; width: 6; height: 6; radius: 3 * Theme.round; color: Theme.accent; visible: opt.sel }
            }
            Column {
                id: col
                width: root.width - 44
                spacing: 2
                Text { font.family: Theme.font; width: parent.width; text: opt.title; color: opt.sel ? Theme.heading : Theme.text; font.pixelSize: 17; font.weight: Font.Medium; wrapMode: Text.Wrap }
                Text { font.family: Theme.font; width: parent.width; text: opt.detail; visible: text !== ""; color: Theme.muted; font.pixelSize: 15; wrapMode: Text.Wrap }
            }
        }
        MouseArea { id: ma; anchors.fill: parent; hoverEnabled: true; enabled: opt.usable; cursorShape: Qt.PointingHandCursor
            onClicked: player.frameGenMode = opt.mode }
    }

    // an indented on/off option belonging to the selected mode
    component SubToggle: Item {
        id: st
        property string title
        property string detail
        property bool checked
        signal toggled(bool value)
        width: root.width
        height: stCol.implicitHeight + 10
        Column {
            id: stCol
            x: 34; y: 5; width: parent.width - 34 - 52; spacing: 2
            Text { font.family: Theme.font; width: parent.width; text: st.title; color: Theme.text; font.pixelSize: 16; font.weight: Font.Medium; wrapMode: Text.Wrap }
            Text { font.family: Theme.font; width: parent.width; text: st.detail; visible: text !== ""; color: Theme.muted; font.pixelSize: 15; wrapMode: Text.Wrap }
        }
        ToggleSwitch { anchors.right: parent.right; anchors.rightMargin: 4; y: 6; checked: st.checked; onToggled: (v) => st.toggled(v) }
    }

    component LinkButton: Rectangle {
        id: lb
        property string text
        signal clicked()
        width: lbText.implicitWidth + 22; height: 32; radius: 10 * Theme.round
        color: lbMa.containsMouse ? Theme.accentHover : Theme.accent
        Text { font.family: Theme.font; id: lbText; anchors.centerIn: parent; text: lb.text; color: Theme.accentInk; font.pixelSize: 16; font.weight: Font.DemiBold }
        MouseArea { id: lbMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: lb.clicked() }
    }

    Text { font.family: Theme.headFont; width: Math.min(implicitWidth, parent.width - 62); elide: Text.ElideRight; font.capitalization: Theme.headCaps ? Font.AllUppercase : Font.MixedCase; text: tr("fg"); color: Theme.heading; font.pixelSize: 21 * Theme.headScale; font.weight: Font.Bold; font.letterSpacing: 0.5 }

    Option { mode: 0; title: tr("fgOff") }
    SubToggle {
        visible: player.frameGenMode === 0
        title: tr("vrr"); detail: tr("vrrHint")
        checked: player.vrr; onToggled: (v) => player.vrr = v
    }
    Row {
        visible: player.vrrRestartNeeded
        x: 34; spacing: 10
        Text { font.family: Theme.font; text: tr("vrrRestart"); color: Theme.warn; font.pixelSize: 15; anchors.verticalCenter: parent.verticalCenter; width: root.width - 34 - vrrBtn.width - 12; wrapMode: Text.Wrap }
        LinkButton { id: vrrBtn; text: tr("restartNow"); onClicked: player.restartApp() }
    }

    Text { font.family: Theme.font; text: "Lossless Scaling"; color: Theme.label; font.pixelSize: 16; font.weight: Font.Medium; topPadding: 4 }
    Option { mode: 9; usable: root.lsUsable; title: tr("lsAuto"); detail: tr("lsAutoHint") }
    Option { mode: 2; usable: root.lsUsable; title: tr("lsFixed"); detail: tr("lsFixedHint") }
    Option {
        mode: 3; usable: root.lsUsable; title: tr("ls3x")
        detail: tr("ls3xHint")
    }
    Option { mode: 8; usable: root.lsUsable; title: tr("ls4x"); detail: tr("ls4xHint") }

    Column {   // lsfg-vk 2.1: which Lossless Scaling model
        visible: root.lsUsable && player.lsfgHas4 && root.lsMode
        x: 34; width: root.width - 34; spacing: 4
        Text { font.family: Theme.font; text: tr("lsModel"); color: Theme.text; font.pixelSize: 16 }
        Segmented {
            readonly property var ids: ["auto", "4", "3"]
            width: parent.width; model: ["Auto", "LSFG 4.0", "LSFG 3.1"]
            current: ids.indexOf(player.lsfgModel); onPicked: (i) => player.lsfgModel = ids[i]
        }
        Text { font.family: Theme.font; width: parent.width; wrapMode: Text.Wrap; lineHeight: 1.15; font.pixelSize: 15; color: Theme.label; text: tr("lsModelHint") }
    }
    Column {   // how finely it looks at the motion
        visible: root.lsUsable && root.lsMode
        x: 34; width: root.width - 34; spacing: 4
        Text { font.family: Theme.font; text: tr("lsFlow"); color: Theme.text; font.pixelSize: 16 }
        Segmented {
            readonly property var ids: [0, 50, 75, 100]
            width: parent.width; model: ["Auto", "50 %", "75 %", "100 %"]
            current: ids.indexOf(player.lsfgFlow); onPicked: (i) => player.lsfgFlow = ids[i]
        }
        Text { font.family: Theme.font; width: parent.width; wrapMode: Text.Wrap; lineHeight: 1.15; font.pixelSize: 15; color: Theme.label; text: tr("lsFlowHint").replace("%1", player.lsfgFlowPercent) }
    }
    SubToggle {
        visible: root.lsUsable && root.lsMode
        enabled: player.lsfgPerformanceAllowed; opacity: enabled ? 1 : 0.45
        title: tr("lsPerf")
        detail: player.lsfgPerformanceAllowed ? tr("lsPerfHint").replace("%1", player.lsfgFlowPercent) : tr("lsPerfNeeds31")
        checked: player.lsfgPerformanceAllowed && player.lsfgPerformance; onToggled: (v) => player.lsfgPerformance = v
    }
    Text { font.family: Theme.font;   // VRR on in the desktop: lsfg-vk 2 cannot pace its frames
        visible: player.lsfgVrrWarning
        width: root.width; wrapMode: Text.Wrap; lineHeight: 1.15; font.pixelSize: 15; color: Theme.warn
        text: tr("lsVrrWarn").replace("%1", player.vrrScreens)
    }
    Text { font.family: Theme.font;   // more frames than the screen shows (30 fps x 3 on 60 Hz)
        visible: player.fgOverRefresh !== ""
        width: root.width; wrapMode: Text.Wrap; lineHeight: 1.15; font.pixelSize: 15; color: Theme.warn
        text: player.fgOverRefresh
    }

    // VeyAmux's own frame generation (free, the default since 2.5): its own motion and in-between frames, 2x to 4x
    Text { font.family: Theme.font; text: "VeyAmux"; color: Theme.label; font.pixelSize: 16; font.weight: Font.Medium; topPadding: 4 }
    Option { mode: 7; title: tr("vxFg"); detail: tr("vxFgHint") }
    Column {
        visible: player.frameGenMode === 7
        x: 34; width: root.width - 34; spacing: 4
        Text { font.family: Theme.font; text: tr("fgMult"); color: Theme.text; font.pixelSize: 16; font.weight: Font.Medium }
        Segmented { width: parent.width; model: ["2×", "3×", "4×"]; current: player.fgMult - 2; onPicked: (i) => player.fgMult = i + 2 }
        Text { font.family: Theme.font; width: parent.width; wrapMode: Text.Wrap; text: tr("fgMultHint"); color: Theme.muted; font.pixelSize: 15 }
        // MihawkGen's network beside VeyAmux's own (the default since 2.5.1), or VeyAmux / MihawkGen alone
        Text { font.family: Theme.font; text: tr("fgNeural"); color: Theme.text; font.pixelSize: 16; font.weight: Font.Medium; topPadding: 6 }
        Segmented { width: parent.width; model: ["VeyAmux", "VeyAmux + MihawkGen", "MihawkGen"]; current: player.fgNeural; onPicked: (i) => player.fgNeural = i }
        Text { font.family: Theme.font; width: parent.width; wrapMode: Text.Wrap; text: tr("fgNeuralHint"); color: Theme.muted; font.pixelSize: 15 }
    }
    SubToggle {
        visible: player.frameGenMode === 7
        title: tr("hudLock"); detail: tr("hudLockHint")
        checked: player.hudLock; onToggled: (v) => player.hudLock = v
    }
    // protected areas: frame generation leaves them alone (a HUD, a minimap, subtitles)
    Item {
        visible: player.frameGenMode === 7
        width: root.width; height: zCol.implicitHeight + 10
        Column {
            id: zCol
            x: 34; y: 5; width: parent.width - 34; spacing: 6
            Text { font.family: Theme.font; width: parent.width; wrapMode: Text.Wrap; font.pixelSize: 16; font.weight: Font.Medium; color: Theme.text
                text: tr("zonesTitle") + (player.hudZones.length ? "  (" + player.hudZones.length + ")" : "") }
            Text { font.family: Theme.font; width: parent.width; wrapMode: Text.Wrap; text: tr("zonesHint"); color: Theme.muted; font.pixelSize: 15 }
            LinkButton { text: tr("zonesEdit"); onClicked: root.editZones() }
        }
    }

    // afmf-linux (test builds): an AFMF-like Vulkan layer the user installed himself; set up when VeyAmux starts
    readonly property string af: player.afmfState
    Text { visible: player.debugBuild; font.family: Theme.font; text: "AFMF (afmf-linux)"; color: Theme.label; font.pixelSize: 16; font.weight: Font.Medium; topPadding: 4 }
    Option { visible: player.debugBuild; mode: 6; usable: root.af !== "noLayer" && root.af !== "noVulkanUi" && root.af !== "crashed"
             title: tr("afmf"); detail: tr("afmfHint") }
    Column {
        visible: player.debugBuild && (player.frameGenMode === 6 || root.af === "noLayer" || root.af === "crashed")
        x: 34; width: root.width - 34; spacing: 6
        Text { font.family: Theme.font; width: parent.width; wrapMode: Text.Wrap; lineHeight: 1.15; font.pixelSize: 15
            color: root.af === "active" ? Theme.ok : (root.af === "ready" || root.af === "restart" ? Theme.text : Theme.warn)
            text: root.af === "active" ? tr("afmfActive").replace("%1", player.afmfLayer)
                : root.af === "restart" ? tr("afmfRestart")
                : root.af === "noLayer" ? tr("afmfNoLayer")
                : root.af === "noVulkanUi" ? tr("lsNoVulkan")
                : root.af === "crashed" ? tr("afmfCrashed") : "" }
        Row { spacing: 8
            LinkButton { visible: root.af === "restart"; text: tr("restartNow"); onClicked: player.restartApp() }
            LinkButton { visible: root.af === "crashed"; text: tr("tryAgain"); onClicked: player.retryAfmf() }
            LinkButton { visible: root.af === "noLayer"; text: tr("checkAgain"); onClicked: player.refreshAfmf() } }
    }

    Text { font.family: Theme.font;
        visible: player.fgPaused && player.frameGenMode === 7   // lsfg-vk cannot pause (a notice says so)
        width: root.width; wrapMode: Text.Wrap; lineHeight: 1.15; font.pixelSize: 15; color: Theme.accent3
        text: tr("fgPaused")
    }

    // frame pacing repair: even out a locked game's uneven pictures before frame generation (capture and Remote Play)
    SubToggle {
        visible: player.frameGenMode !== 0
        title: tr("pacingRepair"); detail: tr("pacingRepairHint")
        checked: player.pacingRepair; onToggled: (v) => player.pacingRepair = v
    }

    // Lossless Scaling status / actions
    Rectangle {
        width: root.width
        height: lsCol.implicitHeight + 16
        radius: 9 * Theme.round
        color: Theme.surfaceDeep
        border.color: root.ls === "crashed" || (!root.lsUsable) ? Theme.accentLine : Theme.border
        Column {
            id: lsCol
            x: 10; y: 8; width: parent.width - 20; spacing: 8
            Text { font.family: Theme.font;
                width: parent.width; wrapMode: Text.Wrap; lineHeight: 1.15; font.pixelSize: 15
                color: root.ls === "active" ? Theme.ok : (root.lsUsable ? Theme.text : Theme.warn)
                text: {
                    switch (root.ls) {
                    case "active": return tr("lsActive").replace("%1", player.lsfgFolder)
                    case "ready": return player.restartNeeded ? tr("lsRestart") : tr("lsReady").replace("%1", player.lsfgFolder)
                    case "noInstall": return tr("lsNoInstall")
                    case "noDll": return tr("lsNoDll")
                    case "noLayer": return tr("lsNoLayer")
                    case "oldLayer": return tr("lsOldLayer")
                    case "noVulkanUi": return tr("lsNoVulkan")
                    case "crashed": return tr("lsCrashed")
                    }
                    return ""
                }
            }
            Text { font.family: Theme.font;   // lsfg-vk 2.0: a newer one has LSFG 4.0
                width: parent.width; wrapMode: Text.Wrap; lineHeight: 1.15; font.pixelSize: 15; color: Theme.warn
                visible: player.lsfgUpdate !== "" && player.lsfgInstall !== "done"
                text: tr(player.lsfgUpdate === "home" ? "lsOutdated" : "lsOutdatedSystem").replace("%1", player.lsfgNewVersion)
            }
            Text { font.family: Theme.font;   // lsfg-vk 2 being installed / installed / failed
                width: parent.width; wrapMode: Text.Wrap; lineHeight: 1.15; font.pixelSize: 15
                visible: player.lsfgInstall !== ""
                color: player.lsfgInstall === "error" ? Theme.warn : (player.lsfgInstall === "done" ? Theme.ok : Theme.label)
                text: player.lsfgInstallText
            }
            Text { font.family: Theme.font;
                width: parent.width; wrapMode: Text.WrapAnywhere; font.pixelSize: 15
                visible: player.lsfgLog !== ""
                color: player.lsfgLog.indexOf("[ERROR]") >= 0 || player.lsfgLog.indexOf("[WARNING]") >= 0
                       || player.lsfgLog.indexOf("lsfg-vk-cli") >= 0 ? Theme.warn : Theme.label
                text: player.lsfgLog
            }
            Row {
                spacing: 8
                LinkButton { visible: player.restartNeeded || player.lsfgInstall === "done"; text: tr("restartNow"); onClicked: player.restartApp() }
                LinkButton { visible: (root.ls === "oldLayer" || root.ls === "noLayer") && player.lsfgInstall !== "busy" && player.lsfgInstall !== "done"
                             text: tr("installLsfg2"); onClicked: player.installLsfg() }
                LinkButton { visible: player.lsfgUpdate === "home" && player.lsfgInstall !== "busy" && player.lsfgInstall !== "done"
                             text: tr("updateLsfg").replace("%1", player.lsfgNewVersion); onClicked: player.installLsfg() }
                LinkButton { visible: root.ls === "crashed"; text: tr("tryAgain"); onClicked: player.retryLsfg() }
                LinkButton { visible: root.ls === "noInstall" || root.ls === "noDll"; text: tr("chooseFolder"); onClicked: player.chooseLsfgFolder() }
                LinkButton { visible: root.ls !== "active" && root.ls !== "crashed"; text: tr("checkAgain"); onClicked: player.refreshLsfg() }
            }
        }
    }
}
