import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtCore

ColumnLayout {
    id: root
    Layout.fillHeight: true
    Layout.fillWidth: true

    // TextMetrics { id: tm }
    FontMetrics { id: fm }
    readonly property real lineHeight: fm.height

    property var columnWidths: []
    property bool widthsInitialized: false
    property bool hasManualOverflow: false
    property var _roleName: ["move", "word", "value", "best", "time"]
    property int _sortIndex: 0
    property int _sortOrder: 0

    Settings {
        id: courseSettings
        category: "ScrGameCourse"
        property string savedColumnWidths: ""
        property bool savedManualOverflow: false
    }

    Component.onCompleted: {
        if (courseSettings.savedColumnWidths !== "") {
            try {
                let parsed = JSON.parse(courseSettings.savedColumnWidths)
                if (Array.isArray(parsed) && parsed.length === 5) {
                    root.columnWidths = parsed
                    root.hasManualOverflow = courseSettings.savedManualOverflow
                    root.widthsInitialized = true
                }
            } catch (e) {
                // Fallback to default width calculation on corrupted data
            }
        }
    }

    onColumnWidthsChanged: {
        if (root.widthsInitialized && root.columnWidths.length === 5) {
            courseSettings.savedColumnWidths = JSON.stringify(root.columnWidths)
        }
    }

    onHasManualOverflowChanged: {
        if (root.widthsInitialized) {
            courseSettings.savedManualOverflow = root.hasManualOverflow
        }
    }

    function bonusFitsOnFirstLine(valueStr, bonusVal, bonusWhoVal, isScrabbleVal, connectedStr) {
        if (bonusWhoVal <= -1) return true // No bonus to display
        if (connectedStr !== "") return false // Row is already 2 lines tall; place bonus on line 2

        let colWidth = (root.widthsInitialized && root.columnWidths.length > 2) ? root.columnWidths[2] : 60
        let scoreWidth = fm.advanceWidth(String(valueStr))
        let bonusStr = bonusVal > 0 ? "+" + bonusVal : String(bonusVal)
        let bonusWidth = fm.advanceWidth(bonusStr)
        // Score + 4px gap + bonus + 6px outer buffer
        let requiredWidth = scoreWidth + 4 + bonusWidth + 6 + (isScrabbleVal ? root.lineHeight + 4 : 0) // 6px horizontal padding buffer
        return requiredWidth <= colWidth // Account for the bingo icon width + 4px gap so it doesn't overlap
    }

    function autoFitColumn(colIndex) {
        if (colIndex < 0 || colIndex >= 5) return
        applyColumnWidth(colIndex, measureColumnContentWidth(colIndex))

        /* const pad = 12
        let headerText = String(statTable.model.headerData(colIndex, Qt.Horizontal) ?? "")
        let maxWidth = fm.advanceWidth(headerText) + 2 * pad

        let role = _roleName[colIndex]
        let rowCount = sortModel.rowCount()

        for (let r = 0; r < rowCount; r++) {
            let idx = sortModel.index(r, 0)
            let cellText = String(sortModel.data(idx, sortModel.roleForName(role)) ?? "")
            let cellWidth = fm.advanceWidth(cellText) + pad

            if (colIndex === 2) {
                let isBingo = Boolean(sortModel.data(idx, sortModel.roleForName("isScrabble")))
                let bWho = Number(sortModel.data(idx, sortModel.roleForName("bonuswho")) ?? -1)
                let bVal = Number(sortModel.data(idx, sortModel.roleForName("bonus")) ?? 0)
                let conn = String(sortModel.data(idx, sortModel.roleForName("connectedWords")) ?? "")

                if (isBingo) {
                    cellWidth += root.lineHeight + 4
                }
                // Include inline bonus width if it isn't forced to line 2 by connectedWords
                if (bWho > -1 && conn === "") {
                    let bStr = bVal > 0 ? "+" + bVal : String(bVal)
                    cellWidth += fm.advanceWidth(bStr) + 6
                }
            }

            if (cellWidth > maxWidth) {
                maxWidth = cellWidth
            }
        }

        applyColumnWidth(colIndex, Math.ceil(maxWidth))

        let newWidths = root.columnWidths.slice()
        newWidths[colIndex] = Math.max(30, Math.ceil(maxWidth))
        root.columnWidths = newWidths
        statTable.lastAvailableWidth = newWidths.reduce((sum, w) => sum + w, 0)
        statTable.forceLayout() */
    }

    function availableTableWidth() {
        const sbWidth = statVBar.visible ? statVBar.width : 0
        const spacingTotal = statTable.columnSpacing * 4
        return Math.max(150, statTable.width - sbWidth - spacingTotal)
    }

    function applyColumnWidth(colIndex, requestedWidth) {
        if (!root.widthsInitialized || root.columnWidths.length !== 5) return

        const minCol = 30
        const minWordCol = 40
        const totalAvailable = availableTableWidth()
        let newWidths = root.columnWidths.slice()

        if (colIndex === 1) {
            // Dragging/auto-fitting column 1 ("word"): adjust column 2 ("value") to absorb the delta
            newWidths[1] = Math.max(minWordCol, requestedWidth)
            let fixedSum = newWidths[0] + newWidths[3] + newWidths[4]
            newWidths[2] = Math.max(minCol, totalAvailable - fixedSum - newWidths[1])
        } else {
            // Dragging/auto-fitting any other column: column 1 ("word") absorbs the delta
            newWidths[colIndex] = Math.max(minCol, requestedWidth)
            let otherFixed = 0
            for (let i = 0; i < 5; i++) {
                if (i !== 1 && i !== colIndex) otherFixed += newWidths[i]
            }
            // Column 1 ("word") absorbs changes down to minWordCol; beyond that, table overflows horizontally
            newWidths[1] = Math.max(minWordCol, totalAvailable - otherFixed - newWidths[colIndex])
        }

        root.columnWidths = newWidths
        let totalWidth = newWidths.reduce((sum, w) => sum + w, 0)
        root.hasManualOverflow = totalWidth > totalAvailable + 0.5
        statTable.lastAvailableWidth = totalWidth
        statTable.forceLayout()
    }

    function resetColumnWidths() {
        const availableWidth = availableTableWidth()
        if (availableWidth <= 0) return

        const pad = 12
        var col = []
        for (var i = 0; i < 5; i++) {
            let headerText = String(statTable.model.headerData(i, Qt.Horizontal) ?? "")
            col[i] = fm.advanceWidth(headerText) + 2 * pad
        }
        col[1] = Math.max(40, availableWidth - col[0] - col[2] - col[3] - col[4])

        root.columnWidths = col
        root.widthsInitialized = true
        root.hasManualOverflow = false
        statTable.lastAvailableWidth = availableWidth
        statTable.forceLayout()
    }

    function measureColumnContentWidth(colIndex) {
        const pad = 12
        let headerText = String(statTable.model.headerData(colIndex, Qt.Horizontal) ?? "")
        let maxWidth = fm.advanceWidth(headerText) + 2 * pad

        let role = _roleName[colIndex]
        let rowCount = sortModel.rowCount()

        for (let r = 0; r < rowCount; r++) {
            let idx = sortModel.index(r, 0)
            let cellText = String(sortModel.data(idx, sortModel.roleForName(role)) ?? "")
            let cellWidth = fm.advanceWidth(cellText) + pad

            if (colIndex === 2) {
                let isBingo = Boolean(sortModel.data(idx, sortModel.roleForName("isScrabble")))
                let bWho = Number(sortModel.data(idx, sortModel.roleForName("bonuswho")) ?? -1)
                let bVal = Number(sortModel.data(idx, sortModel.roleForName("bonus")) ?? 0)
                let conn = String(sortModel.data(idx, sortModel.roleForName("connectedWords")) ?? "")

                if (isBingo) {
                    cellWidth += root.lineHeight + 4
                }
                if (bWho > -1 && conn === "") {
                    let bStr = bVal > 0 ? "+" + bVal : String(bVal)
                    cellWidth += fm.advanceWidth(bStr) + 6
                }
            }

            if (cellWidth > maxWidth) {
                maxWidth = cellWidth
            }
        }

        return Math.max(30, Math.ceil(maxWidth))
    }

    function autoFitAllColumns() {
        const totalAvailable = availableTableWidth()
        if (totalAvailable <= 0) return

        const minWordCol = 40
        let newWidths = [
            measureColumnContentWidth(0),
            0,
            measureColumnContentWidth(2),
            measureColumnContentWidth(3),
            measureColumnContentWidth(4)
        ]

        let fixedSum = newWidths[0] + newWidths[2] + newWidths[3] + newWidths[4]

        /* Scale fixed columns down proportionally only if they exceed available space minus minWordCol
        if (fixedSum > totalAvailable - minWordCol) {
            let scale = (totalAvailable - minWordCol) / fixedSum
            for (let i of [0, 2, 3, 4]) {
                newWidths[i] = Math.max(30, Math.floor(newWidths[i] * scale))
            }
            fixedSum = newWidths[0] + newWidths[2] + newWidths[3] + newWidths[4]
        } */

        newWidths[1] = Math.max(minWordCol, totalAvailable - fixedSum)

        root.columnWidths = newWidths
        let totalWidth = newWidths.reduce((sum, w) => sum + w, 0)
        root.hasManualOverflow = totalWidth > totalAvailable + 0.5
        statTable.lastAvailableWidth = totalWidth
        statTable.forceLayout()
    }

    function scrollTableHorizontally(event) {
        // Support Shift + vertical wheel as well as native horizontal wheel/trackpad gestures
        let delta = (event.modifiers & Qt.ShiftModifier)
                    ? (event.angleDelta.x !== 0 ? event.angleDelta.x : event.angleDelta.y)
                    : event.angleDelta.x

        if (delta === 0) {
            event.accepted = false
            return
        }

        let maxContentX = Math.max(0, statTable.contentWidth - statTable.width)
        if (maxContentX <= 0) {
            event.accepted = false
            return
        }

        // Standard mouse wheel notch is 120 units; scale to ~40px per notch
        let step = (delta / 120.0) * 40
        statTable.contentX = Math.max(0, Math.min(maxContentX, statTable.contentX - step))
        event.accepted = true
    }

    // TODO: SortFilterProxyModel needs to be on the Qt side
    // no key up/down when sorted possible, no true selection,
    // adding items when sorted not at the right position
    SortFilterProxyModel {
        id: sortModel
        model: GamePlay.gamecourseModel
        sorters: [
            FunctionSorter {
                id: customSorter
                sortOrder: _sortOrder === 0 ? Qt.DescendingOrder : Qt.AscendingOrder

                component RoleData: QtObject {
                    property var move
                    property string word
                    property string value
                    property string best
                    property string time
                }

                // Exact arbitrary-precision comparison for base-10 integer strings (mpz_class)
                function compareBigIntStrings(strA: string, strB: string): int {
                    let a = (strA && strA.length > 0) ? strA.trim() : "0";
                    let b = (strB && strB.length > 0) ? strB.trim() : "0";

                    let negA = a.startsWith("-");
                    let negB = b.startsWith("-");

                    if (negA) a = a.slice(1);
                    if (negB) b = b.slice(1);

                    // Strip any leading zeros
                    a = a.replace(/^0+/, "") || "0";
                    b = b.replace(/^0+/, "") || "0";

                    if (a === "0" && b === "0") return 0;
                    if (negA !== negB) return negA ? -1 : 1;

                    // Compare magnitude: length first, then character-by-character
                    let cmp = 0;
                    if (a.length !== b.length) {
                        cmp = a.length < b.length ? -1 : 1;
                    } else if (a !== b) {
                        cmp = a < b ? -1 : 1;
                    }

                    // Reverse magnitude order if both numbers are negative
                        return negA ? -cmp : cmp;
                    }

                function compare(lhsData: RoleData, rhsData: RoleData): int {
                    let role = _roleName[_sortIndex];
                    let rawA = lhsData[role];
                    let rawB = rhsData[role];

                    // 1. Arbitrary-precision integer sort for mpz_class roles
                    if (role === "value" || role === "best") {
                        return compareBigIntStrings(String(rawA ?? "0"), String(rawB ?? "0"));
                    }

                    // 2. Numeric sort for "move"
                    if (role === "move") {
                        let numA = Number(rawA ?? 0);
                        let numB = Number(rawB ?? 0);
                        return (numA < numB) ? -1 : ((numA > numB) ? 1 : 0);
                    }

                    // 3. Duration sort for "hh:mm:ss" time strings
                    if (role === "time") {
                        let partsA = String(rawA ?? "0:0:0").split(":");
                        let partsB = String(rawB ?? "0:0:0").split(":");
                        let secA = (Number(partsA[0]) || 0) * 3600 + (Number(partsA[1]) || 0) * 60 + (Number(partsA[2]) || 0);
                        let secB = (Number(partsB[0]) || 0) * 3600 + (Number(partsB[1]) || 0) * 60 + (Number(partsB[2]) || 0);
                        return (secA < secB) ? -1 : ((secA > secB) ? 1 : 0);
                    }

                    // 4. Alphabetical sort for "word"
                    let strA = String(rawA ?? "");
                    let strB = String(rawB ?? "");
                    return strA.localeCompare(strB);
                }
            }
        ]
    }

    on_SortIndexChanged: sortModel.invalidateSorter()
    on_SortOrderChanged: sortModel.invalidateSorter()

    HorizontalHeaderView {
        id: tableHeader
        Layout.fillWidth: true
        syncView: statTable
        boundsMovement: Flickable.StopAtBounds

        WheelHandler {
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            onWheel: (event) => root.scrollTableHorizontally(event)
        }

        Menu {
            id: headerContextMenu
            MenuItem {
                text: qsTr("Auto-Fit All Columns")
                onTriggered: root.autoFitAllColumns()
            }
            MenuItem {
                text: qsTr("Reset Column Widths")
                onTriggered: root.resetColumnWidths()
            }
        }

        delegate: HorizontalHeaderViewDelegate {
            id: headerDel

            TapHandler {
                acceptedButtons: Qt.LeftButton
                onTapped: {
                    if (index == _sortIndex)
                        _sortOrder ^= 1
                    else
                        _sortIndex = index
                }
            }

            TapHandler {
                acceptedButtons: Qt.RightButton
                onTapped: (eventPoint) => {
                    // let pos = headerDel.mapToItem(tableHeader, eventPoint.position.x, eventPoint.position.y)
                    headerContextMenu.popup(headerDel, eventPoint.position.x, eventPoint.position.y)
                }
            }

            // Resize handle on the right edge of each column header (shown on the last column)
            Item {
                width: 8
                height: parent.height
                anchors.right: parent.right
                z: 1

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.SplitHCursor
                    preventStealing: true

                    property real startX: 0
                    property real startWidth: 0

                    onDoubleClicked: (mouse) => {
                        mouse.accepted = true
                        root.autoFitColumn(index)
                    }

                    onPressed: (mouse) => {
                        startX = mapToItem(tableHeader, mouse.x, 0).x
                        startWidth = root.columnWidths[index]
                    }

                    onPositionChanged: (mouse) => {
                        if (!pressed) return
                        let currentX = mapToItem(tableHeader, mouse.x, 0).x
                        let delta = currentX - startX
                        root.applyColumnWidth(index, startWidth + delta)

                        /* let newWidths = root.columnWidths.slice()
                        newWidths[index] = Math.max(30, startWidth + delta)
                        root.columnWidths = newWidths
                        statTable.lastAvailableWidth = newWidths.reduce((sum, w) => sum + w, 0)
                        statTable.forceLayout() */
                    }
                }
            }
        }
    }

    TableView {
        id: statTable
        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        boundsMovement: Flickable.StopAtBounds

        property real lastAvailableWidth: 0

        WheelHandler {
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            onWheel: (event) => root.scrollTableHorizontally(event)
        }

        onWidthChanged: {
            if (width <= 0) return

            const sbWidth = statVBar.visible ? statVBar.width : 0
            const spacingTotal = columnSpacing * 4 // 4 gaps between 5 columns
            const availableWidth = Math.max(150, width - sbWidth - spacingTotal)

            if (!root.widthsInitialized) {
                root.resetColumnWidths()
                return
            }

            /* {
                const pad = 12
                var col = []
                for (var i = 0; i < 5; i++) {
                    tm.text = model.headerData(i, Qt.Horizontal)
                    col[i] = tm.width + 2 * pad
                }
                col[1] = Math.max(40, availableWidth - col[0] - col[2] - col[3] - col[4])
                root.columnWidths = col
                root.widthsInitialized = true
                lastAvailableWidth = availableWidth
            } else if (root.columnWidths.length === 5) {
                // Use current sum of columns on first resize after restoring from Settings
                let currentTotal = root.columnWidths.reduce((sum, w) => sum + w, 0)
                let baseWidth = lastAvailableWidth > 0 ? lastAvailableWidth : currentTotal

                if (baseWidth > 0 && Math.abs(availableWidth - baseWidth) > 0.5) {
                    let scale = availableWidth / baseWidth
                    let scaled = root.columnWidths.map((w, idx) => Math.max(idx === 1 ? 40 : 30, w * scale))
                    root.columnWidths = scaled
                }
                lastAvailableWidth = availableWidth
            } */

            if (root.columnWidths.length === 5) {
                let total = root.columnWidths.reduce((a, b) => a + b, 0)
                let base = lastAvailableWidth > 0 ? lastAvailableWidth : total
                if (total <= availableWidth + 0.5) root.hasManualOverflow = false

                if (!root.hasManualOverflow && base > 0 && Math.abs(availableWidth - base) > 0.5) {
                    let ratio = availableWidth / base
                    root.columnWidths = root.columnWidths.map((w, i) => Math.max(i === 1 ? 40 : 30, w * ratio))
                }
                lastAvailableWidth = availableWidth
            }

            Qt.callLater(statTable.forceLayout)
        }

        columnWidthProvider: function(column) {
            if (root.widthsInitialized && column < root.columnWidths.length) {
                return root.columnWidths[column]
            }
            return 60 // Fallback before initial width calculation
        }

        ScrollBar.vertical: ScrollBar {
            id: statVBar
            onVisibleChanged: Qt.callLater(statTable.forceLayout)
        }

        ScrollBar.horizontal: ScrollBar {
            id: statHBar
            policy: ScrollBar.AsNeeded
        }

        model: sortModel
        columnSpacing: 1
        rowSpacing: 1

        Keys.onPressed: (event)=> {
            if (event.key === Qt.Key_Up)
                GamePlay.gamecourseModel.selectedMove++;
            else if (event.key === Qt.Key_Down)
                GamePlay.gamecourseModel.selectedMove--;
            positionViewAtRow(GamePlay.gamecourseModel.selectedMove, TableView.Contain | TableView.AlignVCenter)
            /* if (GamePlay.is3D)
                cube.roll() */
        }

        delegate: Rectangle {
            id: rowDelegate
            implicitWidth: parent.width

            readonly property bool bonusOnFirstLine: root.bonusFitsOnFirstLine(value, bonus, bonuswho, isScrabble, connectedWords)
            readonly property string bonusText: bonuswho > -1 ? (bonus > 0 ? "+" + bonus : String(bonus)) : ""

            implicitHeight: (connectedWords !== "" || (bonuswho > -1 && !bonusOnFirstLine))
                            ? root.lineHeight * 2 // 2x height when connected words or end-of-game/challenge bonus is shown
                            : root.lineHeight
            onImplicitHeightChanged: Qt.callLater(statTable.forceLayout)
            color: GamePlay.gamecourseModel.selectedMove === model.move
                    ? config.myPalette.highlight
                    : config.myPalette.window

            ShadowText {
                id: msgText
                font: fm.font
                width: parent.width
                height: root.lineHeight
                color: parent.color
                shadowText: model.column === 0
                            ? move
                            : model.column === 1
                              ? word
                              : model.column === 2
                                ? value
                                : model.column === 3
                                  ? best
                                  : model.column === 4
                                    ? time
                                    : ""
                shadowColor: who > -1 && config.bColoredPlayers
                             ? Qt.lighter(config.playercolors.get(who).itemColor)
                             : config.myPalette.windowText
                shadowPadding: (model.column === 1) ? 6 : 0
                shadowVertAlign: Text.AlignTop
                shadowHorzAlign: (model.column === 1)
                                 ? config.ltr ? Text.AlignLeft : Text.AlignRight
                                 : Text.AlignRight
                }

                Image {
                    id: bingoIcon
                    source: "qrc:///resources/bingo.png"
                    visible: (model.column === 2) && isScrabble
                    width: root.lineHeight
                    height: width
                }

                Text {
                    id: msgConnected
                    font: fm.font
                    readonly property bool inlineBonus: (model.column === 2) && bonuswho > -1 && bonusOnFirstLine

                    text: (model.column === 1) ? connectedWords :
                          (model.column === 2) ? bonusText : ""
                    // horizontalAlignment: (model.column === 2) ? Text.AlignRight : Text.AlignLeft
                    style: (model.column === 2) && bonuswho > -1 ? Text.Outline : Text.Normal
                    styleColor: (model.column === 2) && bonuswho > -1 ? Qt.lighter(config.playercolors.get(bonuswho).itemColor) : ""
                    color: isDark(config.myPalette.window)
                           ? Qt.lighter(config.myPalette.windowText, 0.8)
                           : Qt.darker(config.myPalette.windowText, 0.8)

                    height: root.lineHeight
                    horizontalAlignment: Text.AlignLeft
                    verticalAlignment: Text.AlignVCenter

                    leftPadding: (model.column === 1) ? 6 :
                                 (inlineBonus && !bingoIcon.visible) ? 2 : 0

                    /* anchors.top: inlineBonus ? parent.top : undefined
                    anchors.bottom: inlineBonus ? undefined : parent.bottom */
                    y: inlineBonus ? 0 : root.lineHeight
                    anchors.left: (inlineBonus && bingoIcon.visible) ? bingoIcon.right : parent.left
                    anchors.leftMargin: (inlineBonus && bingoIcon.visible) ? 4 : 0
                    anchors.right: parent.right

                    elide: Text.ElideRight
                }

            MouseArea {
                anchors.fill: parent
                //TODO: gamecourse: history should be available in network mode too
                onClicked: if (!GamePlay.isConnected) {
                    forceActiveFocus()
                    GamePlay.gamecourseModel.selectedMove = model.move
                }
            }
        }
    }
}
