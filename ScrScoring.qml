import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: scoring
    title: qsTr("Scoring")
    standardButtons: Dialog.Close
    modal: true
    clip: true

    width: 500 > scrabble3D.width - 24 ? scrabble3D.width - 24 : 500
    height: 560 > scrabble3D.height - 48 ? scrabble3D.height - 48 : 560
    x: (scrabble3D.width - scoring.width) / 2
    y: (scrabble3D.height - scoring.height) / 2

    ListModel {
        id: scoringModel
    }

    Component.onCompleted: {
        var sections = [
            {
                heading: qsTr("1. First, letters may be revalued:"),
                indices: [39, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 37, 38, 19, 14]
            },
            {
                heading: qsTr("2. Then, category bonuses are applied to applicable letters:"),
                indices: [9, 8, 34, 35, 36]
            },
            {
                heading: qsTr("3. Then, single-letter bonuses are applied:"),
                indices: [1, 2, 3, 4, 40, 41, 42, 43, 12, 13, 15, 16, 17, 18, 20]
            },
            {
                heading: qsTr("4. Then, letter values are combined into a word score:"),
                indices: [10]
            },
            {
                heading: qsTr("5. Then, word bonuses are applied:"),
                indices: [5, 6, 7, 11]
            }
        ]

        for (var s = 0; s < sections.length; ++s) {
            scoringModel.append({ "isHeader": true, "headerText": sections[s].heading, "colorIdx": -1 })
            var idxs = sections[s].indices
            for (var j = 0; j < idxs.length; ++j) {
                scoringModel.append({ "isHeader": false, "headerText": "", "colorIdx": idxs[j] })
            }
        }
    }

    ListView {
        id: lvScoring
        anchors.fill: parent
        anchors.margins: 8
        clip: true
        spacing: 8
        model: scoringModel
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

        delegate: Item {
            width: lvScoring.width - 14
            height: isHeader ? headingLabel.implicitHeight + 10 : itemRow.implicitHeight + 4

            readonly property var colorEntry: (!isHeader && colorIdx >= 0 && colorIdx < config.colors.count)
                                              ? config.colors.get(colorIdx)
                                              : null

            Label {
                id: headingLabel
                visible: isHeader
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 2
                text: headerText
                font.bold: true
                font.pixelSize: Qt.application.font.pixelSize + 2
                color: config.myPalette.windowText
                wrapMode: Text.WordWrap
            }

            RowLayout {
                id: itemRow
                visible: !isHeader && colorEntry !== null
                anchors.left: parent.left
                anchors.right: parent.right
                spacing: 10

                Rectangle {
                    Layout.preferredWidth: 32
                    Layout.preferredHeight: 32
                    Layout.alignment: Qt.AlignTop
                    color: colorEntry ? colorEntry.itemColor : "transparent"
                    border.color: colorEntry ? Qt.darker(colorEntry.itemColor, 1.3) : "transparent"
                    radius: 3

                    Image {
                        anchors.fill: parent
                        anchors.margins: 2
                        source: colorEntry ? colorEntry.itemImage : ""
                        fillMode: Image.PreserveAspectFit
                        visible: colorEntry !== null && colorEntry.itemImage !== ""
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Label {
                        Layout.fillWidth: true
                        text: colorEntry ? colorEntry.itemName : ""
                        font.bold: true
                        color: config.myPalette.windowText
                        wrapMode: Text.WordWrap
                    }

                    Label {
                        Layout.fillWidth: true
                        text: colorEntry ? colorEntry.itemDescription : ""
                        color: config.myPalette.windowText
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }
    }
}
