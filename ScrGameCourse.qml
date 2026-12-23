import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtCore

ColumnLayout {
    id: root
    Layout.fillHeight: true
    Layout.fillWidth: true

    FontMetrics { id: fm }
    readonly property real lineHeight: fm.height

    property var columnWidths: []
    property bool widthsInitialized: false
    property bool hasManualOverflow: false
    property var _roleName: ["move", "word", "value", "best", "time"]
    property int _sortIndex: 0
    property int _sortOrder: 0
    property bool isRestoringSettings: false

    Settings {
        id: courseSettings
        category: "ScrGameCourse"
        property string savedColumnWidths: ""
        property bool savedManualOverflow: false
        onSavedColumnWidthsChanged: root.restoreSavedWidths()
    }

    Component.onCompleted: restoreSavedWidths()

    onColumnWidthsChanged: {
        if (!root.isRestoringSettings && root.widthsInitialized && root.columnWidths.length === 5) {
            courseSettings.savedColumnWidths = JSON.stringify(root.columnWidths)
        }
    }

    onHasManualOverflowChanged: {
        if (!root.isRestoringSettings && root.widthsInitialized) {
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
    }

    function availableTableWidth() {
        const sbWidth = statVBar.visible ? statVBar.width : 0
        const spacingTotal = statTable.columnSpacing * 4
        return Math.max(150, statTable.width - sbWidth - spacingTotal)
    }

    function applyColumnWidth(colIndex, requestedWidth) {
        if (!root.widthsInitialized || root.columnWidths.length !== 5) return
        const minCol = (colIndex === 1) ? 40 : 30
        const totalAvailable = availableTableWidth()
        let newWidths = root.columnWidths.slice()
        newWidths[colIndex] = Math.max(minCol, requestedWidth)
        root.columnWidths = newWidths
        let totalWidth = newWidths.reduce((acc, val) => acc + val, 0)
        root.hasManualOverflow = totalWidth > totalAvailable + 0.5
        statTable.lastAvailableWidth = totalAvailable
        statTable.forceLayout()
        tableHeader.forceLayout()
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
        tableHeader.forceLayout()
    }

    function measureColumnContentWidth(colIndex) {
        const pad = 12
        let headerText = String(statTable.model.headerData(colIndex, Qt.Horizontal) ?? "")
        let maxWidth = fm.advanceWidth(headerText) + 2 * pad

        let role = _roleName[colIndex]
        let roles = GamePlay.gamecourseModel.roleNames()
        const roleMap = {
            "who": 257,
            "move": 258,
            "word": 259,
            "connectedWords": 260,
            "value": 261,
            "isScrabble": 262,
            "best": 263,
            "time": 264,
            "bonuswho": 265,
            "bonus": 266
        }
        for (let id in roles) roleMap[roles[id]] = Number(id)

        let mainRole = roleMap[role]
        if (mainRole === undefined) return Math.max(30, Math.ceil(maxWidth))

        let rowCount = sortModel.rowCount()
        for (let r = 0; r < rowCount; r++) {
            let idx = sortModel.index(r, 0)
            let cellText = String(sortModel.data(idx, mainRole) ?? "")
            let cellWidth = fm.advanceWidth(cellText) + pad

            if (colIndex === 2) {
                let isBingo = roleMap["isScrabble"] !== undefined
                              ? Boolean(sortModel.data(idx, roleMap["isScrabble"]))
                              : false
                let bWho = roleMap["bonuswho"] !== undefined
                           ? Number(sortModel.data(idx, roleMap["bonuswho"]) ?? -1)
                           : -1
                let bVal = roleMap["bonus"] !== undefined
                           ? Number(sortModel.data(idx, roleMap["bonus"]) ?? 0)
                           : 0
                let conn = roleMap["connectedWords"] !== undefined
                           ? String(sortModel.data(idx, roleMap["connectedWords"]) ?? "")
                           : ""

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
        let newWidths = [
            measureColumnContentWidth(0),
            measureColumnContentWidth(1),
            measureColumnContentWidth(2),
            measureColumnContentWidth(3),
            measureColumnContentWidth(4)
        ]
        root.columnWidths = newWidths
        let fixedSum = newWidths.reduce((acc, val) => acc + val, 0)
        root.hasManualOverflow = fixedSum > totalAvailable + 0.5
        statTable.lastAvailableWidth = totalAvailable
        statTable.forceLayout()
        tableHeader.forceLayout()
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

    function restoreSavedWidths() {
        if (courseSettings.savedColumnWidths !== "") {
            try {
                let parsed = JSON.parse(courseSettings.savedColumnWidths)
                if (Array.isArray(parsed) && parsed.length === 5) {
                    root.isRestoringSettings = true
                    root.columnWidths = parsed
                    root.hasManualOverflow = courseSettings.savedManualOverflow
                    root.widthsInitialized = true
                    root.isRestoringSettings = false
                    if (statTable.width > 0) {
                        const sbWidth = statVBar.visible ? statVBar.width : 0
                        const spacingTotal = statTable.columnSpacing * 4
                        const availableWidth = Math.max(150, statTable.width - sbWidth - spacingTotal)
                        let total = parsed.reduce((a, b) => a + b, 0)
                        root.hasManualOverflow = total > availableWidth + 0.5
                        statTable.lastAvailableWidth = availableWidth
                    }
                    Qt.callLater(statTable.forceLayout)
                    Qt.callLater(tableHeader.forceLayout)
                }
            } catch (e) {
                // Fallback to default width calculation on corrupted data
                root.isRestoringSettings = false
            }
        }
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
        implicitHeight: root.lineHeight + 12
        clip: true
        model: GamePlay.gamecourseModel
        textRole: "display"
        syncView: statTable.rows > 0 ? statTable : null
        columnSpacing: statTable.columnSpacing
        columnWidthProvider: statTable.columnWidthProvider
        boundsMovement: Flickable.StopAtBounds

        Binding {
            target: tableHeader
            property: "contentX"
            value: statTable.contentX
            when: statTable.rows === 0
        }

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
                    headerContextMenu.popup(headerDel, eventPoint.position.x, eventPoint.position.y)
                }
            }

            // Resize handle on the right edge of each column header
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
        contentWidth: root.widthsInitialized && root.columnWidths.length === 5
                      ? root.columnWidths.reduce((a, b) => a + b, 0) + columnSpacing * 4
                      : 0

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
                if (courseSettings.savedColumnWidths !== "") {
                    root.restoreSavedWidths()
                } else {
                    root.resetColumnWidths()
                }
                return
            }

            if (root.columnWidths.length === 5) {
                let total = root.columnWidths.reduce((a, b) => a + b, 0)
                if (lastAvailableWidth === 0) {
                    // Initial startup layout: keep restored savedColumnWidths intact
                    root.hasManualOverflow = total > availableWidth + 0.5
                } else {
                    let base = lastAvailableWidth
                    if (total <= availableWidth + 0.5)
                        root.hasManualOverflow = false
                    if (!root.hasManualOverflow && base > 0 && Math.abs(availableWidth - base) > 0.5) {
                        let ratio = availableWidth / base
                        root.columnWidths = root.columnWidths.map((w, i) => Math.max(i === 1 ? 40 : 30, w * ratio))
                    }
                }
                lastAvailableWidth = availableWidth
            }
            Qt.callLater(statTable.forceLayout)
            Qt.callLater(tableHeader.forceLayout)
        }

        onVisibleChanged: {
            if (visible && width > 0) {
                const sbWidth = statVBar.visible ? statVBar.width : 0
                const spacingTotal = columnSpacing * 4
                const availableWidth = Math.max(150, width - sbWidth - spacingTotal)
                if (root.widthsInitialized && root.columnWidths.length === 5) {
                    let total = root.columnWidths.reduce((a, b) => a + b, 0)
                    root.hasManualOverflow = total > availableWidth + 0.5
                    lastAvailableWidth = availableWidth
                }
                Qt.callLater(forceLayout)
                Qt.callLater(tableHeader.forceLayout)
            }
        }

        Component.onCompleted: Qt.callLater(forceLayout)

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
                    style: (model.column === 2) && bonuswho > -1 ? Text.Outline : Text.Normal
                    styleColor: (model.column === 2) && bonuswho > -1 ? Qt.lighter(config.playercolors.get(bonuswho).itemColor) : ""
                    color: isDark(config.myPalette.window)
                           ? Qt.lighter(config.myPalette.windowText, 0.8)
                           : Qt.darker(config.myPalette.windowText, 0.8)

                    height: root.lineHeight
                    horizontalAlignment: (model.column === 1 && !config.ltr)
                                         ? Text.AlignRight
                                         : Text.AlignLeft
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: (model.column === 1 && config.ltr) ? 6 :
                                 (inlineBonus && !bingoIcon.visible) ? 2 : 0
                    rightPadding: (model.column === 1 && !config.ltr) ? 6 : 0

                    y: inlineBonus ? 0 : root.lineHeight
                    anchors.left: (inlineBonus && bingoIcon.visible) ? bingoIcon.right : parent.left
                    anchors.leftMargin: (inlineBonus && bingoIcon.visible) ? 4 : 0
                    anchors.right: parent.right

                    elide: (model.column === 1 && !config.ltr) ? Text.ElideLeft : Text.ElideRight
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
