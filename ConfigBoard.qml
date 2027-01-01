import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

GridLayout {
    //aliases required for save/loadConfig in ScrConfig
    property alias cbMarkers: cbMarkers
    property alias rb2D: rb2D
    property alias rb3D: rb3D
    property alias sbSize: sbSize
    property alias cbPlayerColors: cbPlayerColors
    property alias cbRomanLabels: cbRomanLabels
    property int selectedTileType: 1

    //aliases for new game infobox
    property string boardName: cbDefaultBoard.currentText
    property bool updatingPreset: false
    columns: 2
    columnSpacing: 8
    rowSpacing: 8
    function checkDefault() {
        var comp = JSON.stringify(config.board)
        if (comp === JSON.stringify(defaults.boardClassicScrabble))
            cbDefaultBoard.currentIndex = 0
        else if (comp === JSON.stringify(defaults.boardSuperScrabble))
            cbDefaultBoard.currentIndex = 1
        else if (comp === JSON.stringify(defaults.boardClassicScrabble3D))
            cbDefaultBoard.currentIndex = 2
        else if (comp === JSON.stringify(defaults.boardSuperScrabble3D))
            cbDefaultBoard.currentIndex = 3
        else
            cbDefaultBoard.currentIndex = cbDefaultBoard.count - 1
    }

    function resizeBoard() {
        if (updatingPreset) return
        var tmp = [] // new Array(sbSize.value * sbSize.value)
        var lastSize
        var i, j, k, z, v

        if (rb3D.checked) {
            // Current config.board might be 2D (N^2) or 3D (N^3)
            var isCurrently3D = (Math.pow(Math.round(Math.cbrt(config.board.length)), 3) === config.board.length)
            lastSize = isCurrently3D
                       ? Math.round(Math.cbrt(config.board.length))
                       : Math.round(Math.sqrt(config.board.length))

            for (i = 0; i < sbSize.value; i++)
                for (j = 0; j < sbSize.value; j++)
                    for (k = 0; k < sbSize.value; k++) {
                        // Copy existing 3D layers if already 3D, or copy the 2D board onto level 0 (or all levels)
                        z = isCurrently3D
                            ? (i * lastSize * lastSize + j * lastSize + k)
                            : (i === 0 ? (j * lastSize + k) : -1)
                        v = i * sbSize.value * sbSize.value + j * sbSize.value + k
                        tmp[v] = (z >= 0 && z < config.board.length && !isNaN(config.board[z]))
                                 ? config.board[z] : 1
                    }
        } else {
            var isCurrently3D_2d = (Math.pow(Math.round(Math.cbrt(config.board.length)), 3) === config.board.length)
            lastSize = isCurrently3D_2d
                       ? Math.round(Math.cbrt(config.board.length))
                       : Math.round(Math.sqrt(config.board.length))

            for (i = 0; i < sbSize.value; i++)
                for (j = 0; j < sbSize.value; j++) {
                    z = i * lastSize + j
                    v = i * sbSize.value + j
                    tmp[v] = (z < config.board.length && !isNaN(config.board[z]))
                             ? config.board[z] : 1
                }
        }
        config.board = tmp.slice()
        checkDefault()
    }

    function fillBoard() {
        var tmp = config.board.slice()
        for (var i = 0; i < tmp.length; i++)
            tmp[i] = selectedTileType
        config.board = tmp
        checkDefault()
        config.boardChanged()
    }

    Dialog {
        id: confirmFillDialog
        title: qsTr("Confirm Fill")
        modal: true
        anchors.centerIn: Overlay.overlay
        standardButtons: Dialog.Yes | Dialog.No

        Label {
            text: qsTr("Overwrite all squares on the board with the selected tile type?")
        }

        onAccepted: fillBoard()
    }

    //needed on Android with dark mode
    ColorLabel {
        id: lbPreset
        Layout.leftMargin: 8
        Layout.topMargin: 8
        text: qsTr("Preset:")
        Layout.alignment: Qt.AlignRight
    }
    ColorComboBox {
        id: cbDefaultBoard

        Layout.minimumWidth: 100
        Layout.preferredWidth: 250
        Layout.topMargin: 8

        model: [qsTr("Classic"), qsTr("Super Scrabble"), qsTr(
                "Scrabble 3D"), qsTr("Super Scrabble 3D"), qsTr("User-defined")]

        onCurrentIndexChanged: {
            updatingPreset = true
            try {
                switch (currentIndex) {
                case 0:
                    config.board = defaults.boardClassicScrabble.slice()
                    rb2D.checked = true
                    break
                case 1:
                    config.board = defaults.boardSuperScrabble.slice()
                    rb2D.checked = true
                    break
                case 2:
                    config.board = defaults.boardClassicScrabble3D.slice()
                    rb3D.checked = true
                    break
                case 3:
                    config.board = defaults.boardSuperScrabble3D.slice()
                    rb3D.checked = true
                    break
                default:
                    break
                }
                if (currentIndex < cbDefaultBoard.count - 1) {
                    sbSize.value = rb3D.checked
                        ? Math.round(Math.cbrt(config.board.length)) // cubic root = 14.99999
                        : Math.sqrt(config.board.length)
                }
            }
            finally {
                updatingPreset = false
            }
        }
    }
    ColorLabel {
        id: lbDimensions
        leftPadding: 8
        text: qsTr("Dimension:")
        Layout.alignment: Qt.AlignRight
    }
    RowLayout {
        id: rl2D3D
        ColorRadioButton {
            id: rb2D
            checked: true
            text: qsTr("2D")
            onCheckedChanged: {
                if (checked) {
                    config.bIs3D = false
                    resizeBoard()
                }
            }
        }
        ColorRadioButton {
            id: rb3D
            text: qsTr("3D")
            onCheckedChanged: {
                if (checked) {
                    config.bIs3D = true
                    resizeBoard()
                }
            }
        }
    }
    ColorLabel {
        id: lbBoardSize
        leftPadding: 8
        text: qsTr("Board size:")
        Layout.alignment: Qt.AlignRight
    }
    ColorSpinBox {
        id: sbSize
        value: 15
        onValueChanged: if (!isStepping) resizeBoard()
    }
    ColorLabel {
        id: lbTilePalette
        leftPadding: 8
        text: qsTr("Tile type:")
        Layout.alignment: Qt.AlignTop | Qt.AlignRight
    }

    GridLayout {
        id: glTilePalette
        columns: 15
        columnSpacing: 2
        rowSpacing: 2

        Repeater {
            model: colors.count > 0 ? colors.count - 1 : 0
            Rectangle {
                property int tileSize: Math.max(24, Math.floor((Math.max(200, rightPane.width - 200)) / 15) - 2)
                Layout.preferredWidth: tileSize
                Layout.preferredHeight: tileSize
                color: colors.get(index).itemColor
                z: selectedTileType === index ? 1 : 0
                // border.width: selectedTileType === index ? 2 : 0.5
                // border.color: selectedTileType === index ? "#ffffff" : "#444444"

                Rectangle {
                    visible: selectedTileType === index
                    anchors.fill: parent
                    anchors.margins: -2
                    color: "transparent"
                    border.width: 2
                    border.color: myPalette.windowText
                    z: -1
                }

                Image {
                    source: colors.get(index).itemImage
                    anchors.fill: parent
                    // anchors.margins: selectedTileType === index ? 3 : 0
                }

                ToolTip.visible: paletteMouse.containsMouse
                ToolTip.text: colors.get(index).itemDescription

                MouseArea {
                    id: paletteMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: selectedTileType = index
                }
            }
        }
    }
    ColorLabel {
        id: lbSymmetry
        leftPadding: 8
        text: qsTr("Symmetry:")
        Layout.alignment: Qt.AlignRight
    }

    RowLayout {
        id: rlSymmetry
        spacing: 12

        ColorButton {
            id: btnFill
            text: qsTr("Fill")
            onClicked: confirmFillDialog.open()
        }

        ColorCheckBox {
            id: cbSymmetryX
            text: qsTr("Abscissa")
        }

        ColorCheckBox {
            id: cbSymmetryY
            text: qsTr("Ordinate")
        }

        ColorCheckBox {
            id: cbSymmetryZ
            text: qsTr("Applicate")
            visible: rb3D.checked
        }
    }
    ColorLabel {
        id: lbBonusFields
        leftPadding: 8
        text: qsTr("Bonus fields:")
        Layout.alignment: Qt.AlignTop | Qt.AlignRight
    }
    RowLayout {
        Item {
            implicitWidth: glBonusFields.implicitWidth
            implicitHeight: glBonusFields.implicitHeight

            GridLayout {
                id: glBonusFields
                columns: sbSize.value
                columnSpacing: 0
                rowSpacing: 0
                antialiasing: true

                Repeater {
                    model: sbSize.value * sbSize.value
                    Rectangle {
                        Layout.minimumWidth: 10
                        Layout.minimumHeight: 10
                        property int nSize: Math.max(200, rightPane.width - 200)
                        Layout.preferredWidth: nSize / sbSize.value
                        Layout.preferredHeight: nSize / sbSize.value
                        property int i: index + sbSize.value * sbSize.value * (pos3D.value - 1)
                        color: colors.get(config.board[i]).itemColor
                        border.width: 0.1
                        Image {
                            source: colors.get(config.board[i]).itemImage
                            anchors.fill: parent
                        }
                    }
                }
            }

            MouseArea {
                /* Layout.columnSpan: sbSize.value
                anchors.fill: parent */
                anchors.fill: glBonusFields
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                preventStealing: true

                function paintAt(mouseX, mouseY) {
                    var N = sbSize.value
                    var col = Math.floor(mouseX / (width / N))
                    var row = Math.floor(mouseY / (height / N))
                    if (col < 0 || col >= N || row < 0 || row >= N)
                        return

                    var layer = rb3D.checked ? (pos3D.value - 1) : 0
                    var xs = cbSymmetryX.checked ? [col, N - 1 - col] : [col]
                    var ys = cbSymmetryY.checked ? [row, N - 1 - row] : [row]
                    var zs = (rb3D.checked && cbSymmetryZ.checked) ? [layer, N - 1 - layer] : [layer]

                    var changed = false
                    for (var zi = 0; zi < zs.length; zi++) {
                        for (var yi = 0; yi < ys.length; yi++) {
                            for (var xi = 0; xi < xs.length; xi++) {
                                var idx = zs[zi] * N * N + ys[yi] * N + xs[xi]
                                if (config.board[idx] !== selectedTileType) {
                                    config.board[idx] = selectedTileType
                                    changed = true
                                }
                            }
                        }
                    }

                    if (changed) {
                        checkDefault()
                        config.boardChanged()
                    }
                }

                onPressed: (mouse) => paintAt(mouse.x, mouse.y)
                onPositionChanged: (mouse) => {
                    if (pressed)
                        paintAt(mouse.x, mouse.y)
                }
            }

            /* onWidthChanged: {
                scrollView.contentHeight = configBoard.height + 50
                lbBonusFields.height = height
            } */
        }
        InfoTip {
            Layout.alignment: Qt.AlignTop
            // tiptext: qsTr("Click the fields to iterate through types")
            tiptext: qsTr("Select a tile type above, then click or drag on board fields to assign it")
        }
    }
    RowLayout {
        id: rl3DSlider
        Layout.column: 1
        Layout.row: 6
        visible: rb3D.checked
        ColorLabel {
            text: qsTr("Level:")
        }
        Slider {
            id: pos3D
            from: 1
            to: rb3D.checked ? Math.round(Math.cbrt(config.board.length)) : 1
            snapMode: Slider.SnapAlways
            stepSize: 1
        }
        ColorLabel {
            text: pos3D.value
        }
        InfoTip {
            tiptext: qsTr("Use the slider to access the levels in the 3D cube")
        }
    }
    ColorLabel {
        id: lbBonusMarker
        leftPadding: 8
        text: qsTr("Bonus markers:")
        Layout.alignment: Qt.AlignRight
    }
    ColorCheckBox {
        id: cbMarkers
        text: qsTr("Enabled")
        onCheckedChanged: config.bMarkers = checked
    }
    ColorLabel {
        id: lbColors
        leftPadding: 8
        text: qsTr("Colors:")
        Layout.alignment: Qt.AlignRight
    }
    ColorPicker {
        id: cpColors
        Layout.preferredWidth: Math.max(cpColors.implicitWidth, cpPlayerColors.implicitWidth, glBonusFields.width)
        pickerColors: config.colors
    }
    ColorLabel {
        id: lbPlayerColors
        leftPadding: 8
        text: qsTr("Player colors:")
        Layout.alignment: Qt.AlignRight
    }
    ColorPicker {
        id: cpPlayerColors
        Layout.preferredWidth: Math.max(cpColors.implicitWidth, cpPlayerColors.implicitWidth, glBonusFields.width)
        pickerColors: config.playercolors
        defaultIndex: 0
    }
    ColorLabel {
        id: lbDummy
        text: ""
    }
    ColorCheckBox {
        id: cbPlayerColors
        text: qsTr("Use on board")
        checkState: Qt.Checked
        onCheckedChanged: config.bColoredPlayers = checked
    }
    ColorLabel {
        text: ""
    }
    RowLayout {
        ColorCheckBox {
            id: cbRomanLabels
            text: qsTr("Co-ordinates with Roman labels")
            onCheckedChanged: config.romanLabels = checked
        }
        InfoTip { tiptext: qsTr("Use Roman numerals instead of Greek letters for z-axis coordinates") }
    }
}
