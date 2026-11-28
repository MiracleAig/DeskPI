import QtQuick
import QtQuick.Controls
Rectangle {
    color: "#203040"
    property bool appletVisible: false
    property int clicks: 0
    Button {
        objectName: "button"
        property bool blocksAppletSwipe: true
        x: 340; y: 210; width: 120; height: 64
        text: "Tap"
        onClicked: parent.clicks++
    }
    Slider {
        objectName: "slider"
        property bool blocksAppletSwipe: true
        x: 240; y: 330; width: 320; height: 50
        from: 0; to: 100; value: 50
    }
}
