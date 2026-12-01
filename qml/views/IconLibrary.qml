import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: root
    objectName: "iconLibraryView"
    spacing: 20
    property string activeCollection: ""
    property var targetCollections: []

    function createAssignmentCollection() {
        let name = assignmentName.text.trim()
        if (collections.create(name)) {
            let next = root.targetCollections.slice()
            if (next.indexOf(name) < 0) next.push(name)
            root.targetCollections = next
            assignmentName.clear()
            assignmentName.forceActiveFocus()
        }
    }

    function showError(message) {
        errorLabel.text = message
        errorDialog.open()
    }
    onActiveCollectionChanged: {
        customGrid.clearSelection()
        userIcons.collection = activeCollection
    }
    Component.onCompleted: {
        if (collections.lastError.length) showError(collections.lastError)
        if (windowsContextMenu.lastError.length) showError(windowsContextMenu.lastError)
    }
    Connections {
        target: collections
        function onErrorOccurred(message) { root.showError(message) }
        function onChanged() {
            if (root.activeCollection.length && collections.names.indexOf(root.activeCollection) < 0)
                root.activeCollection = ""
        }
    }

    Connections {
        target: windowsContextMenu
        function onErrorOccurred(message) { root.showError(message) }
    }

    LibraryDialog {
        id: settingsDialog
        title: qsTr("Настройки")
        anchors.centerIn: parent
        width: Math.min(root.width, 480)
        modal: true
        standardButtons: Dialog.Close
        ColumnLayout {
            width: parent.width
            Switch {
                text: qsTr("Меню «Изменить иконку папки»")
                enabled: windowsContextMenu.supported
                checked: windowsContextMenu.enabled
                onToggled: windowsContextMenu.enabled = checked
            }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: windowsContextMenu.supported
                    ? qsTr("Избранные включены всегда. Выберите ещё до 4 коллекций. В каждом подменю — первые 15 иконок. В Windows 11 меню доступно через «Показать дополнительные параметры».")
                    : qsTr("Интеграция с Проводником доступна только в Windows.")
            }
            ScrollView {
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(240, explorerChoices.implicitHeight)
                contentWidth: availableWidth
                clip: true
                Column {
                    id: explorerChoices
                    width: parent.width
                    Repeater {
                        model: collections.names
                        CheckBox {
                            required property string modelData
                            width: parent.width
                            text: modelData
                            checked: modelData === "Избранные" || windowsContextMenu.selectedCollections.indexOf(modelData) >= 0
                            enabled: windowsContextMenu.supported && modelData !== "Избранные"
                                && (checked || windowsContextMenu.selectedCollections.length < 4)
                            onToggled: {
                                let next = windowsContextMenu.selectedCollections.slice()
                                if (checked) next.push(modelData)
                                else next.splice(next.indexOf(modelData), 1)
                                windowsContextMenu.selectedCollections = next
                            }
                        }
                    }
                }
            }
        }
    }

    LibraryDialog {
        id: createDialog
        title: qsTr("Новая коллекция")
        anchors.centerIn: parent
        width: Math.min(root.width, 420)
        modal: true
        standardButtons: Dialog.NoButton
        onOpened: { collectionName.text = ""; collectionName.forceActiveFocus() }
        ColumnLayout {
            width: parent.width
            TextField {
                id: collectionName
                Layout.fillWidth: true
                placeholderText: qsTr("Название коллекции")
                maximumLength: 80
                onAccepted: createButton.clicked()
            }
            RowLayout {
                ActionButton {
                    id: createButton
                    glyph: "folder-plus"
                    accent: true
                    text: qsTr("Создать")
                    enabled: collectionName.text.trim().length > 0
                    onClicked: {
                        if (collections.create(collectionName.text)) createDialog.close()
                    }
                }
                ActionButton { glyph: "close"; text: qsTr("Отмена"); onClicked: createDialog.close() }
            }
        }
    }

    LibraryDialog {
        id: assignDialog
        objectName: "assignDialog"
        title: qsTr("Добавить в коллекции")
        anchors.centerIn: parent
        width: Math.min(root.width, 480)
        modal: true
        standardButtons: Dialog.NoButton
        onOpened: { root.targetCollections = []; assignmentName.clear() }
        ColumnLayout {
            width: parent.width
            ScrollView {
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(280, collectionChoices.implicitHeight)
                contentWidth: availableWidth
                clip: true
                Column {
                    id: collectionChoices
                    width: parent.width
                    Repeater {
                        model: collections.names
                        CheckBox {
                            required property string modelData
                            width: parent.width
                            text: modelData
                            checked: root.targetCollections.indexOf(modelData) >= 0
                            onToggled: {
                                let next = root.targetCollections.slice()
                                if (checked) next.push(modelData)
                                else next.splice(next.indexOf(modelData), 1)
                                root.targetCollections = next
                            }
                        }
                    }
                }
            }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: root.palette.mid
                opacity: 0.4
            }
            RowLayout {
                Layout.fillWidth: true
                TextField {
                    id: assignmentName
                    objectName: "assignmentName"
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    placeholderText: qsTr("Новая коллекция")
                    maximumLength: 80
                    onAccepted: if (text.trim().length) root.createAssignmentCollection()
                }
                ActionButton {
                    objectName: "createAssignmentButton"
                    glyph: "folder-plus"
                    text: qsTr("Создать")
                    enabled: assignmentName.text.trim().length > 0
                    onClicked: root.createAssignmentCollection()
                }
            }
            RowLayout {
                ActionButton {
                    id: assignConfirmButton
                    glyph: "check"
                    accent: true
                    text: qsTr("Добавить")
                    enabled: root.targetCollections.length > 0 && customGrid.selectedSources.length > 0
                    onClicked: {
                        if (collections.addIcons(customGrid.selectedSources, root.targetCollections))
                            assignDialog.close()
                    }
                }
                ActionButton { glyph: "close"; text: qsTr("Отмена"); onClicked: assignDialog.close() }
            }
        }
    }

    LibraryDialog {
        id: deleteDialog
        property string collectionName
        title: qsTr("Удалить коллекцию?")
        anchors.centerIn: parent
        width: Math.min(root.width, 420)
        modal: true
        standardButtons: Dialog.Yes | Dialog.No
        Label {
            width: parent.width
            text: qsTr("Удалить «%1»? Файлы иконок сохранятся.").arg(deleteDialog.collectionName)
            wrapMode: Text.Wrap
        }
        onAccepted: collections.remove(collectionName)
    }


    Connections {
        target: iconLibrary
        function onImportError(message) {
            errorLabel.text += (errorLabel.text.length ? "\n" : "") + message
            errorDialog.open()
        }
    }

    LibraryDialog {
        id: errorDialog
        title: qsTr("Ошибка")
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
            text: qsTr("Iconizer")
            font.pixelSize: 22
            font.bold: true
            Layout.fillWidth: true
        }
        ActionButton {
            glyph: "folder"
            text: qsTr("Настройки")
            onClicked: settingsDialog.open()
        }
        Switch {
            text: qsTr("Тёмная тема")
            checked: appSettings.darkTheme
            onToggled: appSettings.darkTheme = checked
        }
        ActionButton {
            glyph: "plus"
            accent: true
            text: qsTr("Добавить иконки")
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
            Frame {
                Layout.fillWidth: true
                padding: 8
                background: Rectangle {
                    color: root.palette.base
                    radius: 10
                    border.color: Qt.alpha(root.palette.mid, 0.4)
                }
                Flow {
                    width: parent.width
                    spacing: 4
                    CollectionTab {
                        text: qsTr("Все иконки")
                        glyph: "grid"
                        active: root.activeCollection === ""
                        onClicked: root.activeCollection = ""
                    }
                    Repeater {
                        model: collections.names
                        CollectionTab {
                            required property string modelData
                            text: modelData
                            width: Math.min(implicitWidth, parent.width)
                            glyph: modelData === "Избранные" ? "star" : "folder"
                            active: root.activeCollection === modelData
                            onClicked: root.activeCollection = modelData
                        }
                    }
                }
            }
            Frame {
                Layout.fillWidth: true
                padding: 10
                background: Rectangle {
                    color: root.palette.alternateBase
                    radius: 10
                }
                Flow {
                    width: parent.width
                    spacing: 8
                    Label {
                        text: qsTr("Выбрано: %1").arg(customGrid.selectedSources.length)
                        font.bold: customGrid.selectedSources.length > 0
                        color: customGrid.selectedSources.length > 0 ? root.palette.highlight : root.palette.windowText
                        height: 38
                        verticalAlignment: Text.AlignVCenter
                        rightPadding: 8
                    }
                    ActionButton {
                        glyph: "folder-plus"
                        accent: true
                        text: qsTr("В коллекции…")
                        enabled: customGrid.selectedSources.length > 0
                        onClicked: assignDialog.open()
                    }
                    ActionButton {
                        glyph: "close"
                        text: qsTr("Снять выделение")
                        enabled: customGrid.selectedSources.length > 0
                        onClicked: customGrid.clearSelection()
                    }
                    ActionButton {
                        glyph: "folder-plus"
                        text: qsTr("Новая коллекция")
                        onClicked: createDialog.open()
                    }
                    ActionButton {
                        glyph: "remove"
                        text: qsTr("Убрать из коллекции")
                        visible: root.activeCollection.length > 0
                        enabled: customGrid.selectedSources.length > 0
                        onClicked: {
                            if (collections.removeIcons(customGrid.selectedSources, root.activeCollection))
                                customGrid.clearSelection()
                        }
                    }
                    ActionButton {
                        glyph: "trash"
                        destructive: true
                        text: qsTr("Удалить коллекцию")
                        visible: root.activeCollection !== "" && root.activeCollection !== "Избранные"
                        onClicked: {
                            deleteDialog.collectionName = root.activeCollection
                            deleteDialog.open()
                        }
                    }
                }
            }
            Label {
                Layout.fillWidth: true
                text: qsTr("Ctrl + клик — несколько иконок · Shift + клик — диапазон")
                wrapMode: Text.Wrap
                opacity: 0.65
            }
            IconGrid {
                id: customGrid
                objectName: "customIconGrid"
                selectable: true
                visible: count > 0
                Layout.fillWidth: true
                Layout.preferredHeight: contentHeight
                model: userIcons
            }
            Label {
                visible: customGrid.count === 0
                text: root.activeCollection.length ? qsTr("В коллекции пока нет иконок.")
                                                  : qsTr("Нажмите «+ Добавить», чтобы выбрать иконки.")
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                opacity: 0.65
            }
        }
    }
}
