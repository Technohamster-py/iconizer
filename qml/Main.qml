import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window
    readonly property bool darkTheme: appSettings.darkTheme

    palette.window: darkTheme ? "#202124" : "#f5f6f8"
    palette.windowText: darkTheme ? "#f1f3f4" : "#202124"
    palette.base: darkTheme ? "#292b30" : "#ffffff"
    palette.alternateBase: darkTheme ? "#32353b" : "#edf0f4"
    palette.text: darkTheme ? "#f1f3f4" : "#202124"
    palette.button: darkTheme ? "#35383f" : "#e9ecf1"
    palette.buttonText: darkTheme ? "#f1f3f4" : "#202124"
    palette.highlight: darkTheme ? "#8ab4f8" : "#2563eb"
    palette.highlightedText: darkTheme ? "#17243b" : "#ffffff"
    palette.light: darkTheme ? "#555963" : "#ffffff"
    palette.midlight: darkTheme ? "#41454d" : "#e3e6eb"
    palette.mid: darkTheme ? "#555963" : "#b8bec8"
    palette.dark: darkTheme ? "#141518" : "#9299a5"
    palette.shadow: darkTheme ? "#101114" : "#727986"
    palette.toolTipBase: darkTheme ? "#35383f" : "#ffffff"
    palette.toolTipText: darkTheme ? "#f1f3f4" : "#202124"
    color: palette.window

    width: 900
    height: 650

    minimumWidth: 360
    minimumHeight: 320

    visible: true
    title: qsTr("Iconizer")

    IconLibrary {
        anchors.fill: parent
        anchors.margins: 20
    }
}