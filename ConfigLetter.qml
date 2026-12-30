import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qt.labs.qmlmodels

GridLayout {
    property alias cbLetterSet: cbLetterSet
    property alias sbJoker: sbJoker
    property alias sbPieces: sbPieces
    property alias sbRandoms: sbRandoms
    property alias rbReadingDirectionLTR: rbReadingDirectionLTR
    property alias rbReadingDirectionRTL: rbReadingDirectionRTL
    property alias cbHideComputerTiles: cbHideComputerTiles
    // property alias tvLetterSet: tvLetterSet

    function getLetterSetName() {
        //used at ScrNewGame
        var sResult = cbLetterSet.currentText
        if (sResult === "")
            sResult = qsTr("Special")
        return sResult
    }

    function checkDefault() {
        var comp = JSON.stringify(getLetterSet(-1))
        // sets can be identical like en_UK / en_US
        if ((cbLetterSet.currentIndex > -1)
                && (comp === JSON.stringify(getLetterSet(
                                                cbLetterSet.currentIndex))))
            return

        for (var i = 0; i < defaults.languages.length; i++)
            if (comp === JSON.stringify(getLetterSet(i))) {
                cbLetterSet.currentIndex = i
                return
            }

        cbLetterSet.currentIndex = -1
    }

    function getLetterSet(index) {
        var letterlist = []
        if (index === -1)
            for (var i = 0; i < tmLetterSet.rowCount; i++) {
                var r = tmLetterSet.rows[i]
                if (!r.letter || r.letter.toString().trim() === "")
                    continue
                letterlist.push(r.letter.toString().trim())
                letterlist.push(Math.max(0, r.value))
                letterlist.push(Math.max(0, r.count))
            }
        else
            letterlist = defaults.languages[index].letters
        return letterlist
    }

    function setLetterSet(letterlist) {
        tmLetterSet.clear()
        for (var i = 0; i < letterlist.length; i += 3)
            tmLetterSet.appendRow({
                                      "letter": letterlist[i + 0],
                                      "value": parseInt(letterlist[i + 1]),
                                      "count": parseInt(letterlist[i + 2])
                                  })
        checkDefault()
        tvLetterSet.modelChanged() //update sum
    }

    function updateLetterSum() {
        var nSum = 0
        if (tmLetterSet)
            for (var i = 0; i < tmLetterSet.rowCount; i++) {
                var row = tmLetterSet.getRow(i)
                if (row.letter && row.letter.toString().trim() !== "" && row.count > 0)
                    nSum += row.count
            }
        nSum += (sbJoker ? sbJoker.value : 0) + (sbRandoms ? sbRandoms.value : 0)
        lbNumberOfLetters.text = nSum.toString()
    }

    columns: 2
    columnSpacing: 8
    rowSpacing: 8
    // height: scrollView.height - 10

    property int multiplier: 1

    TableModel {
        id: tmLetterSet
        TableModelColumn { display: "letter" }
        TableModelColumn { display: "value" }
        TableModelColumn { display: "count" }
    }
    ColorLabel {
        id: lbLetterSet
        Layout.alignment: Qt.AlignRight
        Layout.leftMargin: 8
        Layout.topMargin: 8
        text: qsTr("Letter set:")
    }
    ColorComboBox {
        id: cbLetterSet

        Layout.topMargin: 8
        Layout.minimumWidth: 100
        Layout.preferredWidth: tvLetterSet.width - sbLetterSet.width
        model: defaults.languages
        textRole: "nativeName"

        onCurrentIndexChanged: {
            if (currentIndex >= 0)
                setLetterSet(defaults.languages[currentIndex].letters)
            // setLetterSet() can change the index
            if (currentIndex >= 0) {
                sbJoker.value = defaults.languages[currentIndex].numberOfJokers
                sbPieces.value = defaults.languages[currentIndex].numberOfLetters
                sbRandoms.value = defaults.languages[currentIndex].numberOfRandoms
                rbReadingDirectionLTR.checked
                        = defaults.languages[currentIndex].readingDirection === Qt.LeftToRight
                rbReadingDirectionRTL.checked
                        = defaults.languages[currentIndex].readingDirection === Qt.RightToLeft

                if (!config.isApplyingConfig) {
                    var targetDic = defaults.languages[currentIndex].dicFile
                    var excludedCat = defaults.languages[currentIndex].excludedCat
                    if (targetDic !== "" && configDictionary.dictionaryFile === targetDic) {
                        configDictionary.applyExcludedCategories(excludedCat)
                    } else if (targetDic !== "") {
                        configDictionary.pendingExcludedCat = excludedCat
                        GamePlay.loadDictionary(targetDic, "")
                    }
                }
            }
        }
    }
    ColorLabel {
        id: lbLetterDistribution
        Layout.alignment: Qt.AlignTop | Qt.AlignRight
        Layout.leftMargin: 8
        Layout.topMargin: horizontalHeader.height / 2 - font.pixelSize / 2
        text: qsTr("Letter distribution:")
    }
    ColumnLayout {
        id: layoutLetterSet
        HorizontalHeaderView {
            id: horizontalHeader
            syncView: tvLetterSet
            // requires +6.5(.1?), is needed because of QTBUG-115001
            resizableColumns: false
            model: [qsTr("Letter"), qsTr("Points"), qsTr("Count")]
            delegate: Rectangle {
                implicitWidth: text.implicitWidth
                implicitHeight: Math.max(horizontalHeader.height,
                                         text.implicitHeight + 4)
                color: myPalette.mid
                border.color: myPalette.midlight
                Text {
                    id: text
                    text: modelData
                    color: myPalette.windowText
                    width: parent.width
                    height: parent.height
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
        TableView {
            id: tvLetterSet
            keyNavigationEnabled: true
            pointerNavigationEnabled: true
            property bool movingAcrossRow: false
            boundsBehavior: Flickable.StopAtBounds
            columnWidthProvider: function(column) { return 75 }
            Layout.preferredWidth: 225 + sbLetterSet.width
            Layout.minimumHeight: 200
            Layout.preferredHeight: 220
            ScrollBar.vertical: ScrollBar {
                id: sbLetterSet
                policy: Qt.ScrollBarAlwaysOn
            }
            clip: true
            model: tmLetterSet

            selectionModel: ItemSelectionModel {
                id: selectionModel
                model: tvLetterSet.model
            }

            Connections {
                target: Qt.inputMethod
                function onVisibleChanged() {
                    if (Qt.inputMethod.visible && configLetter.visible) {
                        Qt.callLater(function() {
                            var cur = selectionModel.currentIndex
                            if (cur.valid) {
                                tvLetterSet.positionViewAtRow(cur.row, TableView.Contain)
                            }
                            // Also scroll the outer ScrConfig Flickable/ScrollView if available
                            var p = tvLetterSet.mapToItem(null, 0, tvLetterSet.height)
                            var kbTop = Qt.inputMethod.keyboardRectangle.y
                            if (kbTop > 0 && p.y > kbTop) {
                                var flick = tvLetterSet.parent
                                while (flick && !flick.hasOwnProperty("contentY"))
                                    flick = flick.parent
                                if (flick) {
                                    flick.contentY += (p.y - kbTop + 16)
                                }
                            }
                        })
                    }
                }
            }

            function appendEmptyRowAndEdit(targetCol) {
                var col = (targetCol !== undefined) ? targetCol : 0
                var newRow = tmLetterSet.rowCount
                tmLetterSet.appendRow({ "letter": "", "value": -1, "count": -1 })
                var table = tvLetterSet, model = tmLetterSet, sel = selectionModel
                Qt.callLater(function() {
                    if (!table) return
                    table.forceLayout()
                    table.positionViewAtRow(newRow, TableView.AlignBottom)
                    Qt.callLater(function() {
                        if (!table) return
                        var idx = model.index(newRow, col)
                        sel.setCurrentIndex(idx, ItemSelectionModel.ClearAndSelect)
                        table.edit(idx)
                    })
                })
            }

            function checkAndRemoveEmptyRow(rowIdx) {
                if (isRowEmpty(rowIdx))
                    tmLetterSet.removeRow(rowIdx)
            }

            function isRowEmpty(rowIdx) {
                if (rowIdx < 0 || rowIdx >= tmLetterSet.rowCount)
                    return false
                var r = tmLetterSet.getRow(rowIdx)
                var emptyLetter = (r.letter === undefined || r.letter.toString().trim() === "")
                var emptyValue = (r.value === undefined || r.value < 0)
                var emptyCount = (r.count === undefined || r.count < 0)
                return emptyLetter && emptyValue && emptyCount
            }

            /* function removeAllEmptyRows() {
                for (var i = tmLetterSet.rowCount - 1; i >= 0; i--) {
                    var r = tmLetterSet.getRow(i)
                    var emptyLetter = !r.letter || r.letter.toString().trim() === ""
                    var emptyValue = (r.value === undefined || r.value < 0)
                    var emptyCount = (r.count === undefined || r.count < 0)
                    if (emptyLetter && emptyValue && emptyCount) {
                        tmLetterSet.removeRow(i)
                    }
                }
            } */

            function navigate(dRow, dCol, keepEditing, wrapRow) {
                var cur = selectionModel.currentIndex
                if (!cur.valid) return
                var r = cur.row, c = cur.column
                var table = tvLetterSet, model = tmLetterSet, sel = selectionModel

                if (keepEditing) {
                    if (dCol !== 0) movingAcrossRow = true
                    closeEditor()
                }

                Qt.callLater(function() {
                    var removed = keepEditing && dRow !== 0 && table.isRowEmpty(r)
                    if (removed) model.removeRow(r)

                    var nextRow = removed ? r + (dRow < 0 ? -1 : 0) : r + dRow
                    var nextCol = c + dCol

                    if (wrapRow && nextCol > 2) {
                        nextCol = 0
                        nextRow = removed ? r : r + 1
                    }

                    if ((dRow > 0 || wrapRow) && nextRow >= model.rowCount) {
                        if (!table.isRowEmpty(model.rowCount - 1))
                            table.appendEmptyRowAndEdit(nextCol)
                        else if (keepEditing)
                            table.edit(model.index(model.rowCount - 1, nextCol))
                    } else if (nextRow >= 0 && nextRow < model.rowCount && nextCol >= 0 && nextCol <= 2) {
                        var idx = model.index(nextRow, nextCol)
                        sel.setCurrentIndex(idx, ItemSelectionModel.ClearAndSelect)
                        table.positionViewAtRow(nextRow, TableView.Contain)
                        if (keepEditing) table.edit(idx)
                    }
                    if (keepEditing) table.modelChanged()
                    table.movingAcrossRow = false
                })
            }

            Keys.onDownPressed: (e) => { navigate(1, 0, false, false); e.accepted = true }
            Keys.onUpPressed: (e) => { navigate(-1, 0, false, false); e.accepted = true }
            Keys.onLeftPressed: (e) => { navigate(0, -1, false, false); e.accepted = true }
            Keys.onRightPressed: (e) => { navigate(0, 1, false, false); e.accepted = true }
            Keys.onReturnPressed: (e) => {
                var cur = selectionModel.currentIndex
                if (cur.valid) { edit(cur); e.accepted = true }
            }
            Keys.onEnterPressed: Keys.onReturnPressed

            delegate: Rectangle {
                id: rcLetterSet
                required property int row
                required property int column
                required property bool editing
                required property bool current
                required property bool selected
                required property var display

                implicitWidth: 75
                implicitHeight: 20
                color: (current || selected) && !editing ? myPalette.highlight : myPalette.light
                border.width: 1
                border.color: myPalette.dark // midlight not visible on macOS

                Text {
                    // Display blank when numeric sentinel is -1
                    text: (column === 0) ? (display ?? "") : (display < 0 ? "" : display)
                    visible: !editing
                    padding: 2
                    color: (current || selected) ? myPalette.highlightedText : myPalette.windowText
                    anchors.centerIn: parent
                }

                TapHandler {
                    onTapped: (eventPoint, button) => {
                        tvLetterSet.forceActiveFocus()
                        var idx = tmLetterSet.index(row, column)
                        selectionModel.setCurrentIndex(idx, ItemSelectionModel.ClearAndSelect)
                        if (eventPoint.device.type === PointerDevice.TouchScreen
                                || Qt.platform.os === "android"
                                || Qt.platform.os === "ios") {
                            tvLetterSet.edit(idx)
                        }
                    }
                }

                TableView.editDelegate: TextInput {
                    // Use rcLetterSet.row and rcLetterSet.column instead of declaring required properties here
                    id: textField
                    readonly property int row: rcLetterSet.row
                    readonly property int column: rcLetterSet.column
                    readonly property var display: rcLetterSet.display
                    // Now row, column, and display are guaranteed to exist directly on textField
                    anchors.fill: parent
                    horizontalAlignment: TextInput.AlignHCenter
                    verticalAlignment: TextInput.AlignVCenter
                    text: (column === 0) ? (display ?? "") : (display < 0 ? "" : display)
                    color: myPalette.text
                    selectionColor: myPalette.highlight
                    selectedTextColor: myPalette.highlightedText
                    inputMethodHints: (column === 0) ? Qt.ImhNoPredictiveText : Qt.ImhDigitsOnly

                    function handleEditEnter(e) {
                        if (Qt.platform.os === "android" || Qt.platform.os === "ios") {
                            commitAndNavigate(0, 1, true)
                        } else {
                            var r = row
                            var table = tvLetterSet
                            commitText()
                            table.closeEditor()
                            table.forceActiveFocus()
                            Qt.callLater(function() {
                                if (table) {
                                    table.checkAndRemoveEmptyRow(r)
                                    table.modelChanged()
                                }
                            })
                        }
                        e.accepted = true
                    }

                    function commitText() {
                        var trimmed = text.trim()
                        var val = (column === 0) ? trimmed : (trimmed === "" ? -1 : parseInt(trimmed))
                        tmLetterSet.setData(tmLetterSet.index(row, column), val)
                    }

                    function commitAndNavigate(dRow, dCol, wrapRow) {
                        commitText()
                        tvLetterSet.navigate(dRow, dCol, true, wrapRow)
                    }

                    Component.onCompleted: {
                        forceActiveFocus()
                        selectAll()
                    }

                    validator: RegularExpressionValidator {
                        // Allow empty string so fields can be cleared to trigger row deletion
                        regularExpression: (column === 0) ? /.*/ : /^(\d|[1-9][0-9]*)?$/
                    }

                    // Mobile virtual keyboard "Next / Done / Enter" support
                    Keys.onDownPressed: (e) => { commitAndNavigate(1, 0, false); e.accepted = true }
                    Keys.onUpPressed: (e) => { commitAndNavigate(-1, 0, false); e.accepted = true }
                    Keys.onReturnPressed: (e) => handleEditEnter(e)
                    Keys.onEnterPressed: (e) => handleEditEnter(e)

                    Keys.onLeftPressed: (e) => {
                        if (selectedText !== "" || cursorPosition > 0 || column === 0) {
                            e.accepted = false
                            return
                        }
                        commitAndNavigate(0, -1, false)
                        e.accepted = true
                    }

                    Keys.onRightPressed: (e) => {
                        if (selectedText !== "" || cursorPosition < text.length || column === 2) {
                            e.accepted = false
                            return
                        }
                        commitAndNavigate(0, 1, false)
                        e.accepted = true
                    }

                    TableView.onCommit: {
                        var r = row
                        commitText()
                        var table = tvLetterSet
                        Qt.callLater(function() {
                            if (table) {
                                if (!table.movingAcrossRow)
                                    table.checkAndRemoveEmptyRow(r)
                                table.modelChanged()
                            }
                        })
                    }
                }
            }

            onModelChanged: {
                checkDefault()
                updateLetterSum()
            }
        }
        GridLayout {
            columns: 3
            Layout.fillWidth: true
            Layout.rightMargin: 10

            ColorButton {
                id: btnAddLetterRow
                text: "+"
                implicitWidth: sbMultiplier.height
                implicitHeight: sbMultiplier.height
                Layout.alignment: Qt.AlignLeft
                onClicked: {
                    var cur = selectionModel.currentIndex
                    var targetCol = cur.valid ? cur.column : 0
                    if (tmLetterSet.rowCount > 0 && tvLetterSet.isRowEmpty(tmLetterSet.rowCount - 1)) {
                        var idx = tmLetterSet.index(tmLetterSet.rowCount - 1, targetCol)
                        selectionModel.setCurrentIndex(idx, ItemSelectionModel.ClearAndSelect)
                        tvLetterSet.positionViewAtRow(tmLetterSet.rowCount - 1, TableView.AlignBottom)
                        tvLetterSet.edit(idx)
                    } else {
                        tvLetterSet.appendEmptyRowAndEdit(targetCol)
                    }
                }
                ToolTip {
                    text: qsTr("Add new letter row")
                    visible: btnAddLetterRow.hovered
                    delay: 1000
                    timeout: 5000
                }
            }

            ColorLabel {
                id: lbMultiplier
                text: qsTr("Multiplier:")
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignRight
            }

            ColorSpinBox {
                id: sbMultiplier
                Layout.preferredWidth: 75
                from: 1
                value: 1
                onValueChanged: {
                    if (!isStepping) {
                        var idx
                        var z
                        for (var i = 0; i < tmLetterSet.rowCount; i++) {
                            z = tmLetterSet.getRow(i).count
                            if (z > 0) {
                                idx = tvLetterSet.model.index(i, 2)
                                tmLetterSet.setData(idx, (z / multiplier) * value)
                            }
                        }
                        updateLetterSum()
                        multiplier = value
                    }
                }
            }

            Item {
                Layout.fillWidth: true
            }

            ColorLabel {
                text: qsTr("Total number of letters:")
                Layout.alignment: Qt.AlignRight
            }

            RowLayout {
                ColorLabel {
                    id: lbNumberOfLetters
                }
                InfoTip {
                    tiptext: qsTr("The total number of tiles in the distribution including blanks and random letters")
                }
            }
        }
    }
    ColorLabel {
        id: lbJoker
        Layout.alignment: Qt.AlignRight
        Layout.leftMargin: 8
        text: qsTr("Blank tiles:")
    }
    RowLayout {
        ColorSpinBox {
            id: sbJoker
            value: 2
            onValueChanged: {
                if (!isStepping) {
                    config.numberOfJokers = value
                    updateLetterSum()
                }
            }
        }
        InfoTip {
            tiptext: qsTr("The number of blank tiles, also known as jokers, will be added to the letter set")
        }
    }
    ColorLabel {
        id: lbPieces
        Layout.alignment: Qt.AlignRight
        Layout.leftMargin: 8
        text: qsTr("Letters on rack:")
    }
    RowLayout {
        ColorSpinBox {
            id: sbPieces
            value: 7
            onValueChanged: if (!isStepping) config.numberOfLettersOnRack = value
        }
        InfoTip {
            tiptext: qsTr("You can define how many tiles should be available on the rack")
        }
    }
    ColorLabel {
        id: lbRandoms
        Layout.alignment: Qt.AlignRight
        Layout.leftMargin: 8
        text: qsTr("Random letters:")
    }
    RowLayout {
        ColorSpinBox {
            id: sbRandoms
            value: 0
            onValueChanged: {
                if (!isStepping) {
                    config.numberOfRandomLetters = value
                    updateLetterSum()
                }
            }
        }
        InfoTip {
            tiptext: qsTr("Random letters are picked from the distribution, also in case of zero count, and will be added to the letter set")
        }
    }
    ColorLabel {
        id: lbReadingDirection
        Layout.alignment: Qt.AlignRight
        Layout.leftMargin: 8
        text: qsTr("Reading direction:")
    }
    RowLayout {
        id: layoutReadingDirection
        ColorRadioButton {
            id: rbReadingDirectionLTR
            text: qsTr("left to right")
            onCheckedChanged: if (checked)
                                  config.ltr = true
        }
        ColorRadioButton {
            id: rbReadingDirectionRTL
            text: qsTr("right to left")
            onCheckedChanged: if (checked)
                                  config.ltr = false
        }
    }
    Item {}
    RowLayout {
        ColorCheckBox {
            id: cbHideComputerTiles
            text: qsTr("Hide computer's tiles")
            onCheckedChanged: config.hideComputerTiles = checked
        }
        InfoTip { tiptext: qsTr("Hide letters, values, and special tile icons on computer racks") }
    }
}
