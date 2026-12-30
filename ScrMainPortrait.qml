import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtCore

ColumnLayout {
    id: portraitRoot
    property alias board: board
    property alias messages: messages
    property alias cube: cube
    property real btnRatioX: -1
    property real btnRatioY: -1

    anchors.fill: parent

    Settings {
        id: portraitSettings
        category: "ScrMainPortrait"
        property alias btnRatioX: portraitRoot.btnRatioX
        property alias btnRatioY: portraitRoot.btnRatioY
    }

    function positionButton() {
        if (portraitRoot.width <= 0 || portraitRoot.height <= 0)
            return
        var maxX = Math.max(0, portraitRoot.width - actionButton.width)
        var maxY = Math.max(0, portraitRoot.height - actionButton.height)
        if (btnRatioX < 0 || btnRatioY < 0) {
            actionButton.x = Math.max(0, portraitRoot.width - actionButton.width - 10)
            actionButton.y = Math.max(0, footerBar.parent.y - actionButton.height / 2)
        } else {
            actionButton.x = Math.max(0, Math.min(maxX, btnRatioX * portraitRoot.width))
            actionButton.y = Math.max(0, Math.min(maxY, btnRatioY * portraitRoot.height))
        }
    }

    function saveButtonPos() {
        if (portraitRoot.width > 0 && portraitRoot.height > 0) {
            btnRatioX = actionButton.x / portraitRoot.width
            btnRatioY = actionButton.y / portraitRoot.height
        }
    }

    onWidthChanged: positionButton()
    onHeightChanged: positionButton()
    Component.onCompleted: Qt.callLater(positionButton)

    component LongMenuItem: MenuItem {
        onImplicitWidthChanged: {
            if (menu.contentWidth < implicitWidth)
                menu.contentWidth = implicitWidth + 12
        }
    }

    ToolBar {
        id: toolBar
        Layout.margins: 6
        Layout.fillWidth: true
        background: Rectangle { color: "transparent" }
        RowLayout {
            spacing: 12
            anchors.fill: parent
            ToolbarButton {
                id: btnNewGame
                action: acNewGame
                size: 38
                text: ""
            }
            ToolbarButton {
                id: btnNextPlayer
                action: acNextPlayer
                size: 38
                text: ""
            }
            ToolbarButton {
                id: btnChallenge
                action: acChallenge
                size: 38
                text: ""
            }
            ToolbarButton {
                id: btnComputeMove
                action: acComputeMove
                size: 38
                text: ""
            }
            Row {
                id: spinner
                property int max: GamePlay.computeResults
                property int value: 0
                property string editedText: ""
                property bool isStepping: false

                function commitText() {
                    if (editedText === "")
                        return
                    var raw = editedText
                    editedText = ""
                    var parsed = parseInt(raw, 10)
                    if (!isNaN(parsed))
                        value = Math.max(0, Math.min(max, parsed))
                    tiSpinBox.text = Qt.binding(function() { return String(spinner.value) })
                }

                onMaxChanged: {
                    editedText = ""
                    value = 0
                }
                onValueChanged: if (!isStepping) GamePlay.placeBestMove(spinner.value)

                ToolbarButton {
                    id: tbSpinBoxDown
                    size: 38
                    text: ""
                    focusPolicy: Qt.NoFocus
                    enabled: tiSpinBox.enabled && (spinner.editedText !== "" || spinner.value > 0)
                    onClicked: {
                        spinner.isStepping = true
                        spinner.commitText()
                        spinner.isStepping = false
                        if (spinner.value > 0)
                            spinner.value--
                    }
                    icon.source: "qrc:///resources/down.png"
                }
                TextInput {
                    id: tiSpinBox
                    enabled: (GamePlay.isRunning || GamePlay.isHistory) && (spinner.max > 0)
                    width: 50
                    height: 38
                    font.pixelSize: 20
                    font.weight: Font.Bold
                    color: tbSpinBoxDown.icon.color
                    selectionColor: config.myPalette.highlight
                    selectedTextColor: config.myPalette.highlightedText
                    text: String(spinner.value)
                    horizontalAlignment: Qt.AlignHCenter
                    verticalAlignment: Qt.AlignVCenter
                    inputMethodHints: Qt.ImhDigitsOnly
                    validator: IntValidator { bottom: 0; top: spinner.max }
                    selectByMouse: true
                    onActiveFocusChanged: if (activeFocus) selectAll()
                    onTextEdited: spinner.editedText = text
                    onEditingFinished: spinner.commitText()
                }
                ToolbarButton {
                    id: tbSpinBoxUp
                    size: 38
                    text: ""
                    focusPolicy: Qt.NoFocus
                    enabled: tiSpinBox.enabled && (spinner.editedText !== "" || spinner.value < spinner.max)
                    onClicked: {
                        spinner.isStepping = true
                        spinner.commitText()
                        spinner.isStepping = false
                        if (spinner.value < spinner.max)
                            spinner.value++
                    }
                    icon.source: "qrc:///resources/up.png"
                }
            }
            Rectangle { // dummy spacer
                Layout.fillWidth: true
                color: "transparent"
            }
        }
    }

    SplitView {
        id: portraitSplit
        orientation: Qt.Vertical
        Layout.fillHeight: true
        Layout.fillWidth: true

        SwipeView {
            id: swipeView
            SplitView.fillHeight: true
            SplitView.minimumHeight: 150
            currentIndex: footerBar.currentIndex
            interactive: false // touch-move should rotate the cube

            Item { ScrBoard { id: board /* ; showScores: false */ } }
            ScrCube { id: cube; visible: GamePlay.is3D }
            ScrMessages { id: messages }
            ScrGameCourse { id: statistics }
            ScrPlayers { id: players; visible: GamePlay.isConnected }
        }

        Flickable {
            id: portraitScoresFlickable
            visible: GamePlay.numberOfPlayers > 0
            clip: true
            contentWidth: width
            contentHeight: portraitScores.implicitHeight + 4
            flickableDirection: Flickable.VerticalFlick
            boundsBehavior: Flickable.StopAtBounds

            SplitView.preferredHeight: portraitScores.implicitHeight + 4
            SplitView.minimumHeight: 36

            function fitScoresHeight() {
                if (GamePlay.numberOfPlayers > 0 && portraitScores.implicitHeight > 0) {
                    var targetHeight = portraitScores.implicitHeight + 4
                    portraitScoresFlickable.SplitView.preferredHeight = targetHeight
                    portraitScoresFlickable.height = targetHeight
                }
            }

            Connections {
                target: portraitScores
                function onImplicitHeightChanged() { Qt.callLater(portraitScoresFlickable.fitScoresHeight) }
            }

            Connections {
                target: GamePlay
                function onNumberOfPlayersChanged() { Qt.callLater(portraitScoresFlickable.fitScoresHeight) }
            }

            ScrollBar.vertical: ScrollBar {
                id: portraitScoresVBar
                policy: portraitScoresFlickable.contentHeight > portraitScoresFlickable.height
                        ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff
            }

            ScrPlayerScores {
                id: portraitScores
                width: portraitScoresFlickable.width - (portraitScoresVBar.visible ? portraitScoresVBar.width : 0)
            }
        }
    }

    RowLayout {
        id: footerRow
        Layout.fillWidth: true
        spacing: 4

        TabBar {
            id: footerBar
            Layout.fillWidth: true
            // rightPadding: actionButton.width + 14
            currentIndex: swipeView.currentIndex
            onCurrentIndexChanged:
                if (currentIndex === 2) messages.newMessage = false
            TabButton {
                text: qsTr("Board")
                width: contentItem.implicitWidth + leftPadding + rightPadding
            }
            TabButton {
                text: qsTr("Cube")
                visible: GamePlay.is3D
                width: visible ? contentItem.implicitWidth + leftPadding + rightPadding
                               : 0 // non-visible keeps empty space
                onVisibleChanged: visible ? "" : footerBar.setCurrentIndex(0)
            }
            TabButton {
                text: qsTr("Messages")
                width: contentItem.implicitWidth + leftPadding + 2*rightPadding
                indicator: Rectangle { // red dot on new messages
                    property int size: 5
                    width: size; height: size; radius: size
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.rightMargin: 2
                    anchors.topMargin: 2
                    color: "#FF0000"
                    visible: messages.newMessage && footerBar.currentIndex !== 2
                }
            }
            TabButton {
                text: qsTr("Game course")
                width: contentItem.implicitWidth + leftPadding + rightPadding
            }
            TabButton {
                text: qsTr("Players")
                width: contentItem.implicitWidth + leftPadding + rightPadding
                visible: GamePlay.isConnected
                onVisibleChanged: visible ? footerBar.setCurrentIndex(4) : footerBar.setCurrentIndex(0)
            }
        }
    }

    RoundButton {
        id: actionButton
        z: 10
        implicitWidth: 50
        implicitHeight: 50
        /* Layout.alignment: Qt.AlignRight
        Layout.topMargin: -50
        Layout.rightMargin: 10 */
        scale: dragHandler.isDragging ? 1.12 : 1.0
        opacity: dragHandler.isDragging ? 0.85 : 1.0
        display: AbstractButton.IconOnly
        icon.width: 32
        icon.height: 32
        icon.source: "qrc:///resources/hamburger.png"
        onPressed: contextMenu.popup()
        background: Rectangle {
            anchors.fill: parent
            radius: width / 2
            gradient: Gradient {
                GradientStop {
                    position: 1.0
                    color: "darkgreen"
                }
                GradientStop {
                    position: 0.0
                    color: "limegreen"
                }
            }
        }

        Menu {
            id: contextMenu
            LongMenuItem { action: acNewGame }
            LongMenuItem { action: acNextPlayer }
            LongMenuItem { action: acCambioSecco }
            LongMenuItem { action: acChallenge }
            LongMenuItem { action: acComputeMove }
            MenuSeparator { }
            LongMenuItem { action: acLoadGame }
            LongMenuItem { action: acSaveGame }
            MenuSeparator { }
            LongMenuItem { action: acDictionary }
            LongMenuItem { action: acNetwork; icon.source: "" }

            MenuSeparator { }
            LongMenuItem { action: acConfiguration }
            Menu {
                title: qsTr("View Mode")
                RadioButton {
                    action: acAutomaticView
                    visible: Qt.platform.os === "android"
                    implicitHeight: Qt.platform.os === "android" ? miLandscapeView.implicitHeight : 0
                }
                RadioButton { id: miLandscapeView; action: acLandscapeView }
                RadioButton { action: acPortraitView }
            }
            LongMenuItem {
                text: qsTr("Reset button position")
                enabled: portraitRoot.btnRatioX >= 0 || portraitRoot.btnRatioY >= 0
                onTriggered: {
                    portraitRoot.btnRatioX = -1
                    portraitRoot.btnRatioY = -1
                    portraitRoot.positionButton()
                }
            }
            LongMenuItem { action: acScoring }
            LongMenuItem { action: acAbout }
            MenuSeparator { }
            LongMenuItem { action: acExit }
        }

        MouseArea {
            id: dragHandler
            anchors.fill: parent
            property bool isDragging: false
            drag.target: isDragging ? actionButton : null
            drag.minimumX: 0
            drag.maximumX: portraitRoot.width - actionButton.width
            drag.minimumY: 0
            drag.maximumY: portraitRoot.height - actionButton.height
            onPressAndHold: isDragging = true
            onClicked: if (!isDragging) contextMenu.popup()
            onReleased: {
                if (isDragging) {
                    isDragging = false
                    portraitRoot.saveButtonPos()
                }
            }
        }
    }

    ScrStatusbar { id: footerBarPt }
}
