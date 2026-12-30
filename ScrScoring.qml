import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: scoring
    title: qsTr("Scoring")
    standardButtons: Dialog.Close
    modal: true
    clip: true

    width: 480 > scrabble3D.width - 24 ? scrabble3D.width - 24 : 480
    height: 540 > scrabble3D.height - 48 ? scrabble3D.height - 48 : 540
    x: (scrabble3D.width - scoring.width) / 2
    y: (scrabble3D.height - scoring.height) / 2

    ListView {
        id: lvScoring
        anchors.fill: parent
        anchors.margins: 8
        clip: true
        spacing: 8
        model: config.colors
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

        delegate: Item {
            // Skip "Wall" (index 40) and "Pieces" (index 41) which have empty descriptions or non-board roles
            readonly property bool showRow: index < config.colors.count - 2 && itemDescription !== ""
            visible: showRow
            width: lvScoring.width - 14
            height: showRow ? rowLayout.implicitHeight + 4 : 0

            RowLayout {
                id: rowLayout
                anchors.fill: parent
                spacing: 10

                Rectangle {
                    Layout.preferredWidth: 32
                    Layout.preferredHeight: 32
                    Layout.alignment: Qt.AlignTop
                    color: itemColor
                    border.color: Qt.darker(itemColor, 1.3)
                    radius: 3

                    Image {
                        anchors.fill: parent
                        anchors.margins: 2
                        source: itemImage
                        fillMode: Image.PreserveAspectFit
                        visible: itemImage !== ""
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Label {
                        Layout.fillWidth: true
                        text: itemName
                        font.bold: true
                        color: config.myPalette.windowText
                        wrapMode: Text.WordWrap
                    }

                    Label {
                        Layout.fillWidth: true
                        text: itemDescription
                        color: config.myPalette.windowText
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }
    }
}
