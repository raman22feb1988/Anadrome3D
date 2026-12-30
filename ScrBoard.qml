import QtQuick
import QtQuick.Controls

Item {
    anchors.fill: parent
    property int fieldSize
    // property bool showScores: true
    property alias jokerPicker: jokerPicker //alias needed for new game > updatemodel
    property int currentAxis: 0

    function updateFieldSize() {
        /* var extraHeight = (showScores && GamePlay.numberOfPlayers > 0) ? (playerScoreColumn.height + 8) : 0
        var availableHeight = Math.max(100, height - extraHeight)
        var sizeByHeight = availableHeight / (GamePlay.boardSize + 2.5) */
        var sizeByHeight = height / (GamePlay.boardSize + 2.5)
        var sizeByWidth = width / (GamePlay.boardSize + 1.5)
        fieldSize = Math.max(12, Math.floor(Math.min(sizeByHeight, sizeByWidth)))
    }

    onWidthChanged: updateFieldSize();
    onHeightChanged: updateFieldSize();

    ScrJokerPicker { id: jokerPicker; visible: false }

    ListModel {
        id: horizLabelModel
        // dynamicRoles: true
    }
    ListModel {
        id: vertLabelModel
        // dynamicRoles: true
    }
    Component.onCompleted: updateLabelsModel(0);

    Connections {
        target: config
        function onRomanLabelsChanged() { updateLabelsModel(currentAxis) }
    }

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

    // Converts 0 -> "I", 1 -> "II", 2 -> "III", ..., 14 -> "XV"
    function numberToRoman(number) {
        if (number < 0) return ""
        let n = number + 1
        const vals = [1000, 900, 500, 400, 100, 90, 50, 40, 10, 9, 5, 4, 1]
        const syms = ["M", "CM", "D", "CD", "C", "XC", "L", "XL", "X", "IX", "V", "IV", "I"]
        let res = ""
        for (let i = 0; i < vals.length; ++i) {
            while (n >= vals[i]) {
                res += syms[i]
                n -= vals[i]
            }
        }
        return res
    }

    function updateLabelsModel(axis) {
        currentAxis = axis
        horizLabelModel.clear()
        vertLabelModel.clear()
        const zLabel = (idx) => config.romanLabels ? numberToRoman(idx) : numberToGreekLetters(idx)
        for (var i = 0; i < GamePlay.boardSize; i++)
        {
            switch (axis) {
            case 0:
                horizLabelModel.append({"label": String(i + 1)})
                vertLabelModel.append({"label": numberToLetters(i)}); // A..Z, AA..AZ, BA..BZ...
                break
            case 1:
                horizLabelModel.append({"label": numberToLetters(i)}) // A..Z, AA..AZ, BA..BZ...
                vertLabelModel.append({"label": zLabel(i)}); // I..XV or α..ω, αα..αω, βα..βω...
                break
            case 2:
                horizLabelModel.append({"label": String(i + 1)})
                vertLabelModel.append({"label": zLabel(i)}); // I..XV or α..ω, αα..αω, βα..βω...
                break
            default:
                horizLabelModel.append({"label": String(i + 1)})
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
                        ? (config.colors.get(fieldtype)?.itemImage ?? "") : ""
                anchors.fill: parent
            }

            pieceColor: aWhat == String.fromCharCode(0) // empty?
                        ? (config.colors.get(fieldtype)?.itemColor ?? "transparent") // use field color when empty
                        : isPlaced && config.bColoredPlayers && ((aCurrentMove - when) < (GamePlay.isRunning ? GamePlay.numberOfPlayers + 1 : GamePlay.numberOfPlayers))
                            ? Qt.lighter(config.playercolors.get(who)?.itemColor ?? "yellow", 1.75) // use (lighter) player color for the last move, if set in config
                            : when === aCurrentMove
                                ? (config.colors.get(config.colors.count - 1)?.itemColor ?? "yellow") // use (yellow) field color for non-empty squares
                                : Qt.lighter(config.colors.get(config.colors.count - 1)?.itemColor ?? "yellow") // ... but a bit lighter when removing is not possible

            pieceLabel: aWhat
            pieceValue: value
            pieceIsJoker: isJoker
            pieceIsRandom: isRandom
            pieceShadow: (isPlaced && config.bColoredPlayers)
                         ? (config.playercolors.get(who)?.itemColor ?? "transparent") // colored shadow to show who placed a piece
                         : "transparent"

            bonusTop: config.bMarkers && (bonustop > 0) ? (config.colors.get(bonustop)?.itemColor ?? "transparent") : "transparent"
            bonusBottom: config.bMarkers && (bonusbottom > 0) ? (config.colors.get(bonusbottom)?.itemColor ?? "transparent") : "transparent"
            bonusLeft: config.ltr
                       ? (config.bMarkers && (bonusleft > 0) ? (config.colors.get(bonusleft)?.itemColor ?? "transparent") : "transparent")
                       : (config.bMarkers && (bonusright > 0) ? (config.colors.get(bonusright)?.itemColor ?? "transparent") : "transparent")
            bonusRight: config.ltr
                        ? (config.bMarkers && (bonusright > 0) ? (config.colors.get(bonusright)?.itemColor ?? "transparent") : "transparent")
                        : (config.bMarkers && (bonusleft > 0) ? (config.colors.get(bonusleft)?.itemColor ?? "transparent") : "transparent")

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
                id: boardDropArea
                anchors.fill: parent
                enabled: GamePlay.isRunning
                keys: "scrPiece"
                onEntered: (drag) => {
                    rcPiece.border.color = Qt.darker(rcPiece.color)
                    drag.source.activeDropTarget = boardDropArea
                    drag.source.dragAccept = GamePlay.canDrop(index)
                }
                onExited: (drag) => {
                    rcPiece.border.color = Qt.lighter(rcPiece.color)
                    if (drag && drag.source && drag.source.activeDropTarget === boardDropArea) {
                        drag.source.dragAccept = false
                        drag.source.activeDropTarget = null
                    }
                }
                onDropped: (drag) => {
                    rcPiece.border.color = "transparent"
                    drag.source.dragAccept = false
                    drag.source.activeDropTarget = null
                    drag.source.snapToSlot()
                    GamePlay.dropLetter(drag.source.rackIndex, index)
                    if (drag.source.pieceIsJoker) {
                        var p = mapToItem(board, drag.x, drag.y)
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
                onPressed: (mouse) => {
                    if (isPlaced || aWhat === String.fromCharCode(0)) return
                    if (mouse.button === Qt.RightButton) {
                        GamePlay.removeLetter(index)
                    } else if (mouse.button === Qt.LeftButton) {
                        // Prevent onVisibleChanged from snapping while removeLetter restores visibility
                        rackIndex = GamePlay.removeLetter(index)
                        rackItem = rackList.itemAtIndex(rackIndex)
                        if (rackItem) {
                            rackItem.startManualDrag(mapToItem(rackList, mouseX, mouseY))
                            drag.target = rackItem
                        }
                    }
                }
                onReleased: (mouse) => {
                    if (mouse.button === Qt.LeftButton && rackItem) {
                        drag.target = null
                        var item = rackItem
                        rackItem = null
                        item.finishManualDrag()
                    }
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
            property bool isSpringingBack: backAnim.running

            width: fieldSize
            height: fieldSize
            border.color: Qt.darker(color)
            pieceColor: (!GamePlay.isLocalPlayer) || isExchange
                        ? (config.colors.get(0)?.itemColor ?? "transparent") // start
                        : (config.colors.get(config.colors.count - 1)?.itemColor ?? "yellow") // piece
            visible: isVisible //LetterState::lsRack
            pieceLabel: what
            pieceValue: value
            pieceIsJoker: isJoker
            pieceIsRandom: isRandom
            hidePiece: config.hideComputerTiles && !GamePlay.isConnected
                       && GamePlay.getPlayerName(GamePlay.currentPlayer) === "Computer"
            property bool dragAccept: false
            property var activeDropTarget: null
            property bool manualDrag: false
            property bool hasDragOrigin: false
            property point dragStartedAt: Qt.point(0, 0)

            Drag.active: maRack.drag.active || manualDrag
            Drag.keys: "scrPiece"
            Drag.hotSpot: Qt.point(fieldSize / 2, fieldSize / 2)

            onWidthChanged: if (!maRack.drag.active && !manualDrag) snapToSlot()
            onVisibleChanged: if (visible && !maRack.drag.active && !manualDrag) snapToSlot()
            readonly property real slotX: rackIndex * (fieldSize + 1)

            function snapToSlot() {
                backAnim.stop()
                x = slotX
                y = 0
            }

            function startManualDrag(posInRack) {
                backAnim.stop()
                dragStartedAt = Qt.point(slotX, 0)
                hasDragOrigin = true
                activeDropTarget = null
                dragAccept = false
                x = posInRack.x - fieldSize / 2
                y = posInRack.y - fieldSize / 2
                z = Infinity
                manualDrag = true
            }

            function finishManualDrag() {
                maRack.released(null)
                manualDrag = false
            }

            DropArea {
                id: rackDropArea
                keys: "scrPiece"
                anchors.fill: parent
                onEntered: (drag) => {
                    drag.source.activeDropTarget = rackDropArea
                    drag.source.dragAccept = true
                }
                onExited: (drag) => {
                    if (drag && drag.source && drag.source.activeDropTarget === rackDropArea) {
                        drag.source.dragAccept = false
                        drag.source.activeDropTarget = null
                    }
                }
                onDropped: (drag) => {
                    drag.source.dragAccept = false
                    drag.source.activeDropTarget = null
                    drag.source.snapToSlot()
                    GamePlay.dropLetterRack(drag.source.rackIndex, index)
                }
            }

            MouseArea {
                id: maRack
                anchors.fill: parent
                cursorShape: drag.active ? (dragAccept ? Qt.DragLinkCursor : Qt.ClosedHandCursor) : Qt.ArrowCursor
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                onPressed: (mouse) => {
                    if (mouse.button === Qt.RightButton) {
                        rcPiece.hasDragOrigin = false // block back animation on release
                        if (GamePlay.isRunning && !GamePlay.isHistory)
                            GamePlay.exchangeLetter(index)
                    } else if ((mouse.button === Qt.LeftButton) && GamePlay.canDrag()) {
                        rcPiece.snapToSlot()
                        drag.target = parent
                        rcPiece.dragStartedAt = Qt.point(slotX, 0)
                        rcPiece.hasDragOrigin = true
                        rcPiece.z = Infinity // topmost z-order
                    }
                }
                onPressAndHold: {
                    rcPiece.hasDragOrigin = false
                    if (GamePlay.isRunning && !GamePlay.isHistory)
                        GamePlay.exchangeLetter(index)
                }
                onReleased: (drag) => {
                    rcPiece.z = rackIndex // original z-order
                    if (rcPiece.dragAccept && rcPiece.Drag.target !== null) {
                        rcPiece.hasDragOrigin = false
                        rcPiece.Drag.drop()
                    } else if (rcPiece.hasDragOrigin) {
                        rcPiece.hasDragOrigin = false
                        rcPiece.dragAccept = false
                        rcPiece.activeDropTarget = null
                        backAnimX.from = rcPiece.x
                        backAnimY.from = rcPiece.y
                        backAnim.start()
                    }
                }
            }
            ParallelAnimation {
                id: backAnim
                SpringAnimation { id: backAnimX; target: rcPiece; property: "x";
                                  to: rcPiece.slotX; duration: 500; spring: 2; damping: 0.2 }
                SpringAnimation { id: backAnimY; target: rcPiece; property: "y";
                                  to: 0; duration: 500; spring: 2; damping: 0.2 }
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

    /* ScrPlayerScores {
        id: playerScoreColumn
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 0
        anchors.rightMargin: 0
        anchors.top: rackList.bottom
        anchors.topMargin: fieldSize * 0.25
        visible: showScores && GamePlay.numberOfPlayers > 0
    }

    Connections {
        target: playerScoreColumn
        function onHeightChanged() {
            updateFieldSize()
        }
    } */

    Connections {
        target: GamePlay
        function onBoardSizeChanged() {
            updateLabelsModel(0)
            updateFieldSize()
        }
        function onNumberOfPlayersChanged() {
            updateFieldSize()
        }
        function onCurrentMoveChanged() {
            for (var i = 0; i < rackList.count; ++i) {
                var item = rackList.itemAtIndex(i)
                if (item) {
                    item.manualDrag = false
                    item.snapToSlot()
                }
            }
            rackList.forceLayout()
        }
    }
}
