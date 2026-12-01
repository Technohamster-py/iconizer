import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: root
    spacing: 20

    Connections {
        target: iconLibrary
        function onImportError(message) {
            errorLabel.text += (errorLabel.text.length ? "\n" : "") + message
            errorDialog.open()
        }
    }

    Dialog {
        id: errorDialog
        title: qsTr("Не удалось добавить иконку")
        anchors.centerIn: parent
        width: Math.min(root.width, 480)
        standardButtons: Dialog.Ok
        onClosed: errorLabel.text = ""
        Label {
            id: errorLabel
            width: parent.width
            wrapMode: Text.Wrap
        }
    }

    GridLayout {
        columns: root.width < 480 ? 2 : 3
        Layout.fillWidth: true
        Label {
            Layout.columnSpan: root.width < 480 ? 2 : 1
            text: qsTr("Иконки")
            font.pixelSize: 22
            font.bold: true
            Layout.fillWidth: true
        }
        Switch {
            text: qsTr("Тёмная тема")
            checked: appSettings.darkTheme
            onToggled: appSettings.darkTheme = checked
        }
        Button {
            text: qsTr("+ Добавить")
            onClicked: iconFilePicker.open()
        }
    }

    ScrollView {
        Layout.fillWidth: true
        Layout.fillHeight: true
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            width: parent.width
            spacing: 16

            Label {
                text: qsTr("Встроенные")
                font.pixelSize: 18
                font.bold: true
            }
            IconGrid {
                Layout.fillWidth: true
                Layout.preferredHeight: contentHeight
                model: builtinIcons
            }
            Label {
                text: qsTr("Мои иконки")
                font.pixelSize: 18
                font.bold: true
            }
            IconGrid {
                id: customGrid
                visible: count > 0
                Layout.fillWidth: true
                Layout.preferredHeight: contentHeight
                model: userIcons
            }
            Label {
                visible: customGrid.count === 0
                text: qsTr("Нажмите «+ Добавить», чтобы выбрать иконки.")
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                opacity: 0.65
            }
        }
    }
}
