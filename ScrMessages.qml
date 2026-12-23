import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQml.Models

TableView {
    id: msgTable
    Layout.fillHeight: true
    Layout.fillWidth: true
    clip: true

    property bool newMessage: false
    property real maxTextWidth: 0

    TextMetrics {
        id: textMetrics
        text: "01.01.1970" //first column width
    }
/*
    SortFilterProxyModel {
        id: sortModel
        model: GamePlay.msgModel
        sorters: [
            RoleSorter {
                roleName: "when"
                sortOrder: Qt.DescendingOrder
            }
        ]
    }
*/
    Timer {
        id: relayoutTimer
        interval: 50
        repeat: false
        onTriggered: {
            if (msgTable.visible && msgTable.width > 0)
                msgTable.forceLayout()
        }
    }

    columnWidthProvider: function(column) {
        const colwidth = textMetrics.width
        return (column === 0) ? colwidth : Math.max(width - colwidth, maxTextWidth)
    }

    ScrollBar.vertical: ScrollBar { }
    ScrollBar.horizontal: ScrollBar { policy: ScrollBar.AsNeeded }

    model: GamePlay.msgModel

    delegate: Rectangle {
        id: delegateRect
        implicitHeight: msgText.height + 2
        color: (model.who !== undefined && model.who > -1)
               ? Qt.lighter(config.playercolors.get(model.who).itemColor)
               : config.myPalette.window
        Text {
            id: msgText
            leftPadding: 4
            rightPadding: 4
            text: display // FEATURE: messages: emoticons :-) = U+1F600
            onLinkActivated: (link)=> Qt.openUrlExternally(link)
            /* width: delegateRect.width
            wrapMode: (model.column === 1)
                       ? Text.WordWrap //wrap only the message
                       : Text.NoWrap */
            color: isDark(parent.color) //isDark() in mainwindow.qml
                       ? "white"
                       : "black"
            linkColor: isDark(config.myPalette.window)
                       ? Qt.lighter("#0000FF")
                       : "#0000FF"
            onImplicitWidthChanged: {
                if (model.column === 1 && implicitWidth > msgTable.maxTextWidth) {
                    msgTable.maxTextWidth = implicitWidth
                    relayoutTimer.restart()
                }
            }
            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.NoButton
                cursorShape: parent.hoveredLink ? Qt.PointingHandCursor : Qt.ArrowCursor
            }
        }
    }

    onContentHeightChanged: {
        newMessage = true
        /* if (contentHeight > height)
            contentY = contentHeight - height */
    } //show indicator on new messages

    onWidthChanged: relayoutTimer.restart()
}
