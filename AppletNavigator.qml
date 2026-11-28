import QtQuick

// Entries: { id, source (URL), properties (initial values), order, keepAlive }.
// One Loader per entry, instantiated lazily. Applets may expose appletVisible
// and onActivated()/onDeactivated() hooks. Mark interactive regions with
// `property bool blocksAppletSwipe: true` to reserve their pointer gestures.
Item {
    id: navigator
    objectName: "appletNavigator"
    clip: true
    property var applets: []
    property real swipeDistance: 96
    property int transitionDuration: 240
    property int currentIndex: 0
    readonly property int count: registry.length
    readonly property string currentId: count ? registry[currentIndex].id : ""
    readonly property var registry: applets.slice().sort(function(a,b) { return (a.order || 0) - (b.order || 0) })
    property bool busy: false
    property bool dragging: false
    property real offset: 0
    property real verticalTravel: 0
    property int incomingIndex: -1
    readonly property string incomingId: incomingIndex>=0 && incomingIndex<count ? registry[incomingIndex].id : ""
    property int direction: 1
    property bool pointerAllowed: true
    property bool commitMove: false
    property string reason: "swipe"
    property string selectedId: ""
    property string pendingId: ""
    property string pendingReason: "automatic"
    signal appletChanged(string previousId, string currentId, string reason)

    function wrap(index) { return count ? ((index % count) + count) % count : 0 }
    function registerApplet(entry) {
        if (indexOf(entry.id) >= 0) return false
        applets = applets.concat([entry]); return true
    }
    function indexOf(id) { for (let i=0; i<count; ++i) if (registry[i].id === id) return i; return -1 }
    function canSwipe(x,y) {
        let item = navigator
        for (let depth=0; item && depth<64; ++depth) {
            if (item.blocksAppletSwipe === true) return false
            const p = item.mapFromItem(navigator,x,y)
            item = item.childAt(p.x,p.y)
        }
        return true
    }
    function prepare(step) { direction=step; incomingIndex=wrap(currentIndex+step) }
    function animateTo(destination, commit, why) {
        dragging=false; commitMove=commit; reason=why; busy=true
        slide.to=destination
        if (transitionDuration <= 0) { offset=destination; complete() }
        else slide.start()
    }
    function navigate(step, why) {
        if (busy || dragging || count<2 || !enabled) return false
        prepare(step<0 ? -1 : 1)
        animateTo(-direction*width,true,why || "swipe"); return true
    }
    function showApplet(id, why) {
        const index=indexOf(id)
        if (index<0 || !enabled) return false
        if (busy || dragging) { pendingId=id; pendingReason=why || "automatic"; return false }
        if (index===currentIndex) return true
        const forward=wrap(index-currentIndex)
        direction=forward <= count-forward ? 1 : -1
        incomingIndex=index
        animateTo(-direction*width,true,why || "automatic"); return true
    }
    function complete() {
        const previous=currentId
        const changedPage=commitMove && incomingIndex>=0
        if (changedPage) currentIndex=incomingIndex
        incomingIndex=-1; offset=0; busy=false
        selectedId=currentId
        if (changedPage) appletChanged(previous,currentId,reason)
        if (changedPage && reason === "swipe" && pendingReason === "automatic") pendingId=""
        if (pendingId) {
            const id=pendingId, why=pendingReason; pendingId=""
            Qt.callLater(function() { navigator.showApplet(id,why) })
        }
    }
    function finishDrag() {
        if (!dragging) return
        const intentional=Math.abs(offset)>=swipeDistance && Math.abs(offset)>Math.abs(verticalTravel)*1.2
        animateTo(intentional ? -direction*width : 0,intentional,"swipe")
    }
    onRegistryChanged: {
        slide.stop(); busy=false; dragging=false; incomingIndex=-1; offset=0; pendingId=""
        const retained=indexOf(selectedId)
        currentIndex=retained>=0 ? retained : 0
    }
    onEnabledChanged: if (!enabled && dragging) { dragging=false; offset=0; incomingIndex=-1 }

    Repeater {
        model: navigator.registry
        Loader {
            id: slot
            required property int index
            required property var modelData
            objectName: "applet-" + modelData.id
            property bool visited: false
            property bool foreground: navigator.visible && navigator.enabled && index===navigator.currentIndex && !navigator.busy
            width: navigator.width; height: navigator.height
            x: index===navigator.currentIndex ? navigator.offset : navigator.offset + navigator.direction*navigator.width
            visible: index===navigator.currentIndex || index===navigator.incomingIndex
            active: visible || (visited && modelData.keepAlive !== false)
            function load() { if (active && source.toString()==="") setSource(modelData.source,modelData.properties || {}) }
            function lifecycle() {
                if (!item) return
                if ("appletVisible" in item) item.appletVisible=foreground
                if (foreground && typeof item.onActivated === "function") item.onActivated()
                if (!foreground && typeof item.onDeactivated === "function") item.onDeactivated()
            }
            onActiveChanged: load()
            Component.onCompleted: load()
            onLoaded: { visited=true; lifecycle() }
            onForegroundChanged: lifecycle()
        }
    }
    PointHandler {
        acceptedButtons: Qt.LeftButton
        onActiveChanged: if (active) { navigator.verticalTravel=0; navigator.pointerAllowed=navigator.canSwipe(point.pressPosition.x,point.pressPosition.y) }
        onPointChanged: if (active) navigator.verticalTravel=point.position.y-point.pressPosition.y
    }
    DragHandler {
        id: swipe
        target: null
        acceptedButtons: Qt.LeftButton
        enabled: navigator.enabled && navigator.count>1 && !navigator.busy && navigator.pointerAllowed
        dragThreshold: 14
        xAxis.enabled: true; yAxis.enabled: false
        onActiveChanged: {
            if (active) navigator.dragging=true
            else navigator.finishDrag()
        }
        onActiveTranslationChanged: {
            if (!active || !navigator.dragging) return
            const delta=activeTranslation.x
            navigator.prepare(delta<0 ? 1 : -1)
            navigator.offset=Math.max(-navigator.width,Math.min(navigator.width,delta))
        }
    }
    NumberAnimation {
        id: slide; target: navigator; property: "offset"
        duration: navigator.transitionDuration; easing.type: Easing.OutCubic
        onFinished: navigator.complete()
    }
}
