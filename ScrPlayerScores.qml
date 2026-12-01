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

    Connections {
        target: GamePlay
        function onPlacedValueChanged(nValue) {
            root.currentTurnScore = (nValue !== "") ? nValue : "0"
        }
        function onCurrentPlayerChanged() {
            root.currentTurnScore = "0"
        }
        function onCurrentMoveChanged() {
            root.currentTurnScore = "0"
        }
    }

    function updateColumnWidths() {
        var nameW = turnLabelText ? turnLabelText.implicitWidth : 0
        var digitsW = turnDigitsText ? turnDigitsText.implicitWidth : 0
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
        var turnDigits = root.currentTurnScore.replace("-", "").length
        lines.push(qsTr("This turn") + "\t" + root.currentTurnScore + "\t(" + turnDigits + (turnDigits === 1 ? " digit)" : " digits)"))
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

    // Current turn score row (displayed above all player scores)
    Rectangle {
        id: currentTurnBox
        property int digitCount: root.currentTurnScore.replace("-", "").length

        width: root.width
        height: turnRowLayout.implicitHeight + 12
        color: config.myPalette.alternateBase
        border.color: config.myPalette.mid
        border.width: 1
        radius: 4

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.RightButton
            onClicked: turnCopyMenu.popup()
        }

        Menu {
            id: turnCopyMenu
            MenuItem {
                text: qsTr("Copy score")
                onTriggered: {
                    clipboardHelper.text = root.currentTurnScore
                    clipboardHelper.selectAll()
                    clipboardHelper.copy()
                    }
                }
                MenuItem {
                    text: qsTr("Copy turn row")
                    onTriggered: {
                        clipboardHelper.text = qsTr("This turn") + "\t" +
                                               root.currentTurnScore + "\t(" +
                                               currentTurnBox.digitCount + (currentTurnBox.digitCount === 1 ? " digit)" : " digits)")
                        clipboardHelper.selectAll()
                        clipboardHelper.copy()
                    }
                }
                MenuItem {
                    text: qsTr("Copy all scores")
                    onTriggered: root.copyAllScores()
                }
            }

        RowLayout {
            id: turnRowLayout
            anchors.fill: parent
            anchors.leftMargin: 1
            anchors.rightMargin: 1
            spacing: 2

            // Column 1: "This turn" label
            Text {
                id: turnLabelText
                Layout.preferredWidth: root.maxNameWidth
                Layout.alignment: Qt.AlignVCenter
                horizontalAlignment: Text.AlignLeft
                elide: Text.ElideRight
                color: config.myPalette.windowText
                text: qsTr("This turn")
                onImplicitWidthChanged: root.updateColumnWidths()

                Timer {
                    interval: 60
                    repeat: true
                    running: turnLabelMouseArea.pressed && (turnLabelMouseArea.pressedButtons & Qt.LeftButton)
                    onTriggered: turnFlickable.scrollBy(-40)
                }

                MouseArea {
                    id: turnLabelMouseArea
                    anchors.fill: parent
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    cursorShape: (turnFlickable.contentWidth > turnFlickable.width) ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onClicked: (mouse) => {
                        if (mouse.button === Qt.LeftButton) {
                            turnFlickable.forceActiveFocus()
                            turnFlickable.scrollBy(-80)
                        } else if (mouse.button === Qt.RightButton) {
                            turnCopyMenu.popup()
                        }
                    }
                }
            }

            // Column 2: Horizontally scrollable & selectable current turn score
            Flickable {
                id: turnFlickable
                Layout.fillWidth: true
                Layout.preferredHeight: turnScoreText.implicitHeight
                Layout.alignment: Qt.AlignVCenter
                clip: true
                focus: true
                contentWidth: Math.max(width, turnScoreText.implicitWidth)
                contentHeight: turnScoreText.implicitHeight
                flickableDirection: Flickable.HorizontalFlick
                boundsBehavior: Flickable.StopAtBounds

                property bool animateScroll: false

                Behavior on contentX {
                    enabled: turnFlickable.animateScroll
                    NumberAnimation { duration: 220; easing.type: Easing.OutCubic }
                }

                function scrollBy(delta) {
                    var maxScroll = Math.max(0, contentWidth - width)
                    animateScroll = true
                    contentX = Math.max(0, Math.min(maxScroll, contentX + delta))
                }

                function scrollToStart() { animateScroll = true; contentX = 0 }
                function scrollToEnd() { animateScroll = true; contentX = Math.max(0, contentWidth - width) }

                function ensureCursorVisible(rect) {
                    if (contentWidth <= width) return
                    animateScroll = false
                    var maxScroll = contentWidth - width
                    var buffer = Math.min(20, width * 0.25)
                    if (rect.x + rect.width > contentX + width - buffer) {
                        contentX = Math.min(maxScroll, rect.x + rect.width - width + buffer)
                    } else if (rect.x < contentX + buffer) {
                        contentX = Math.max(0, rect.x - buffer)
                    }
                }

                Keys.onLeftPressed: (event) => { scrollBy(-60); event.accepted = true }
                Keys.onRightPressed: (event) => { scrollBy(60); event.accepted = true }
                Keys.onPressed: (event) => {
                    if (event.key === Qt.Key_Home) { scrollToStart(); event.accepted = true }
                    else if (event.key === Qt.Key_End) { scrollToEnd(); event.accepted = true }
                }

                WheelHandler {
                    enabled: turnFlickable.contentWidth > turnFlickable.width
                    acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                    onWheel: (event) => {
                        turnFlickable.animateScroll = false
                        var delta = (event.angleDelta.x !== 0) ? event.angleDelta.x : event.angleDelta.y
                        var maxScroll = Math.max(0, turnFlickable.contentWidth - turnFlickable.width)
                        turnFlickable.contentX = Math.max(0, Math.min(maxScroll, turnFlickable.contentX - delta))
                        event.accepted = true
                    }
                }

                TextEdit {
                    id: turnScoreText
                    width: turnFlickable.contentWidth
                    readOnly: true
                    selectByMouse: true
                    horizontalAlignment: (implicitWidth <= turnFlickable.width) ? TextEdit.AlignRight : TextEdit.AlignLeft
                    color: config.myPalette.windowText
                    text: root.currentTurnScore
                    onActiveFocusChanged: if (activeFocus) turnFlickable.forceActiveFocus()
                    onCursorRectangleChanged: turnFlickable.ensureCursorVisible(cursorRectangle)
                }
            }

            // Column 3: Number of digits
            Text {
                id: turnDigitsText
                Layout.preferredWidth: root.maxDigitsWidth
                Layout.alignment: Qt.AlignVCenter
                horizontalAlignment: Text.AlignRight
                color: config.myPalette.windowText
                text: currentTurnBox.digitCount + (currentTurnBox.digitCount === 1 ? " digit" : " digits")
                onImplicitWidthChanged: root.updateColumnWidths()

                Timer {
                    interval: 60
                    repeat: true
                    running: turnDigitsMouseArea.pressed && (turnDigitsMouseArea.pressedButtons & Qt.LeftButton)
                    onTriggered: turnFlickable.scrollBy(40)
                }

                MouseArea {
                    id: turnDigitsMouseArea
                    anchors.fill: parent
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    cursorShape: (turnFlickable.contentWidth > turnFlickable.width) ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onClicked: (mouse) => {
                        if (mouse.button === Qt.LeftButton) {
                            turnFlickable.forceActiveFocus()
                            turnFlickable.scrollBy(80)
                        } else if (mouse.button === Qt.RightButton) {
                            turnCopyMenu.popup()
                        }
                    }
                }
            }
        }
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

                // Column 1: Player name (left-click slow scrolls left, right-click opens copy menu)
                Text {
                    id: nameText
                    Layout.preferredWidth: root.maxNameWidth
                    Layout.alignment: Qt.AlignVCenter
                    horizontalAlignment: Text.AlignLeft
                    elide: Text.ElideRight
                    color: config.myPalette.windowText
                    // font.bold: index === GamePlay.currentPlayer
                    text: GamePlay.getPlayerName(index)
                    onImplicitWidthChanged: root.updateColumnWidths()

                    Timer {
                        id: leftScrollTimer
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
                        horizontalAlignment: (implicitWidth <= scoreFlickable.width)
                                             ? TextEdit.AlignRight
                                             : TextEdit.AlignLeft
                        color: config.myPalette.windowText
                        // font.bold: index === GamePlay.currentPlayer
                        text: currentScore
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
                    // font.bold: index === GamePlay.currentPlayer
                    text: digitCount + (digitCount === 1 ? " digit" : " digits")
                    onImplicitWidthChanged: root.updateColumnWidths()

                    Timer {
                        id: rightScrollTimer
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
    }
}
