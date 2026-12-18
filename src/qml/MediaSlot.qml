import QtQuick
import Slideshow

// One of the two buffers of a screen: shows an item when it is the front slot,
// and preloads the next item while it is the back slot.
Item {
    id: slot

    required property PlaybackController controller
    required property ProfileSettings settings
    property bool primary: false
    property bool front: false
    property string source
    property int kind: Enums.MediaKind.None
    property string path
    property bool hasVideo: false

    readonly property Item media: kind === Enums.MediaKind.Video ? video.item : loader.item
    readonly property bool ready: media ? media.ready === true : false
    readonly property bool failed: media ? media.failed === true : false
    // By scaleMode.
    readonly property int fillMode: [Image.PreserveAspectCrop, Image.PreserveAspectFit, Image.Stretch][settings.scaleMode]

    function load(newUrl, newKind, newPath) {
        source = ""
        slot.kind = newKind
        slot.path = newPath
        if (newKind === Enums.MediaKind.Video) {
            hasVideo = true
        }
        source = newUrl
    }

    function prepareSection() {
        if (kind === Enums.MediaKind.Video && video.item && video.item.loaded) {
            video.item.prepareSection(controller.sectionStart(path), front)
        }
    }

    visible: front

    Loader {
        id: loader
        anchors.fill: parent
        active: slot.source !== "" && slot.kind !== Enums.MediaKind.Video && slot.width > 0
        sourceComponent: slot.kind === Enums.MediaKind.Animated ? animatedComponent : imageComponent
    }

    // Kept once created: a player per file would be a new libmpv instance per file,
    // and their GPU memory isn't given back when they are destroyed.
    Loader {
        id: video
        anchors.fill: parent
        active: slot.hasVideo && slot.width > 0
        visible: slot.kind === Enums.MediaKind.Video
        sourceComponent: videoComponent
    }

    Component {
        id: imageComponent
        Image {
            readonly property bool ready: status === Image.Ready
            readonly property bool failed: status === Image.Error
            // MediaImageProvider decodes at screen size for the scale mode, so big photos
            // stay small in memory, and loads in parallel with the other slots.
            source: "image://media/" + slot.settings.scaleMode + "/" + encodeURIComponent(slot.path)
            asynchronous: true
            cache: false
            fillMode: slot.fillMode
            sourceSize: Qt.size(slot.width, slot.height)
        }
    }

    Component {
        id: animatedComponent
        AnimatedImage {
            readonly property bool ready: status === Image.Ready
            readonly property bool failed: status === Image.Error
            source: slot.source
            cache: false
            autoTransform: true
            fillMode: slot.fillMode
            playing: slot.front
            paused: !slot.controller.animationsRunning
        }
    }

    Component {
        id: videoComponent
        MpvVideo {
            readonly property bool ready: loaded
            source: slot.kind === Enums.MediaKind.Video ? slot.source : ""
            paused: !loaded || !slot.front || !slot.controller.animationsRunning
            // Audio from the primary screen only, so mirrored screens don't echo.
            muted: !slot.front || !slot.primary || slot.settings.mute
            volume: slot.settings.volume
            scaleMode: slot.settings.scaleMode
            background: slot.settings.letterboxColor
            onDurationReported: ms => slot.controller.reportLoopLength(slot.path, ms)
        }
    }
}
