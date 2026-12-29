import QtQuick
import QtQuick.Controls

// needed for dark mode on Android
SpinBox {
    id: control
    implicitWidth: 88
    implicitHeight: 28
    editable: true

    property string editedText: ""
    property bool isStepping: false

    function commitText(delta) {
        var raw = (editedText !== "") ? editedText : contentItem.text
        editedText = ""
        var parsed = control.valueFromText(raw, control.locale)
        if (!isNaN(parsed))
            control.value = Math.max(control.from, Math.min(control.to, parsed + delta))
        contentItem.text = Qt.binding(function() {
            return control.textFromValue(control.value, control.locale)
        })
    }

    up.onPressedChanged: if (control.up.pressed && editedText !== "") { isStepping = true; commitText(0); isStepping = false }
    down.onPressedChanged: if (control.down.pressed && editedText !== "") { isStepping = true; commitText(0); isStepping = false }

    background: Rectangle {
        anchors.fill: parent
        border.width: 1
        border.color: palette.mid
        color: control.enabled ? "white" : "lightgrey"
    }

    contentItem: TextInput {
        z: 2
        text: control.textFromValue(control.value, control.locale)
        font: control.font
        color: control.enabled ? "black" : "darkgrey"
        selectionColor: config.myPalette.highlight
        selectedTextColor: config.myPalette.highlightedText
        horizontalAlignment: Qt.AlignHCenter
        verticalAlignment: Qt.AlignVCenter
        anchors.fill: parent // required for AlignVCenter on Android (Qt 6.2)
        anchors.rightMargin: upInd.width
        readOnly: !control.editable
        validator: control.validator
        inputMethodHints: Qt.ImhFormattedNumbersOnly

        onTextEdited: control.editedText = text
        onEditingFinished: control.commitText(0)
        // onActiveFocusChanged: if (!activeFocus) control.commitText(0)
    }

    up.indicator: Rectangle {
        id: upInd
        width: control.height / 2
        height: width
        x: control.width - width
        y: 0
        color: "transparent"

        Text {
            font.pointSize: parent.width < 6 ? 6 : parent.width - 6
            text: "▲"
            color: control.enabled ? "black" : "darkgrey"
            // anchors.centerIn: parent
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            topPadding: 1
        }
    }

    down.indicator: Rectangle {
        id: downInd
        width: control.height / 2
        height: width
        x: control.width - width
        y: width
        color: "transparent"

        Text {
            font.pointSize: parent.width < 6 ? 6 : parent.width - 6
            text: "▼"
            color: control.enabled ? "black" : "darkgrey"
            // anchors.centerIn: parent
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            bottomPadding: 1
        }
    }
}
