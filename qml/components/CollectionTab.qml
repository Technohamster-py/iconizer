import QtQuick
import QtQuick.Controls

Button {
    id: control
    property bool active: false
    property string glyph: "folder"
    implicitHeight: 40
    leftPadding: 12
    rightPadding: 12
    spacing: 7
    font.pixelSize: 13
    font.bold: active
    icon.source: "qrc:/qt/qml/Iconizer/ui-icons/" + glyph + ".svg"
    icon.width: 17
    icon.height: 17
    icon.color: active ? palette.highlight : palette.windowText
    palette.buttonText: control.Window.window ? (active ? control.Window.window.palette.highlight : control.Window.window.palette.windowText) : "#202124"
    hoverEnabled: true
    background: Rectangle {
        radius: 6
        color: control.active ? Qt.alpha(control.palette.highlight, 0.14)
                              : control.hovered ? Qt.alpha(control.palette.windowText, 0.05) : "transparent"
        Rectangle {
            anchors.bottom: parent.bottom
            anchors.horizontalCenter: parent.horizontalCenter
            width: parent.width - 20
            height: 3
            radius: 1.5
            color: control.palette.highlight
            visible: control.active
        }
    }
}
