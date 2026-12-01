import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Frame {
    id: root

    property bool selected: false
    signal clicked(int modifiers)

    background: Rectangle {
        color: root.selected ? root.palette.highlight : root.palette.base
        opacity: root.selected ? 0.3 : 1
        radius: 6
        border.width: root.selected ? 2 : 1
        border.color: root.selected ? root.palette.highlight : root.palette.mid
    }

    property string iconName
    property url iconSource

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 6

        Image {
            Layout.fillWidth: true
            Layout.fillHeight: true

            source: root.iconSource
            fillMode: Image.PreserveAspectFit

            asynchronous: true
        }

        Label {
            Layout.fillWidth: true

            text: root.iconName
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
        }
    }

    MouseArea {
        anchors.fill: parent

        onClicked: mouse => root.clicked(mouse.modifiers)
    }
}