import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import Slideshow

// Searchable "<number>. <filename>" list of the playback order. The search is the
// controller's filter, so playback stays within the results.
Rectangle {
    id: panel

    required property PlaybackController controller
    required property ProfileSettings settings
    readonly property Playlist playlist: controller.playlist
    property bool userScrolled: false
    property bool autoScrolling: false
    readonly property bool menuOpen: itemMenu.visible

    function showItemMenu(path) {
        itemMenu.path = path
        itemMenu.popup()
    }

    // By playlistSearchScope, in the order of Enums.PlaylistSearchScope.
    readonly property var searchScopes: [
        {icon: "view-list-tree", placeholder: "Search", tooltip: "Searching the full path"},
        {icon: "text-x-generic", placeholder: "Search file names", tooltip: "Searching file names only"},
        {icon: "folder", placeholder: "Search subfolders", tooltip: "Searching subfolders only"}
    ]

    // Applies the typed search, then the optional change, while the list follows the
    // current item.
    function applySearch(change) {
        autoScrolling = true
        controller.filter = search.text
        if (change) {
            change()
        }
        autoScrolling = false
    }

    // Applies the typed search at once, then change, which alters how it matches.
    function changeSearch(change) {
        filterDelay.stop()
        applySearch(change)
    }

    // Toggle beside the search field, as tall and wide as the field is tall.
    component PanelToggle: ToolButton {
        id: toggle
        Layout.preferredHeight: search.height
        Layout.preferredWidth: search.height
        font.bold: true
        // Not checkable: checked is bound to the state, so it follows other screens' toggles too.
        readonly property color ink: checked ? Kirigami.Theme.highlightedTextColor : Kirigami.Theme.textColor
        // Drawn by hand: the desktop style's flat button is hard to see as a toggle.
        contentItem: Item {
            Text {
                anchors.fill: parent
                visible: toggle.icon.name === ""
                text: toggle.text
                font: toggle.font
                color: toggle.ink
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
            Kirigami.Icon {
                anchors.centerIn: parent
                width: Kirigami.Units.iconSizes.small
                height: width
                visible: toggle.icon.name !== ""
                source: toggle.icon.name
                isMask: true
                color: toggle.ink
            }
        }
        background: Rectangle {
            readonly property color ink: Kirigami.Theme.textColor
            radius: 4
            color: toggle.checked ? Kirigami.Theme.highlightColor
                 : Qt.rgba(ink.r, ink.g, ink.b, toggle.down ? 0.25 : toggle.hovered ? 0.15 : 0.06)
            opacity: toggle.checked && toggle.down ? 0.75 : 1
            border.color: toggle.checked ? Kirigami.Theme.highlightColor : Qt.rgba(ink.r, ink.g, ink.b, 0.45)
            border.width: 1
        }
        ToolTip.visible: hovered
        ToolTip.delay: 600
    }

    // Plays row, at once unless a double click has an action: then after the double
    // click interval, so jumping and scrolling don't move the item from under the
    // second click.
    function itemClicked(row) {
        if (settings.playlistDoubleClick === Enums.PlaylistDoubleClick.Nothing) {
            controller.jumpTo(row)
        } else {
            clickDelay.row = row
            clickDelay.restart()
        }
    }

    function itemDoubleClicked(path) {
        clickDelay.stop()
        if (settings.playlistDoubleClick === Enums.PlaylistDoubleClick.ShowInFileManager) {
            App.revealFile(path)
        } else if (settings.playlistDoubleClick === Enums.PlaylistDoubleClick.OpenWithDefaultApplication) {
            App.openFile(path)
        }
    }

    function scrollToCurrent() {
        if (userScrolled) {
            return
        }
        const row = playlist.filteredRow(controller.currentRow)
        if (row >= 0) {
            autoScrolling = true
            list.positionViewAtIndex(row, ListView.Center)
            autoScrolling = false
        }
    }

    // Breeze's view colors, by playlistTheme in the order of Enums.PlaylistTheme: none
    // for System, then Light and Dark.
    readonly property var schemes: [null, {
            background: "#ffffff", text: "#232629", disabledText: "#707d8a", negativeText: "#da4453",
            highlight: "#3daee9", highlightedText: "#ffffff"
        }, {
            background: "#141618", text: "#fcfcfc", disabledText: "#a1a9b1", negativeText: "#da4453",
            highlight: "#3daee9", highlightedText: "#fcfcfc"
        }]
    readonly property var scheme: schemes[settings.playlistTheme] ?? null

    // The system color scheme, or a fixed Breeze one; the search field follows it too.
    // Undefined resets a color to the system one.
    Kirigami.Theme.colorSet: Kirigami.Theme.View
    Kirigami.Theme.inherit: false
    Kirigami.Theme.backgroundColor: scheme ? scheme.background : undefined
    Kirigami.Theme.alternateBackgroundColor: scheme ? scheme.background : undefined
    Kirigami.Theme.textColor: scheme ? scheme.text : undefined
    Kirigami.Theme.disabledTextColor: scheme ? scheme.disabledText : undefined
    Kirigami.Theme.negativeTextColor: scheme ? scheme.negativeText : undefined
    Kirigami.Theme.highlightColor: scheme ? scheme.highlight : undefined
    Kirigami.Theme.highlightedTextColor: scheme ? scheme.highlightedText : undefined
    Kirigami.Theme.hoverColor: scheme ? scheme.highlight : undefined
    Kirigami.Theme.focusColor: scheme ? scheme.highlight : undefined
    // Background of the panel and of the search field, at the playlist opacity.
    readonly property color translucentBackground: Qt.rgba(Kirigami.Theme.backgroundColor.r, Kirigami.Theme.backgroundColor.g,
                                                           Kirigami.Theme.backgroundColor.b, settings.playlistOpacity)
    color: translucentBackground
    border.color: Qt.rgba(Kirigami.Theme.textColor.r, Kirigami.Theme.textColor.g, Kirigami.Theme.textColor.b, 0.2)
    radius: 8

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 6

        RowLayout {
            spacing: 4

            TextField {
                id: search
                Layout.fillWidth: true
                // The desktop style pins text fields to the system colors; take the panel's.
                Kirigami.Theme.inherit: true
                placeholderText: panel.searchScopes[panel.settings.playlistSearchScope].placeholder
                                 + (panel.controller.filterRegex ? " (regular expression)" : "")
                color: panel.controller.filterValid ? Kirigami.Theme.textColor : Kirigami.Theme.negativeTextColor
                // Not bound: typing leads the filter by the typing delay. The Connections
                // below copy in changes made elsewhere.
                Component.onCompleted: text = panel.controller.filter
                onTextEdited: filterDelay.restart()
                // Clears the field too: when the filter is already empty, setting it
                // changes nothing, and the typing delay would apply the text later.
                Keys.onEscapePressed: {
                    filterDelay.stop()
                    text = ""
                    panel.controller.filter = ""
                }
                // Drawn by hand: Breeze paints fields opaque, and this one fades with the
                // panel while its text stays solid.
                background: Rectangle {
                    readonly property color ink: Kirigami.Theme.textColor
                    radius: 3
                    color: panel.translucentBackground
                    border.width: 1
                    border.color: search.activeFocus ? Kirigami.Theme.focusColor
                                : Qt.rgba(ink.r, ink.g, ink.b, search.hovered ? 0.5 : 0.3)
                }
            }

            PanelToggle {
                text: ".*"
                checked: panel.controller.filterRegex
                onClicked: panel.changeSearch(() => panel.controller.filterRegex = !panel.controller.filterRegex)
                ToolTip.text: "Use regular expression"
            }

            PanelToggle {
                readonly property var scope: panel.searchScopes[panel.settings.playlistSearchScope]
                icon.name: scope.icon
                // Lit while the search leaves part of the path out.
                checked: panel.settings.playlistSearchScope !== Enums.PlaylistSearchScope.FullPath
                onClicked: panel.changeSearch(() => panel.settings.playlistSearchScope = (panel.settings.playlistSearchScope + 1) % panel.searchScopes.length)
                ToolTip.text: scope.tooltip + " (click to switch)"
            }

            PanelToggle {
                icon.name: panel.settings.mute ? "audio-volume-muted" : "audio-volume-high"
                // Lit while muted, like the search toggles are lit while they change the search.
                checked: panel.settings.mute
                onClicked: panel.settings.mute = !panel.settings.mute
                ToolTip.text: panel.settings.mute ? "Unmute" : "Mute"
            }
        }

        // Position in the queue playback follows: the search results, or the whole
        // playlist when the search matches nothing.
        Text {
            readonly property bool all: list.count === 0
            readonly property int total: all ? panel.playlist.count : list.count
            readonly property int index: {
                // filteredRow isn't notifiable; reading the search makes a new one re-run this.
                const searchDeps = [panel.controller.filter, panel.controller.filterRegex, panel.settings.playlistSearchScope]
                const row = panel.controller.currentRow
                return (all ? row : panel.playlist.filteredRow(row)) + 1
            }

            text: "(" + (index > 0 ? index : "–") + "/" + total + ")"
            color: Kirigami.Theme.textColor
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            reuseItems: true
            boundsBehavior: Flickable.StopAtBounds
            model: panel.playlist.filtered
            ScrollBar.vertical: ScrollBar {}

            onContentYChanged: {
                if (!panel.autoScrolling && (moving || dragging)) {
                    panel.userScrolled = true
                    resumeAutoScroll.restart()
                }
            }
            onCountChanged: Qt.callLater(panel.scrollToCurrent)

            delegate: Rectangle {
                id: row
                required property int number
                required property string name
                required property string relativePath
                required property string path
                required property bool current
                required property bool bad

                width: ListView.view.width - 10
                height: 24
                radius: 4
                color: current ? Kirigami.Theme.highlightColor
                     : mouse.containsMouse ? Qt.rgba(Kirigami.Theme.textColor.r, Kirigami.Theme.textColor.g, Kirigami.Theme.textColor.b, 0.12) : "transparent"

                Text {
                    anchors.fill: parent
                    anchors.leftMargin: 6
                    anchors.rightMargin: 6
                    verticalAlignment: Text.AlignVCenter
                    text: row.number + ". " + row.name
                    elide: Text.ElideMiddle
                    color: row.bad ? Kirigami.Theme.disabledTextColor : row.current ? Kirigami.Theme.highlightedTextColor : Kirigami.Theme.textColor
                    font.bold: row.current
                    font.strikeout: row.bad
                }

                MouseArea {
                    id: mouse
                    anchors.fill: parent
                    hoverEnabled: true
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    onClicked: event => {
                        if (event.button === Qt.RightButton) {
                            panel.showItemMenu(row.path)
                        } else {
                            panel.itemClicked(row.number - 1)
                        }
                    }
                    onDoubleClicked: event => {
                        if (event.button === Qt.LeftButton && panel.settings.playlistDoubleClick !== Enums.PlaylistDoubleClick.Nothing) {
                            panel.itemDoubleClicked(row.path)
                        } else {
                            // Taken as a second single click.
                            event.accepted = false
                        }
                    }
                }

                ToolTip.visible: mouse.containsMouse && !panel.menuOpen
                ToolTip.delay: 600
                ToolTip.text: row.relativePath
            }
        }
    }

    Menu {
        id: itemMenu
        property string path

        MenuItem {
            text: "Show in File Manager"
            icon.name: "document-open-folder"
            onTriggered: App.revealFile(itemMenu.path)
        }

        MenuItem {
            text: "Open with Default Application"
            icon.name: "document-open"
            onTriggered: App.openFile(itemMenu.path)
        }
    }

    Timer {
        id: clickDelay
        property int row: -1
        interval: Qt.styleHints.mouseDoubleClickInterval
        onTriggered: panel.controller.jumpTo(row)
    }

    Timer {
        id: filterDelay
        interval: 150
        onTriggered: panel.applySearch()
    }

    // Auto-scrolling resumes a while after the user scrolls by hand.
    Timer {
        id: resumeAutoScroll
        interval: 5000
        onTriggered: {
            panel.userScrolled = false
            panel.scrollToCurrent()
        }
    }

    Connections {
        target: panel.controller
        function onCurrentChanged() { panel.scrollToCurrent() }
        // Another screen showing this profile changed the search.
        function onFilterChanged() {
            if (search.text !== panel.controller.filter) {
                search.text = panel.controller.filter
            }
            panel.scrollToCurrent()
        }
    }
}
