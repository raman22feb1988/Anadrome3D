import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Column {
    id: root
    spacing: 4
    visible: GamePlay.numberOfPlayers > 0

    property real maxNameWidth: 0
    property real maxDigitsWidth: 0

    function updateColumnWidths() {
        var nameW = 0
        var digitsW = 0
        for (var i = 0; i < playerRepeater.count; i++) {
            var item = playerRepeater.itemAt(i)
            if (item) {
                nameW = Math.max(nameW, item.nameImplicitWidth)
                digitsW = Math.max(digitsW, item.digitsImplicitWidth)
            }
        }
        maxNameWidth = nameW
        maxDigitsWidth = digitsW
    }

    function copyAllScores() {
        var lines = []
        for (var i = 0; i < GamePlay.numberOfPlayers; i++) {
            var sc = (GamePlay.statTotal && i < GamePlay.statTotal.length) ? GamePlay.statTotal[i] : "0"
            var d = sc.replace("-", "").length
            lines.push(GamePlay.getPlayerName(i) + "\t" + sc + "\t(" + d + (d === 1 ? " digit)" : " digits)"))
        }
        clipboardHelper.text = lines.join("\n")
        clipboardHelper.selectAll()
        clipboardHelper.copy()
    }

    TextEdit {
        id: clipboardHelper
        visible: false
    }

    Repeater {
        id: playerRepeater
        model: GamePlay.numberOfPlayers
        onItemAdded: root.updateColumnWidths()
        onItemRemoved: root.updateColumnWidths()

        Rectangle {
            id: playerBox
            property string currentScore: (GamePlay.statTotal && index < GamePlay.statTotal.length)
                                          ? GamePlay.statTotal[index] : "0"
            property int digitCount: currentScore.replace("-", "").length
            property alias nameImplicitWidth: nameText.implicitWidth
            property alias digitsImplicitWidth: digitsText.implicitWidth

            width: root.width
            height: rowLayout.implicitHeight + 12
            color: (index === GamePlay.currentPlayer)
                   ? config.playercolors.get(index).itemColor
                   : "transparent"
            border.color: config.playercolors.get(index).itemColor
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
                    onTriggered: {
                        clipboardHelper.text = playerBox.currentScore
                        clipboardHelper.selectAll()
                        clipboardHelper.copy()
                    }
                }
                MenuItem {
                    text: qsTr("Copy player row")
                    onTriggered: {
                        clipboardHelper.text = GamePlay.getPlayerName(index) + "\t" +
                                               playerBox.currentScore + "\t(" +
                                               playerBox.digitCount + (playerBox.digitCount === 1 ? " digit)" : " digits)")
                        clipboardHelper.selectAll()
                        clipboardHelper.copy()
                    }
                }
                MenuItem {
                    text: qsTr("Copy all players")
                    onTriggered: root.copyAllScores()
                }
            }

            RowLayout {
                id: rowLayout
                anchors.fill: parent
                anchors.leftMargin: 1
                anchors.rightMargin: 1
                spacing: 2

                // Column 1: Player name (non-selectable; left-click scrolls left, right-click opens copy menu)
                Text {
                    id: nameText
                    Layout.preferredWidth: root.maxNameWidth
                    Layout.alignment: Qt.AlignVCenter
                    horizontalAlignment: Text.AlignLeft
                    elide: Text.ElideRight
                    color: config.myPalette.windowText
                    text: GamePlay.getPlayerName(index)
                    onImplicitWidthChanged: root.updateColumnWidths()

                    MouseArea {
                        anchors.fill: parent
                        acceptedButtons: Qt.LeftButton | Qt.RightButton
                        cursorShape: (scoreFlickable.contentWidth > scoreFlickable.width)
                                     ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onClicked: (mouse) => {
                            if (mouse.button === Qt.LeftButton) {
                                scoreFlickable.contentX = 0
                            } else if (mouse.button === Qt.RightButton) {
                                copyMenu.popup()
                            }
                        }
                    }
                }

                // Column 2: Horizontally scrollable & selectable score with 20px edge scroll buffer
                Flickable {
                    id: scoreFlickable
                    Layout.fillWidth: true
                    Layout.preferredHeight: scoreText.implicitHeight
                    Layout.alignment: Qt.AlignVCenter
                    clip: true
                    contentWidth: Math.max(width, scoreText.implicitWidth)
                    contentHeight: scoreText.implicitHeight
                    flickableDirection: Flickable.HorizontalFlick
                    boundsBehavior: Flickable.StopAtBounds

                    function ensureCursorVisible(rect) {
                        if (contentWidth <= width)
                            return
                        var maxScroll = contentWidth - width
                        var buffer = Math.min(20, width * 0.25)
                        if (rect.x + rect.width > contentX + width - buffer) {
                            contentX = Math.min(maxScroll, rect.x + rect.width - width + buffer)
                        } else if (rect.x < contentX + buffer) {
                            contentX = Math.max(0, rect.x - buffer)
                        }
                    }

                    WheelHandler {
                        enabled: scoreFlickable.contentWidth > scoreFlickable.width
                        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                        onWheel: (event) => {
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
                        horizontalAlignment: (implicitWidth <= scoreFlickable.width)
                                             ? TextEdit.AlignRight
                                             : TextEdit.AlignLeft
                        color: config.myPalette.windowText
                        text: currentScore
                        onCursorRectangleChanged: scoreFlickable.ensureCursorVisible(cursorRectangle)
                    }
                }

                // Column 3: Number of digits (non-selectable; left-click scrolls right, right-click opens copy menu)
                Text {
                    id: digitsText
                    Layout.preferredWidth: root.maxDigitsWidth
                    Layout.alignment: Qt.AlignVCenter
                    horizontalAlignment: Text.AlignRight
                    color: config.myPalette.windowText
                    text: digitCount + (digitCount === 1 ? " digit" : " digits")
                    onImplicitWidthChanged: root.updateColumnWidths()

                    MouseArea {
                        anchors.fill: parent
                        acceptedButtons: Qt.LeftButton | Qt.RightButton
                        cursorShape: (scoreFlickable.contentWidth > scoreFlickable.width)
                                     ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onClicked: (mouse) => {
                            if (mouse.button === Qt.LeftButton) {
                                var maxScroll = Math.max(0, scoreFlickable.contentWidth - scoreFlickable.width)
                                scoreFlickable.contentX = maxScroll
                            } else if (mouse.button === Qt.RightButton) {
                                copyMenu.popup()
                            }
                        }
                    }
                }
            }
        }
    }
}