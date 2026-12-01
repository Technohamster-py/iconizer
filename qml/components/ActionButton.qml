import QtQuick
import QtQuick.Controls

Button {
    id: control
    property string glyph: ""
    property bool accent: false
    property bool destructive: false
    readonly property color ink: destructive ? (appSettings.darkTheme ? "#ff929b" : "#b42335")
                                             : accent ? (control.Window.window ? control.Window.window.palette.highlightedText : "#ffffff") : (control.Window.window ? control.Window.window.palette.buttonText : "#202124")
    implicitHeight: 38
    leftPadding: 12
    rightPadding: 12
    spacing: 7
    font.pixelSize: 13
    icon.source: glyph.length ? "qrc:/qt/qml/Iconizer/ui-icons/" + glyph + ".svg" : ""
    icon.width: 17
    icon.height: 17
    icon.color: ink
    palette.buttonText: ink
    opacity: enabled ? 1 : 0.45
    hoverEnabled: true
    background: Rectangle {
        radius: 7
        color: control.accent ? control.palette.highlight
                              : control.destructive ? Qt.alpha(control.ink, 0.09)
                                                    : control.palette.button
        border.color: control.accent ? control.palette.highlight
                                     : control.destructive ? Qt.alpha(control.ink, 0.35)
                                                           : Qt.alpha(control.palette.mid, 0.5)
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: control.palette.windowText
            opacity: control.down ? 0.12 : control.hovered ? 0.06 : 0
        }
    }
}
