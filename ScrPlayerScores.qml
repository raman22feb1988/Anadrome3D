import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Column {
    id: root
    spacing: 4
    visible: GamePlay.numberOfPlayers > 0

    property real maxNameWidth: 0
    property real maxDigitsWidth: 0
    property string currentTurnScore: "0"
    property bool isLastTurn: false
    property int lastTurnPlayer: -1
    readonly property string turnLabel: root.isLastTurn ? qsTr("Last turn") : qsTr("This turn")

    Connections {
        target: GamePlay
        function onPlacedValueChanged(nValue) {
            root.currentTurnScore = (nValue !== "") ? nValue : "0"
            root.isLastTurn = false
            root.lastTurnPlayer = -1
        }
        function onCurrentMoveChanged() {
            if (GamePlay.numberOfPlayers > 0) {
                root.isLastTurn = true
                root.lastTurnPlayer = (GamePlay.currentPlayer + GamePlay.numberOfPlayers - 1) % GamePlay.numberOfPlayers
            }
        }
        function onIsRunningChanged() {
            if (!GamePlay.isRunning && GamePlay.numberOfPlayers > 0) {
                root.isLastTurn = true
                root.lastTurnPlayer = GamePlay.currentPlayer
            }
        }
    }

    function copyText(text) {
        clipboardHelper.text = text
        clipboardHelper.selectAll()
        clipboardHelper.copy()
    }

    function formatRowText(label, score, digits, suffixOverride = "") {
        // return label + "\t" + score + "\t(" + qsTr("%n digit(s)", "", digits) + ")"
        // return qsTr("%1\t%2\t(%n digit(s))", "", digits).arg(label).arg(score)
        // return label + "\t" + score + "\t(" + digits + (digits === 1 ? qsTr(" digit)") : qsTr(" digits)"))
        var countLabel = suffixOverride !== ""
                         ? suffixOverride
                         : (digits === 1 ? qsTr("%1 digit") : qsTr("%1 digits")).arg(digits)
        return label + "\t" + score + "\t(" + countLabel + ")"
    }

    function updateColumnWidths() {
        var nameWidth = currentTurnBox ? currentTurnBox.nameImplicitWidth : 0
        var digitsWidth = currentTurnBox ? currentTurnBox.digitsImplicitWidth : 0
        for (var i = 0; i < playerRepeater.count; i++) {
            var item = playerRepeater.itemAt(i)
            if (item) {
                nameWidth = Math.max(nameWidth, item.nameImplicitWidth)
                digitsWidth = Math.max(digitsWidth, item.digitsImplicitWidth)
            }
        }
        maxNameWidth = nameWidth
        maxDigitsWidth = digitsWidth
    }

    function copyAllScores() {
        var lines = []
        lines.push(formatRowText(root.turnLabel, root.currentTurnScore, currentTurnBox.digitCount))
        for (var i = 0; i < GamePlay.numberOfPlayers; i++) {
            var sc = (GamePlay.statTotal && i < GamePlay.statTotal.length) ? GamePlay.statTotal[i] : "0"
            var d = sc.replace("-", "").length
            lines.push(formatRowText(GamePlay.getPlayerName(i), sc, d))
            lines.push(formatRowText(unseenBox.labelText, unseenBox.scoreValue, 0, unseenBox.customCountText))
        }
        copyText(lines.join("\n"))
    }

    TextEdit {
        id: clipboardHelper
        visible: false
    }

    component ScoreRow: Rectangle {
        id: rowRoot

        required property string labelText
        required property string scoreValue
        required property string copyRowMenuLabel
        property string customCountText: ""
        property bool isBold: false
        property bool alwaysLeftAlign: false

        readonly property int digitCount: scoreValue.replace("-", "").length
        readonly property alias nameImplicitWidth: nameText.implicitWidth
        readonly property alias digitsImplicitWidth: digitsText.implicitWidth

        width: root.width
        height: rowLayout.implicitHeight + 12
        border.width: 1
        radius: 4

        // Fallback right-click context menu on row background / score area
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.RightButton
            onClicked: copyMenu.popup()
        }

        Menu {
            id: copyMenu
            MenuItem {
                text: qsTr("Copy score")
                onTriggered: root.copyText(rowRoot.scoreValue)
            }
            MenuItem {
                text: rowRoot.copyRowMenuLabel
                onTriggered: root.copyText(root.formatRowText(rowRoot.labelText, rowRoot.scoreValue, rowRoot.digitCount, rowRoot.customCountText))
            }
            MenuItem {
                text: qsTr("Copy all scores")
                onTriggered: root.copyAllScores()
            }
        }

        RowLayout {
            id: rowLayout
            anchors.fill: parent
            anchors.leftMargin: 1
            anchors.rightMargin: 1
            spacing: 2

            // Column 1: Label / Player name (left-click slow scrolls left, right-click opens copy menu)
            Text {
                id: nameText
                Layout.preferredWidth: root.maxNameWidth
                Layout.alignment: Qt.AlignVCenter
                horizontalAlignment: Text.AlignLeft
                elide: Text.ElideRight
                color: config.myPalette.windowText
                font.bold: rowRoot.isBold
                text: rowRoot.labelText
                onImplicitWidthChanged: root.updateColumnWidths()

                Timer {
                    interval: 60
                    repeat: true
                    running: nameMouseArea.pressed && (nameMouseArea.pressedButtons & Qt.LeftButton)
                    onTriggered: scoreFlickable.scrollBy(-40)
                }

                MouseArea {
                    id: nameMouseArea
                    anchors.fill: parent
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    cursorShape: (scoreFlickable.contentWidth > scoreFlickable.width)
                                 ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onClicked: (mouse) => {
                        if (mouse.button === Qt.LeftButton) {
                            scoreFlickable.forceActiveFocus()
                            scoreFlickable.scrollBy(-80)
                        } else if (mouse.button === Qt.RightButton) {
                            copyMenu.popup()
                        }
                    }
                }
            }

            // Column 2: Horizontally scrollable & selectable score with smooth animation and keyboard shortcuts
            Flickable {
                id: scoreFlickable
                Layout.fillWidth: true
                Layout.preferredHeight: scoreText.implicitHeight
                Layout.alignment: Qt.AlignVCenter
                clip: true
                focus: true
                contentWidth: Math.max(width, scoreText.implicitWidth)
                contentHeight: scoreText.implicitHeight
                flickableDirection: Flickable.HorizontalFlick
                boundsBehavior: Flickable.StopAtBounds

                property bool animateScroll: false

                Behavior on contentX {
                    enabled: scoreFlickable.animateScroll
                    NumberAnimation {
                        duration: 220
                        easing.type: Easing.OutCubic
                    }
                }

                function scrollBy(delta) {
                    var maxScroll = Math.max(0, contentWidth - width)
                    animateScroll = true
                    contentX = Math.max(0, Math.min(maxScroll, contentX + delta))
                }

                function scrollToStart() {
                    animateScroll = true
                    contentX = 0
                }

                function scrollToEnd() {
                    animateScroll = true
                    contentX = Math.max(0, contentWidth - width)
                }

                function ensureCursorVisible(rect) {
                    if (contentWidth <= width)
                        return
                    animateScroll = false
                    var maxScroll = contentWidth - width
                    var buffer = Math.min(20, width * 0.25)
                    if (rect.x + rect.width > contentX + width - buffer) {
                        contentX = Math.min(maxScroll, rect.x + rect.width - width + buffer)
                    } else if (rect.x < contentX + buffer) {
                        contentX = Math.max(0, rect.x - buffer)
                    }
                }

                Keys.onLeftPressed: (event) => {
                    scrollBy(-60)
                    event.accepted = true
                }
                Keys.onRightPressed: (event) => {
                    scrollBy(60)
                    event.accepted = true
                }
                Keys.onPressed: (event) => {
                    if (event.key === Qt.Key_Home) {
                        scrollToStart()
                        event.accepted = true
                    } else if (event.key === Qt.Key_End) {
                        scrollToEnd()
                        event.accepted = true
                    }
                }

                WheelHandler {
                    enabled: scoreFlickable.contentWidth > scoreFlickable.width
                    acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                    onWheel: (event) => {
                        scoreFlickable.animateScroll = false
                        var delta = (event.angleDelta.x !== 0) ? event.angleDelta.x : event.angleDelta.y
                        var maxScroll = Math.max(0, scoreFlickable.contentWidth - scoreFlickable.width)
                        scoreFlickable.contentX = Math.max(0, Math.min(maxScroll, scoreFlickable.contentX - delta))
                        event.accepted = true
                    }
                }

                TextEdit {
                    id: scoreText
                    width: scoreFlickable.contentWidth
                    readOnly: true
                    selectByMouse: true
                    horizontalAlignment: (rowRoot.alwaysLeftAlign || implicitWidth > scoreFlickable.width)
                                         ? TextEdit.AlignLeft
                                         : TextEdit.AlignRight
                    color: config.myPalette.windowText
                    font.bold: rowRoot.isBold
                    text: rowRoot.scoreValue
                    onActiveFocusChanged: if (activeFocus) scoreFlickable.forceActiveFocus()
                    onCursorRectangleChanged: scoreFlickable.ensureCursorVisible(cursorRectangle)
                }
            }

            // Column 3: Number of digits (left-click slow scrolls right, right-click opens copy menu)
            Text {
                id: digitsText
                Layout.preferredWidth: root.maxDigitsWidth
                Layout.alignment: Qt.AlignVCenter
                horizontalAlignment: Text.AlignRight
                color: config.myPalette.windowText
                font.bold: rowRoot.isBold
                // text: qsTr("%n digit(s)", "", rowRoot.digitCount)
                text: rowRoot.customCountText !== ""
                      ? rowRoot.customCountText
                      : (rowRoot.digitCount + (rowRoot.digitCount === 1 ? qsTr(" digit") : qsTr(" digits")))
                onImplicitWidthChanged: root.updateColumnWidths()

                Timer {
                    interval: 60
                    repeat: true
                    running: digitsMouseArea.pressed && (digitsMouseArea.pressedButtons & Qt.LeftButton)
                    onTriggered: scoreFlickable.scrollBy(40)
                }

                MouseArea {
                    id: digitsMouseArea
                    anchors.fill: parent
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    cursorShape: (scoreFlickable.contentWidth > scoreFlickable.width)
                                 ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onClicked: (mouse) => {
                        if (mouse.button === Qt.LeftButton) {
                            scoreFlickable.forceActiveFocus()
                            scoreFlickable.scrollBy(80)
                        } else if (mouse.button === Qt.RightButton) {
                            copyMenu.popup()
                        }
                    }
                }
            }
        }
    }

    // Current turn score row (displayed above all player scores)
    ScoreRow {
        id: currentTurnBox
        labelText: root.turnLabel
        scoreValue: root.currentTurnScore
        copyRowMenuLabel: qsTr("Copy turn row")
        color: (root.isLastTurn && root.lastTurnPlayer >= 0)
               ? Qt.tint(config.myPalette.alternateBase,
                         Qt.alpha(config.playercolors.get(root.lastTurnPlayer).itemColor, 0.25))
               : config.myPalette.alternateBase
        border.width: 1
        border.color: (root.isLastTurn && root.lastTurnPlayer >= 0)
                      ? (config.playercolors.get(root.lastTurnPlayer)?.itemColor ?? "transparent")
                      : (config.playercolors.get(GamePlay.currentPlayer)?.itemColor ?? "transparent")
    }

    // Player score rows
    Repeater {
        id: playerRepeater
        model: GamePlay.numberOfPlayers
        onItemAdded: root.updateColumnWidths()
        onItemRemoved: root.updateColumnWidths()

        ScoreRow {
            required property int index

            labelText: GamePlay.getPlayerName(index)
            scoreValue: (GamePlay.statTotal && index < GamePlay.statTotal.length)
                        ? GamePlay.statTotal[index] : "0"
            copyRowMenuLabel: qsTr("Copy player row")
            // isBold: index === GamePlay.currentPlayer
            color: (index === GamePlay.currentPlayer)
                   ? (config.playercolors.get(index)?.itemColor ?? "transparent")
                   : "transparent"
            border.color: config.playercolors.get(index)?.itemColor ?? "transparent"
        }
    }

    // Unseen tiles row (bag + opponents' racks)
    ScoreRow {
        id: unseenBox
        visible: GamePlay.isInitialized
        labelText: qsTr("Unseen")
        scoreValue: GamePlay.unseenTiles
        copyRowMenuLabel: qsTr("Copy unseen row")
        customCountText: GamePlay.unseenTileCount + (GamePlay.unseenTileCount === 1 ? qsTr(" tile") : qsTr(" tiles"))
        color: config.myPalette.alternateBase
        border.color: config.myPalette.mid
        alwaysLeftAlign: true
    }
}
