import QtQuick
Item {
    id: clock
    required property var settingsManager
    property bool appletVisible: true
    property date currentTime: new Date()
    onVisibleChanged: if (visible) currentTime=new Date()
    onAppletVisibleChanged: if (appletVisible) currentTime=new Date()
    Timer { interval: 1000; repeat: true; running: clock.appletVisible; onTriggered: clock.currentTime=new Date() }
    Column {
        anchors.centerIn: parent; spacing: 12
        Text {
            objectName: "clockText"
            anchors.horizontalCenter: parent.horizontalCenter
            text: Qt.formatTime(clock.currentTime,clock.settingsManager.clock24
                ? (clock.settingsManager.showSeconds ? "HH:mm:ss" : "HH:mm")
                : (clock.settingsManager.showSeconds ? "h:mm:ss AP" : "h:mm AP"))
            color: clock.settingsManager.theme === "light" ? "#182332" : "#f5f5f5"
            font.pixelSize: Math.round(Math.min(clock.width*(clock.settingsManager.showSeconds ? 0.10 : 0.15),clock.height*0.30))
        }
        Text {
            objectName: "clockDate"
            visible: clock.settingsManager.showDate
            anchors.horizontalCenter: parent.horizontalCenter
            text: Qt.formatDate(clock.currentTime,clock.settingsManager.dateFormat)
            color: clock.settingsManager.accent; font.pixelSize: 28
        }
    }
}
