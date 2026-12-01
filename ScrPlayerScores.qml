import QtQuick

Column {
    id: root
    spacing: 4
    visible: GamePlay.numberOfPlayers > 0

    Repeater {
        model: GamePlay.numberOfPlayers

        Rectangle {
            property string currentScore: (GamePlay.statTotal && index < GamePlay.statTotal.length)
                                          ? GamePlay.statTotal[index] : "0"
            property int digitCount: currentScore.replace("-", "").length

            width: root.width
            height: contentCol.implicitHeight + 8
            color: (index === GamePlay.currentPlayer)
                   ? config.playercolors.get(index).itemColor
                   : "transparent"
            border.color: config.playercolors.get(index).itemColor
            border.width: 1
            radius: 4

            Column {
                id: contentCol
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.margins: 8
                spacing: 2

                // First line: Player name (left) and number of digits (right)
                Item {
                    width: parent.width
                    height: nameText.implicitHeight

                    Text {
                        id: nameText
                        anchors.left: parent.left
                        anchors.verticalCenter: parent.verticalCenter
                        color: config.myPalette.windowText
                        // font.bold: index === GamePlay.currentPlayer
                        text: GamePlay.getPlayerName(index)
                    }

                    Text {
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        color: config.myPalette.windowText
                        // font.bold: index === GamePlay.currentPlayer
                        text: digitCount + (digitCount === 1 ? " digit" : " digits")
                    }
                }

                // Second line: Right-aligned multi-line wrapped score
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignRight
                    wrapMode: Text.WrapAnywhere
                    color: config.myPalette.windowText
                    // font.bold: index === GamePlay.currentPlayer
                    text: currentScore
                }
            }
        }
    }
}
