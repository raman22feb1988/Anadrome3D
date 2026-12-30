import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: scoringDialog
    title: qsTr("Scoring")
    modal: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(parent ? parent.width - 32 : 520, 560)
    height: Math.min(parent ? parent.height - 48 : 600, 620)
    standardButtons: Dialog.Close

    ListView {
        id: lvScoring
        anchors.fill: parent
        clip: true
        spacing: 8
        model: config.colors
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

        delegate: Item {
            // Hide "Wall" (index 40) and "Pieces" (index 41) which have empty descriptions or non-board roles
            readonly property bool showRow: index < config.colors.count - 2 && itemDescription !== ""
            visible: showRow
            width: lvScoring.width - 16
            height: showRow ? rowContent.implicitHeight + 6 : 0

            RowLayout {
                id: rowContent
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
                        source: itemImage !== "" ? itemImage : ""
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
