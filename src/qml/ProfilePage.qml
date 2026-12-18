import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import Slideshow

// Everything one profile shows: its folders, timing, smart duration, scaling, video,
// filename, playlist and edge controls, and its settings file. Each control writes its setting directly.
QQC2.ScrollView {
    id: page

    required property Profile profile
    readonly property ProfileSettings s: profile.settings

    contentWidth: availableWidth

    ColumnLayout {
        width: page.availableWidth
        spacing: Kirigami.Units.largeSpacing

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            Layout.margins: Kirigami.Units.largeSpacing
            type: Kirigami.MessageType.Error
            text: page.profile.folderError
            visible: page.profile.folderError !== ""
        }

        Kirigami.FormLayout {
            Layout.fillWidth: true

            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: "Library"
            }

            FormColumn {
                Kirigami.FormData.label: "Folders:"
                Kirigami.FormData.labelAlignment: Qt.AlignTop
                Layout.fillWidth: true

                Repeater {
                    model: page.s.folders
                    RowLayout {
                        required property string modelData
                        required property int index
                        Layout.fillWidth: true
                        QQC2.Label {
                            Layout.fillWidth: true
                            Layout.minimumWidth: Kirigami.Units.gridUnit * 12
                            text: modelData
                            elide: Text.ElideMiddle
                        }
                        QQC2.ToolButton {
                            icon.name: "list-remove"
                            onClicked: page.profile.removeFolder(index)
                            QQC2.ToolTip.text: "Remove this folder"
                            QQC2.ToolTip.visible: hovered
                        }
                    }
                }

                QQC2.Label {
                    text: "No folders yet"
                    visible: page.s.folders.length === 0
                    opacity: 0.7
                }

                QQC2.Button {
                    icon.name: "list-add"
                    text: "Add Folder…"
                    onClicked: folderDialog.open()
                }
            }

            SettingCheckBox {
                text: "Include subfolders"
                key: "includeSubfolders"
            }

            RowLayout {
                QQC2.Button {
                    icon.name: "view-refresh"
                    text: "Rescan"
                    onClicked: page.profile.rescan()
                }
                QQC2.Button {
                    icon.name: "media-playlist-shuffle"
                    text: "Reshuffle"
                    onClicked: page.profile.reshuffle()
                }
                QQC2.BusyIndicator {
                    Layout.preferredHeight: Kirigami.Units.iconSizes.medium
                    Layout.preferredWidth: Layout.preferredHeight
                    running: page.profile.scanning
                    visible: running
                }
                QQC2.Label {
                    text: page.profile.scanning ? "Scanning…" : page.profile.libraryCount + " files"
                }
            }

            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: "Playback"
            }

            RowLayout {
                Kirigami.FormData.label: "Show each item for:"
                SettingSpinBox {
                    from: 1
                    to: 86400
                    key: "durationSec"
                }
                QQC2.Label { text: "seconds" }
            }

            SettingCheckBox {
                text: "Freeze animations and videos while paused"
                key: "freezeAnimationsOnPause"
            }

            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: "Display"
            }

            QQC2.ComboBox {
                Kirigami.FormData.label: "Scaling:"
                model: ["Cover", "Fit", "Stretch"]
                currentIndex: page.s.scaleMode
                onActivated: index => page.s.scaleMode = index
            }

            ColorRow {
                Kirigami.FormData.label: "Letterbox color:"
                enabled: page.s.scaleMode === Enums.ScaleMode.Fit
                key: "letterboxColor"
            }

            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: "Smart duration"
            }

            SettingCheckBox {
                text: "Show animations and videos for one full loop"
                key: "smartDuration"
            }

            SettingCheckBox {
                text: "Round short loops up to whole loops"
                enabled: page.s.smartDuration
                key: "roundUpToLoops"
            }

            RowLayout {
                Kirigami.FormData.label: "Maximum duration:"
                enabled: page.s.smartDuration
                SettingSpinBox {
                    from: 1
                    to: 86400
                    key: "maxDurationSec"
                }
                QQC2.Label { text: "seconds" }
            }

            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: "Video"
            }

            SettingCheckBox {
                text: "Play MP4 and WebM videos"
                key: "videoEnabled"
            }

            SettingCheckBox {
                text: "Play random sections of long videos"
                enabled: page.s.videoEnabled
                key: "randomVideoSections"
                QQC2.ToolTip.visible: hovered
                QQC2.ToolTip.text: "Pick a random start when the video is longer than its slideshow duration."
            }

            SettingCheckBox {
                text: "Mute"
                enabled: page.s.videoEnabled
                key: "mute"
            }

            QQC2.Slider {
                Kirigami.FormData.label: "Volume:"
                enabled: page.s.videoEnabled && !page.s.mute
                from: 0
                to: 100
                stepSize: 1
                value: page.s.volume
                onMoved: page.s.volume = value
            }

            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: "Playlist"
            }

            SettingCheckBox {
                text: "Show the playlist"
                key: "playlistVisible"
            }

            QQC2.ComboBox {
                Kirigami.FormData.label: "Corner:"
                model: ["Top left", "Top right", "Bottom left", "Bottom right"]
                currentIndex: page.s.playlistCorner
                onActivated: index => page.s.playlistCorner = index
            }

            RowLayout {
                Kirigami.FormData.label: "Size:"
                SettingSpinBox {
                    from: 160
                    to: 4000
                    stepSize: 10
                    key: "playlistWidth"
                }
                QQC2.Label { text: "×" }
                SettingSpinBox {
                    from: 120
                    to: 4000
                    stepSize: 10
                    key: "playlistHeight"
                }
            }

            RowLayout {
                Kirigami.FormData.label: "Margins:"
                SettingSpinBox {
                    from: 0
                    to: 2000
                    key: "playlistMarginX"
                }
                QQC2.Label { text: "×" }
                SettingSpinBox {
                    from: 0
                    to: 2000
                    key: "playlistMarginY"
                }
            }

            QQC2.ComboBox {
                Kirigami.FormData.label: "Colors:"
                model: ["System", "Light", "Dark"]
                currentIndex: page.s.playlistTheme
                onActivated: index => page.s.playlistTheme = index
            }

            QQC2.Slider {
                Kirigami.FormData.label: "Opacity:"
                from: 0.1
                to: 1
                value: page.s.playlistOpacity
                onMoved: page.s.playlistOpacity = value
            }

            QQC2.ComboBox {
                Kirigami.FormData.label: "Double-click:"
                model: ["Nothing", "Show in File Manager", "Open with Default Application"]
                currentIndex: page.s.playlistDoubleClick
                onActivated: index => page.s.playlistDoubleClick = index
            }

            QQC2.ComboBox {
                Kirigami.FormData.label: "Search:"
                model: ["Full path", "File names only", "Subfolders only"]
                currentIndex: page.s.playlistSearchScope
                onActivated: index => page.s.playlistSearchScope = index
            }

            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: "Filename"
            }

            SettingCheckBox {
                text: "Show the current filename in the top right corner"
                key: "titleVisible"
            }

            QQC2.ComboBox {
                Kirigami.FormData.label: "Show:"
                enabled: page.s.titleVisible
                model: ["Always", "When the pointer is near"]
                currentIndex: page.s.titleShowOnHover ? 1 : 0
                onActivated: index => page.s.titleShowOnHover = index === 1
            }

            QQC2.ComboBox {
                Kirigami.FormData.label: "Font:"
                enabled: page.s.titleVisible
                model: ["System font"].concat(Qt.fontFamilies())
                currentIndex: page.s.titleFontFamily === "" ? 0 : Math.max(0, model.indexOf(page.s.titleFontFamily))
                onActivated: index => page.s.titleFontFamily = index === 0 ? "" : model[index]
            }

            RowLayout {
                Kirigami.FormData.label: "Margins:"
                enabled: page.s.titleVisible
                QQC2.Label { text: "Top" }
                SettingSpinBox {
                    from: 0
                    to: 2000
                    key: "titleMarginTop"
                }
                QQC2.Label { text: "Right" }
                SettingSpinBox {
                    from: 0
                    to: 2000
                    key: "titleMarginRight"
                }
            }

            RowLayout {
                Kirigami.FormData.label: "Text size:"
                enabled: page.s.titleVisible
                SettingSpinBox {
                    from: 6
                    to: 400
                    key: "titleFontSize"
                }
                QQC2.Label { text: "px" }
            }

            ColorRow {
                Kirigami.FormData.label: "Fill color:"
                enabled: page.s.titleVisible
                key: "titleColor"
            }

            RowLayout {
                Kirigami.FormData.label: "Border:"
                enabled: page.s.titleVisible
                SettingCheckBox {
                    key: "titleOutline"
                }
                ColorRow {
                    enabled: page.s.titleOutline
                    key: "titleOutlineColor"
                }
            }

            SettingCheckBox {
                text: "Drop shadow"
                enabled: page.s.titleVisible
                key: "titleShadow"
            }

            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: "Edge controls"
            }

            RowLayout {
                Kirigami.FormData.label: "Edges:"
                SettingCheckBox { text: "Top"; key: "edgeTop" }
                SettingCheckBox { text: "Bottom"; key: "edgeBottom" }
                SettingCheckBox { text: "Left"; key: "edgeLeft" }
                SettingCheckBox { text: "Right"; key: "edgeRight" }
            }

            RowLayout {
                Kirigami.FormData.label: "Hover strip width:"
                SettingSpinBox {
                    from: 2
                    to: 64
                    key: "edgeStripWidth"
                }
                QQC2.Label { text: "px" }
            }

            RowLayout {
                Kirigami.FormData.label: "Hide after:"
                SettingSpinBox {
                    from: 0
                    to: 10000
                    stepSize: 100
                    key: "edgeHideDelayMs"
                }
                QQC2.Label { text: "ms" }
            }

            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: "Settings File"
            }

            QQC2.Label {
                Layout.fillWidth: true
                Layout.preferredWidth: Kirigami.Units.gridUnit * 18
                wrapMode: Text.WordWrap
                text: page.profile.isDefault
                      ? "Save this tab's settings to a file, or apply a settings file to all screens."
                      : "Save this screen's settings to a file, or apply a settings file to this screen only."
            }

            SettingsFileButtons {
                target: page.profile
            }
        }
    }

    FolderDialog {
        id: folderDialog
        onAccepted: page.profile.addFolder(selectedFolder)
    }

    // A check box for the boolean setting named key.
    component SettingCheckBox: QQC2.CheckBox {
        required property string key
        checked: page.s[key]
        onToggled: page.s[key] = checked
        Component.onCompleted: if (!(key in page.s)) console.warn("No profile setting named", key)
    }

    // A typable spin box for the integer setting named key.
    component SettingSpinBox: QQC2.SpinBox {
        required property string key
        editable: true
        value: page.s[key]
        onValueModified: page.s[key] = value
        Component.onCompleted: if (!(key in page.s)) console.warn("No profile setting named", key)
    }

    // A swatch of the color setting named key and a button that changes it.
    component ColorRow: RowLayout {
        id: colorRow
        required property string key
        Rectangle {
            implicitWidth: Kirigami.Units.gridUnit * 2
            implicitHeight: Kirigami.Units.gridUnit
            color: page.s[colorRow.key]
            border.color: Kirigami.Theme.textColor
            radius: 3
        }
        QQC2.Button {
            text: "Choose…"
            onClicked: {
                colorDialog.key = colorRow.key
                colorDialog.selectedColor = page.s[colorRow.key]
                colorDialog.open()
            }
        }
    }

    ColorDialog {
        id: colorDialog
        property string key
        onAccepted: page.s[key] = selectedColor
    }
}
