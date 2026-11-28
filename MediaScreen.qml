import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DeskBuddy.Media 1.0

Rectangle {
    id: screen
    required property var controller
    property var state: controller.current
    property var options: controller.options
    property real positionMs: 0
    property bool appletVisible: true
    color: "#17202d"
    ArtworkVisuals { id: visuals; controller: screen.controller; active: screen.visible && screen.enabled && (!!screen.options.gradients || !!screen.options.showArtwork) }
    ArtworkBackdrop {
        anchors.fill: parent; visuals: visuals
        artworkEnabled: !!screen.options.gradients
        animations: !!screen.options.animations
    }
    function time(ms) { let s = Math.max(0, Math.floor(ms / 1000)); return Math.floor(s/60) + ":" + (s%60 < 10 ? "0" : "") + s%60 }
    Timer { interval: 250; repeat: true; running: screen.appletVisible && !!screen.state.connected && screen.state.status === "playing"; onTriggered: screen.positionMs = screen.controller.position() }
    Connections { target: screen.controller; function onChanged() { if (screen.appletVisible) screen.positionMs = screen.controller.position() } }
    onAppletVisibleChanged: if (appletVisible) positionMs = controller.position()
    RowLayout {
        anchors.fill: parent; anchors.margins: 32; spacing: 30
        RoundedArtwork {
            visuals: visuals
            showArtwork: !!screen.options.showArtwork
            Layout.preferredWidth: Math.min(screen.width * 0.43, 344)
            Layout.preferredHeight: width
        }
        ColumnLayout {
            Layout.fillWidth: true; spacing: 10
            Text { textFormat: Text.PlainText; Layout.fillWidth: true; text: (screen.state.host_name || "No computer connected") + (screen.state.connected ? " · " + (screen.state.session_id || "").replace("org.mpris.MediaPlayer2.", "") : " · Disconnected"); color: "#f0f2f6"; font.pixelSize: 14; elide: Text.ElideRight }
            Text { objectName: "mediaTitle"; textFormat: Text.PlainText; Layout.fillWidth: true; Layout.topMargin: 12; text: screen.state.title || "Ready when you are"; color: "#ffffff"; font.contextFontMerging: true; font.pixelSize: 32; font.weight: Font.DemiBold; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight }
            Text { textFormat: Text.PlainText; Layout.fillWidth: true; text: screen.state.artist || "DeskBuddy"; color: "#f0f2f6"; font.contextFontMerging: true; font.pixelSize: 23; elide: Text.ElideRight }
            Text { textFormat: Text.PlainText; Layout.fillWidth: true; visible: screen.options.showAlbum; text: screen.state.album || ""; color: "#f0f2f6"; font.contextFontMerging: true; font.pixelSize: 16; elide: Text.ElideRight }
            Slider {
                id: progress
                property bool blocksAppletSwipe: true
                objectName: "mediaProgress"
                Layout.fillWidth: true; Layout.topMargin: 16
                from: 0; to: Math.max(1, screen.state.duration_ms || 0)
                value: screen.positionMs
                enabled: !!screen.state.connected && !!screen.state.can_control && !!screen.state.can_seek && screen.state.duration_ms > 0
                onMoved: screen.positionMs = value
                onPressedChanged: if (!pressed) screen.controller.command("seek", Math.round(value))
            }
            RowLayout {
                Layout.fillWidth: true
                Text { textFormat: Text.PlainText; text: screen.time(screen.positionMs); color: "#f0f2f6"; font.pixelSize: 14 }
                Item { Layout.fillWidth: true }
                Text { textFormat: Text.PlainText; text: screen.state.duration_ms > 0 ? screen.time(screen.state.duration_ms) : "LIVE"; color: "#f0f2f6"; font.pixelSize: 14 }
            }
            RowLayout {
                Layout.fillWidth: true; spacing: 10
                Repeater {
                    model: [ { action: "previous", capability: "can_previous", name: "Previous track" },
                        { action: "toggle", capability: "", name: "Play or pause" },
                        { action: "next", capability: "can_next", name: "Next track" } ]
                    Button {
                        required property var modelData
                        property bool blocksAppletSwipe: true
                        property string capability: modelData.action === "toggle" ? (screen.state.status === "playing" ? "can_pause" : "can_play") : modelData.capability
                        objectName: "media-" + modelData.action
                        Layout.fillWidth: true; Layout.preferredHeight: 64
                        enabled: !!screen.state.connected && !!screen.state.can_control && !!screen.state[capability]
                        Accessible.name: modelData.name
                        contentItem: Item {
                            PlaybackIcon {
                                anchors.centerIn: parent; width: 32; height: 32
                                symbol: modelData.action === "toggle" ? (screen.state.status === "playing" ? "pause" : "play") : modelData.action
                                tint: parent.parent.enabled ? "#ffffff" : "#a0a8b4"
                            }
                        }
                        background: Rectangle { radius: 22; color: parent.enabled ? (parent.down ? "#55ffffff" : "#22ffffff") : "#18000000" }
                        onClicked: screen.controller.command(modelData.action)
                    }
                }
            }
        }
    }
}
