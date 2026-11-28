import QtQuick
import QtQuick.Controls

Window {
    id: window
    property var mediaController: null
    required property var brightnessController
    required property var settingsManager
    width: 800
    height: 480
    visible: true
    title: "DeskPI"
    color: settingsManager.theme === "light" ? "#f4f6fa" : "#000000"

    property bool settingsOpen: false
    property bool settingsRevealed: false
    property real swipeDistance: 96
    property int swipeDuration: 240
    property bool lastMediaRequested: false
    property bool handlingSwipe: false

    AppletNavigator {
        id: navigation
        anchors.fill: parent
        enabled: !window.settingsOpen
        swipeDistance: window.swipeDistance
        transitionDuration: window.mediaController && !window.mediaController.options.animations ? 0 : window.swipeDuration
        applets: {
            const entries=[{id:"clock", order:0, source:Qt.resolvedUrl("ClockApplet.qml"), properties:{settingsManager:window.settingsManager}}]
            if (window.mediaController) entries.push({id:"media", order:1, source:Qt.resolvedUrl("MediaScreen.qml"), properties:{controller:window.mediaController}})
            return entries
        }
        onAppletChanged: function(previous, current, reason) {
            window.settingsRevealed=false
            if (!window.mediaController || reason !== "swipe") return
            window.handlingSwipe=true
            if (current === "media") window.mediaController.reopen()
            else if (previous === "media") window.mediaController.dismiss()
            window.lastMediaRequested=window.mediaController.screenRequested
            window.handlingSwipe=false
        }
    }
    function synchronizeMedia() {
        if (!mediaController || settingsOpen || handlingSwipe) return
        const requested=mediaController.screenRequested
        if (requested===lastMediaRequested) return
        lastMediaRequested=requested
        if (requested) navigation.showApplet("media","automatic")
        else if (navigation.currentId === "media" || navigation.incomingId === "media") navigation.showApplet("clock","automatic")
    }
    Connections { target: window.mediaController; function onChanged() { window.synchronizeMedia() } }
    Component.onCompleted: Qt.callLater(synchronizeMedia)
    onSettingsOpenChanged: if (!settingsOpen) synchronizeMedia()

    Item {
        anchors.fill: parent
        TapHandler {
            enabled: !window.settingsOpen && navigation.currentId === "clock" && !navigation.busy && !navigation.dragging
            longPressThreshold: 2.0
            onLongPressed: window.settingsRevealed = true
        }
    }

    Button {
        id: settingsButton
        objectName: "openSettings"
        visible: window.settingsRevealed && !window.settingsOpen && navigation.currentId === "clock" && !navigation.busy
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 12
        width: 56
        height: 56
        Accessible.name: "Settings"
        contentItem: Item {
            Canvas {
                anchors.centerIn: parent
                width: 32
                height: 32
                onPaint: {
                    const ctx = getContext("2d")
                    ctx.reset()
                    ctx.fillStyle = "#f5f5f5"
                    ctx.beginPath()
                    for (let i = 0; i < 32; ++i) {
                        const angle = (i - 0.5) * Math.PI / 16
                        const radius = i % 4 === 0 || i % 4 === 3 ? 12 : 16
                        const x = 16 + Math.cos(angle) * radius
                        const y = 16 + Math.sin(angle) * radius
                        if (i === 0) ctx.moveTo(x, y)
                        else ctx.lineTo(x, y)
                    }
                    ctx.closePath()
                    ctx.fill()
                    ctx.globalCompositeOperation = "destination-out"
                    ctx.beginPath()
                    ctx.arc(16, 16, 6, 0, 2 * Math.PI)
                    ctx.fill()
                }
            }
        }
        background: Rectangle {
            radius: 8
            color: settingsButton.down ? "#404040" : "#202020"
            border.color: window.settingsManager.accent
            border.width: 1
        }
        onClicked: {
            window.settingsRevealed = false
            window.settingsOpen = true
        }
    }

    BrightnessSettings {
        anchors.fill: parent
        visible: window.settingsOpen
        controller: window.brightnessController
        lightTheme: window.settingsManager.theme === "light"
        accent: window.settingsManager.accent
        onClosed: window.settingsOpen = false
    }
}
