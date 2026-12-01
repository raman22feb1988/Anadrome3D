import QtQuick
import QtQuick.Layouts

Column {
    id: root
    spacing: 4
    visible: GamePlay.numberOfPlayers > 0

    // Shared column widths calculated across all players for vertical alignment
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

    Repeater {
        id: playerRepeater
        model: GamePlay.numberOfPlayers
        onItemAdded: root.updateColumnWidths()
        onItemRemoved: root.updateColumnWidths()

        Rectangle {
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

            RowLayout {
                id: rowLayout
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 8
                spacing: 12

                // Column 1: Player name (left-aligned, fixed to widest name)
                Text {
                    id: nameText
                    Layout.preferredWidth: root.maxNameWidth
                    Layout.alignment: Qt.AlignVCenter
                    horizontalAlignment: Text.AlignLeft
                    elide: Text.ElideRight
                    color: config.myPalette.windowText
                    text: GamePlay.getPlayerName(index)
                    onImplicitWidthChanged: root.updateColumnWidths()
                }

                // Column 2: Horizontally scrollable score (right-aligned when short, left-aligned when overflowing)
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

                    Text {
                        id: scoreText
                        width: scoreFlickable.contentWidth
                        horizontalAlignment: (implicitWidth <= scoreFlickable.width)
                                             ? Text.AlignRight
                                             : Text.AlignLeft
                        color: config.myPalette.windowText
                        text: currentScore
                    }
                }

                // Column 3: Number of digits (right-aligned, fixed to widest digit label)
                Text {
                    id: digitsText
                    Layout.preferredWidth: root.maxDigitsWidth
                    Layout.alignment: Qt.AlignVCenter
                    horizontalAlignment: Text.AlignRight
                    color: config.myPalette.windowText
                    text: digitCount + (digitCount === 1 ? " digit" : " digits")
                    onImplicitWidthChanged: root.updateColumnWidths()
                }
            }
        }
    }
}
