import QtQuick
import QtQuick.Controls

Item {
    anchors.fill: parent

    property int fieldSize
    property alias jokerPicker: jokerPicker //alias needed for newgame > updatemodel

    function updateFieldSize() {
        var extraHeight = (GamePlay.numberOfPlayers > 0) ? (playerScoreColumn.height + 8) : 0
        var availableHeight = Math.max(100, height - extraHeight)
        var sizeByHeight = availableHeight / (GamePlay.boardSize + 2.5)
        var sizeByWidth = width / (GamePlay.boardSize + 1.5)
        fieldSize = Math.max(12, Math.floor(Math.min(sizeByHeight, sizeByWidth)))
    }
    onWidthChanged: updateFieldSize()
    onHeightChanged: updateFieldSize()

    ScrJokerPicker { id: jokerPicker; visible: false }

    ListModel {
        id: horizLabelModel
        dynamicRoles: true
    }
    ListModel {
        id: vertLabelModel
        dynamicRoles: true
    }
    Component.onCompleted: updateLabelsModel(0);

    // Converts 0 -> "A", 25 -> "Z", 26 -> "AA", 51 -> "AZ"
    function numberToLetters(number) {
        if (number < 0) return ""

        // const base = 26
        let result = ""
        let n = number

        while (n >= 0) {
            let remainder = n % 26
            // 65 is the ASCII / UTF-16 code for uppercase 'A'
            result = String.fromCharCode(65 + remainder) + result
            n = Math.floor(n / 26) - 1
        }

        return result
    }

    // Converts 0 -> "α", 23 -> "ω", 24 -> "αα", 47 -> "αω"
    function numberToGreekLetters(number) {
        if (number < 0) return ""

        // 24 standard uppercase Greek letters (avoids the Unicode gap at U+03A2)
        const greekAlphabet = "αβγδεζηθικλμνξοπρστυφχψω"
        // const base = greekAlphabet.length // 24

        let result = ""
        let n = number

        while (n >= 0) {
            let remainder = n % 24
            result = greekAlphabet[remainder] + result
            n = Math.floor(n / 24) - 1
        }

        return result
    }

    function updateLabelsModel(axis) {
        horizLabelModel.clear()
        vertLabelModel.clear()
        for (var i = 0; i < GamePlay.boardSize; i++)
        {
            switch (axis) {
            case 0:
                horizLabelModel.append({"label": i + 1})
                vertLabelModel.append({"label": numberToLetters(i)}); // A..Z, AA..AZ, BA..BZ...
                break
            case 1:
                horizLabelModel.append({"label": numberToLetters(i)}) // A..Z, AA..AZ, BA..BZ...
                vertLabelModel.append({"label": numberToGreekLetters(i)}); // α..ω, αα..αω, βα..βω...
                break
            case 2:
                horizLabelModel.append({"label": i + 1})
                vertLabelModel.append({"label": numberToGreekLetters(i)}); // α..ω, αα..αω, βα..βω...
                break
            default:
                horizLabelModel.append({"label": i + 1})
                vertLabelModel.append({"label": numberToLetters(i)}); // A..Z, AA..AZ, BA..BZ...
            }
        }
    }

    Component {
        id: labelDelegate
        Rectangle {
            implicitWidth: fieldSize
            implicitHeight: fieldSize
            color: "transparent"
            border.color: Qt.lighter(color)
            Text {
                text: label
                color: config.myPalette.windowText
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.verticalCenter: parent.verticalCenter
            }
        }
    }

    Component {
        id: boardDelegate
        ScrPiece {
            id: rcPiece
            property string aWhat: what
            property int aCurrentMove: GamePlay.currentMove

            implicitWidth: fieldSize
            implicitHeight: fieldSize

            Image {
                source: aWhat == String.fromCharCode(0)
                        ? config.colors.get(fieldtype).itemImage : ""
                anchors.fill: parent
            }

            pieceColor: aWhat == String.fromCharCode(0) //empty?
                        ? config.colors.get(fieldtype).itemColor //use field color when empty
                        : isPlaced && config.bColoredPlayers && (aCurrentMove - when) <= GamePlay.numberOfPlayers
                          ? Qt.lighter(config.playercolors.get(who).itemColor, 1.75) //use (lighter) player color for the last move, if set in config
                          : when === aCurrentMove
                            ? config.colors.get(41).itemColor //use (yellow) field color for non-empty squares
                            : Qt.lighter(config.colors.get(41).itemColor) // ... but a bit lighter when removing is not possible

            pieceLabel: aWhat
            pieceValue: value
            pieceIsJoker: isJoker
            pieceIsRandom: isRandom
            pieceShadow: (isPlaced && config.bColoredPlayers)
                         ? config.playercolors.get(who).itemColor //colored shadow to show who placed a piece
                         : "transparent"

            bonusTop:    config.bMarkers && (bonustop > 0)    ? config.colors.get(bonustop).itemColor   : "transparent"
            bonusBottom: config.bMarkers && (bonusbottom > 0) ? config.colors.get(bonusbottom).itemColor : "transparent"
            bonusLeft: config.ltr
                ? config.bMarkers && (bonusleft > 0) ? config.colors.get(bonusleft).itemColor  : "transparent"
                : config.bMarkers && (bonusright > 0) ? config.colors.get(bonusright).itemColor : "transparent"
            bonusRight: config.ltr
                ? config.bMarkers && (bonusright > 0) ? config.colors.get(bonusright).itemColor : "transparent"
                : config.bMarkers && (bonusleft > 0) ? config.colors.get(bonusleft).itemColor  : "transparent"

            ToolTip {
                id: tipMeaning
                visible: maBoard.containsMouse && (text !== "<html>\n</html>") && (text !== "")
                delay: 1000
                timeout: 5000

                contentItem: Label {
                    color: config.myPalette.ToolTipText ? config.myPalette.toolTipText : "#000000"
                    text: tipMeaning.text
                }
                background: Rectangle { // required on macOS
                    color: config.myPalette.ToolTipBase ? config.myPalette.ToolTipBase : "#ffffca"
                }
            }

            DropArea {
                anchors.fill: parent
                keys: "scrPiece"
                onEntered: (drag)=> {
                    rcPiece.border.color = Qt.darker(rcPiece.color)
                    drag.source.dragAccept = GamePlay.canDrop(index)
                }
                onExited: {
                    rcPiece.border.color = Qt.lighter(rcPiece.color)
                    drag.source.dragAccept = false
                }
                onDropped: (drag)=> {
                    rcPiece.border.color = "transparent"
                    GamePlay.dropLetter(drag.source.rackIndex, index)
                    if (drag.source.pieceIsJoker) {
                        var p = mapToItem(board, drag.x,drag.y)
                        if (scrabble3D.width > p.x + jokerPicker.width)
                            jokerPicker.x = p.x; else
                            jokerPicker.x = p.x - jokerPicker.width
                        if (scrabble3D.height > p.y + jokerPicker.height)
                            jokerPicker.y = p.y; else
                            jokerPicker.y = p.y - jokerPicker.height
                        jokerPicker.boardIndex = index
                        jokerPicker.open()
                    }
                }
            }
            MouseArea {
                id: maBoard
                property var rackItem
                property int rackIndex
                anchors.fill: parent
                hoverEnabled: true
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                onEntered: tipMeaning.text = GamePlay.getMeaningAt(index)
                onPressed: (mouse)=> {
                    if (!isPlaced && (aWhat !== String.fromCharCode(0))) {
                        if (mouse.button === Qt.RightButton)
                            GamePlay.removeLetter(index);
                        if (mouse.button === Qt.LeftButton) {
                            rackIndex = GamePlay.removeLetter(index)
                            var p = mapToItem(rackList, mouseX, mouseY)
                            rackItem = rackList.itemAtIndex(rackIndex)
                            rackItem.dragStartedAt = Qt.point(rackItem.x, rackItem.y)
                            rackItem.x = p.x - fieldSize / 2
                            rackItem.y = p.y - fieldSize / 2
                            rackItem.z = Infinity
                            drag.target = rackItem
                            rackItem.Drag.active = true
                         }
                     }
                 }
                onReleased: (mouse)=> {
                    if ((mouse.button === Qt.LeftButton) &&
                        (Drag.source.rackItem !== undefined))
                        rackItem.maRack.released(mouse)
                }
            }
            TapHandler {
                onTapped: tipMeaning.visible = true
            }
        }
    }

    Component {
        id: rackDelegate
        ScrPiece {
            id: rcPiece
            property int rackIndex: index
            property alias maRack: maRack //required to call released() for backAnim

            width: fieldSize
            height: fieldSize
            border.color: Qt.darker(color)
            pieceColor: (!GamePlay.isLocalPlayer) || isExchange
                            ? config.colors.get(0).itemColor //start
                            : config.colors.get(41).itemColor //piece
            visible: isVisible //LetterState::lsRack
            pieceLabel: what
            pieceValue: value
            pieceIsJoker: isJoker
            pieceIsRandom: isRandom
            property bool dragAccept: false
            property point dragStartedAt: Qt.point(0,0)
            Drag.active: maRack.drag.active
            Drag.keys: "scrPiece"
            DropArea {
                keys: "scrPiece"
                anchors.fill: parent
                onEntered: (drag)=> { drag.source.dragAccept = true }
                onExited: drag.source.dragAccept = false
                onDropped: (drag)=> GamePlay.dropLetterRack(drag.source.rackIndex, index)
            }

            MouseArea {
                id: maRack
                anchors.fill: parent
                cursorShape: drag.active ? (dragAccept ? Qt.DragLinkCursor : Qt.ClosedHandCursor) : Qt.ArrowCursor
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                onPressed: (mouse) => {
                    if (mouse.button === Qt.RightButton) {
                       rcPiece.dragStartedAt = Qt.point(0,0) //block back animation on release
                       GamePlay.exchangeLetter(index)
                    } else
                    if ((mouse.button === Qt.LeftButton) && GamePlay.canDrag()) {
                       drag.target = parent
                       rcPiece.dragStartedAt = Qt.point(rcPiece.x, rcPiece.y)
                       rcPiece.z = Infinity //topmost z-order
                    }
                }
                onPressAndHold: GamePlay.exchangeLetter(index)
                onReleased: (drag) => {
                    rcPiece.z = rackIndex //original z-order
                    if (rcPiece.dragAccept) {
                        rcPiece.Drag.drop()
                    } else
                    if (dragStartedAt !== Qt.point(0,0)) {
                        backAnimX.from = rcPiece.x;
                        backAnimX.to = dragStartedAt.x;
                        backAnimY.from = rcPiece.y;
                        backAnimY.to = dragStartedAt.y;
                        backAnim.start()
                    }
                }
            }
            ParallelAnimation {
                id: backAnim
                SpringAnimation { id: backAnimX; target: rcPiece; property: "x";
                                  duration: 500; spring: 2; damping: 0.2 }
                SpringAnimation { id: backAnimY; target: rcPiece; property: "y";
                                  duration: 500; spring: 2; damping: 0.2 }
            }
        }
    }

    ListView {
        id: vertLabels
        anchors.top: gdBoard.top
        anchors.left: parent.left
        height: fieldSize * GamePlay.boardSize
        width: fieldSize
        model: vertLabelModel
        delegate: labelDelegate
        orientation: ListView.Vertical
        interactive: false
    }
    ListView {
        id: horzLabels
        anchors.top: parent.top
        anchors.left: gdBoard.left
        width: fieldSize * GamePlay.boardSize
        height: fieldSize
        model: horizLabelModel
        delegate: labelDelegate
        orientation: ListView.Horizontal
        interactive: false
        layoutDirection: config.ltr ? Qt.LeftToRight : Qt.RightToLeft
        onLayoutDirectionChanged: config.ltr ? anchors.left = gdBoard.left : anchors.right = gdBoard.right
    }
    GridView {
        id: gdBoard
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.topMargin: fieldSize
        anchors.leftMargin: fieldSize
        width: fieldSize*GamePlay.boardSize
        height: fieldSize*GamePlay.boardSize
        cellHeight: fieldSize
        cellWidth: fieldSize
        model: GamePlay.boardModel
        delegate: boardDelegate
        interactive: false
        layoutDirection: config.ltr ? Qt.LeftToRight : Qt.RightToLeft
    }
    ListView {
        id: rackList
        anchors.left: parent.left
        anchors.leftMargin: fieldSize
        anchors.top: gdBoard.bottom
        anchors.topMargin: fieldSize * 0.25
        width: gdBoard.width
        height: fieldSize //any height works; none makes pieces invisible
        orientation: Qt.Horizontal
        spacing: 1
        model: GamePlay.rackModel
        delegate: rackDelegate
    }
    Column {
        id: playerScoreColumn
        anchors.left: parent.left
        anchors.leftMargin: fieldSize
        anchors.top: rackList.bottom
        anchors.topMargin: fieldSize * 0.25
        width: gdBoard.width
        spacing: 4
        visible: GamePlay.numberOfPlayers > 0

        Repeater {
            model: GamePlay.numberOfPlayers

            Rectangle {
                property string currentScore: (GamePlay.statTotal && index < GamePlay.statTotal.length)
                                              ? GamePlay.statTotal[index] : "0"
                property int digitCount: currentScore.replace("-", "").length

                width: parent.width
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
                            font.bold: index === GamePlay.currentPlayer
                            text: GamePlay.getPlayerName(index)
                        }

                        Text {
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            color: config.myPalette.windowText
                            font.bold: index === GamePlay.currentPlayer
                            text: digitCount + (digitCount === 1 ? " digit" : " digits")
                        }
                    }

                    // Second line: Right-aligned score (wraps across multiple lines if long)
                        Text {
                            width: parent.width
                            horizontalAlignment: Text.AlignRight
                            wrapMode: Text.WrapAnywhere
                            color: config.myPalette.windowText
                            font.bold: index === GamePlay.currentPlayer
                            text: currentScore
                        }
                }
            }
        }
    }

    Connections {
        target: playerScoreColumn
        function onHeightChanged() {
            updateFieldSize()
        }
    }

    Connections {
        target: GamePlay
        function onBoardSizeChanged() {
            updateFieldSize()
        }
        function onNumberOfPlayersChanged() {
            updateFieldSize()
        }
    }
}
