import QtQuick
import QtQuick.Controls

GridView {
    id: root


    property bool selectable: false
    property var selectedSources: []
    property int anchorIndex: -1

    function clearSelection() {
        selectedSources = []
        anchorIndex = -1
    }

    function select(index, modifiers) {
        if (!selectable) return
        let source = model.sourceAt(index)
        let control = (modifiers & Qt.ControlModifier) !== 0
        let shift = (modifiers & Qt.ShiftModifier) !== 0
        let next = control ? selectedSources.slice() : []
        if (shift && anchorIndex >= 0) {
            for (let i = Math.min(anchorIndex, index); i <= Math.max(anchorIndex, index); ++i) {
                let item = model.sourceAt(i)
                if (next.indexOf(item) < 0) next.push(item)
            }
        } else {
            let existing = next.indexOf(source)
            if (existing >= 0) next.splice(existing, 1)
            else next.push(source)
            anchorIndex = index
        }
        selectedSources = next
    }

    cellWidth: 120
    cellHeight: 130

    interactive: false
    clip: true

    implicitHeight: contentHeight

    delegate: IconCard {
        width: root.cellWidth - 8
        height: root.cellHeight - 8

        selected: root.selectedSources.indexOf(String(model.source)) >= 0
        onClicked: modifiers => root.select(index, modifiers)
        iconName: model.name
        iconSource: model.source
    }
}