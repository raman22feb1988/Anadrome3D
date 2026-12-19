import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

Rectangle {
    id: root
    property string shadowText
    property color shadowColor
    property int shadowPadding: 3
    property bool active: false
    property int shadowVertAlign: Text.AlignVCenter
    property int shadowHorzAlign: Text.AlignLeft
    property int shadowElide: Text.ElideNone
    property int shadowHeight // content height
    property int shadowWidth // content width
    property font font: Qt.application.font

    border.width: active ? 1 : 0
    border.color: "red"

    // 1. Shadow layer
    Text {
        verticalAlignment: shadowVertAlign
        horizontalAlignment: shadowHorzAlign
        width: parent.width
        height: parent.height
        leftPadding: shadowHorzAlign === Text.AlignLeft ? shadowPadding + 1 : shadowPadding
        rightPadding: shadowHorzAlign === Text.AlignRight ? shadowPadding : shadowPadding + 1
        clip: true
        elide: shadowElide
        text: shadowText
        visible: shadowColor != "transparent"
        color: shadowColor
        font: root.font
    }

    // 2. Foreground layer
    Text {
        verticalAlignment: shadowVertAlign
        horizontalAlignment: shadowHorzAlign
        width: parent.width
        height: parent.height
        leftPadding: shadowPadding
        rightPadding: shadowPadding + 1
        clip: true
        elide: shadowElide
        text: shadowText
        color: isDark(parent.color) ? "white" : "black"
        font: root.font
    }

    TextMetrics {
        id: metrics
        elide: shadowElide
        text: shadowText
        font: root.font
        onTextChanged: {
            shadowHeight = tightBoundingRect.height
            shadowWidth = tightBoundingRect.width + shadowPadding + 1
        }
    }
}
