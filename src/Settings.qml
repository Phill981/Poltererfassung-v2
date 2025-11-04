import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Rectangle {
    id: root
    property bool isDark: true
    property string theme: "Dunkel"
    property bool useSystem: false
    property string textSize: "Standard"
    property string licenseKey: "DEMO-LIZENZ-12345"
    property string licenseExpiry: "31. Dezember 2026"
    property string deviceId: "A4B8-C1D9-E2F7-G3H5"
    property string appVersion: "1.0.0"

    readonly property color bgPrimary: isDark ? "#121212" : "#FFFFFF"
    readonly property color bgSecondary: isDark ? "#1E1E1E" : "#F0F0F0"
    readonly property color textPrimary: isDark ? "#FFFFFF" : "#000000"
    readonly property color textSecondary: isDark ? "#A0A0A0" : "#666666"
    readonly property color brandColor: "#B1C80A"
    readonly property color textOnBrand: "#000000"
    readonly property color borderColor: isDark ? "#3A3A3A" : "#E0E0E0"
    readonly property int titleFontSize: textSize === "Groß" ? 16 : 14
    readonly property int descriptionFontSize: textSize === "Groß" ? 14 : 12

    color: bgPrimary

    component SectionHeader: Text {
        font.pixelSize: 13
        font.bold: true
        color: textSecondary
        Layout.bottomMargin: 5
        text: "HEADER"
        font.letterSpacing: 1.2
    }

    component Card: Rectangle {
        radius: 12
        color: bgSecondary
        Layout.fillWidth: true
        default property alias content: columnLayout.data
        implicitHeight: columnLayout.implicitHeight + 40
        
        ColumnLayout {
            id: columnLayout
            anchors.fill: parent
            anchors.margins: 20
            spacing: 15
        }
    }

    component SettingRow: Item {
        Layout.fillWidth: true
        height: Math.max(textColumn.height, controlLoader.item ? controlLoader.item.height : 0) + 16
        property string title
        property string description
        property Component control

        Column {
            id: textColumn
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width - (controlLoader.item ? controlLoader.item.width : 0) - 20
            spacing: 4
            Text {
                text: parent.parent.title
                color: textPrimary
                font.pixelSize: titleFontSize
                font.weight: Font.Medium
            }
            Text {
                text: parent.parent.description
                color: textSecondary
                font.pixelSize: descriptionFontSize
                wrapMode: Text.WordWrap
            }
        }
        Loader {
            id: controlLoader
            sourceComponent: parent.control
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
        }
    }

    component InfoLabel: Text {
        color: textPrimary
        font.pixelSize: titleFontSize
    }

    component Separator: Rectangle {
        Layout.fillWidth: true
        height: 1
        color: bgPrimary
    }

    component ThemeButton: Button {
        property bool isChecked: false
        background: Rectangle {
            radius: 10
            color: parent.isChecked ? brandColor : (isDark ? "#2A2A2A" : "#E5E5E5")
        }
        contentItem: Text {
            text: parent.text
            color: parent.isChecked ? textOnBrand : textPrimary
            font.pixelSize: 13
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        width: 90
        height: 36
    }

    component SegmentedButton: Row {
        property var segments: []
        property int currentIndex: 0
        signal segmentChanged(int index)
        spacing: -1
        
        Repeater {
            model: parent.segments
            Button {
                text: modelData
                background: Rectangle {
                    color: parent.parent.currentIndex === index ? brandColor : "transparent"
                    border.color: borderColor
                    border.width: 1
                    radius: 0
                }
                contentItem: Text {
                    text: parent.text
                    color: parent.parent.currentIndex === index ? textOnBrand : textSecondary
                    font.pixelSize: 13
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: {
                    parent.parent.currentIndex = index
                    parent.parent.segmentChanged(index)
                }
                width: 80
                height: 36
            }
        }
    }

    Flickable {
        id: flickable
        anchors.fill: parent
        contentWidth: parent.width
        contentHeight: contentWrapper.height
        ScrollBar.vertical: ScrollBar { }

        Item {
            id: contentWrapper
            width: flickable.width
            height: mainColumn.implicitHeight + 80

            ColumnLayout {
                id: mainColumn
                width: Math.min(parent.width - 120, 850)
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.top
                anchors.topMargin: 40
                spacing: 15

                Text {
                    text: "Einstellungen"
                    font.pixelSize: 30
                    font.bold: true
                    color: textPrimary
                    Layout.bottomMargin: 20
                }

                SectionHeader { text: "ERSCHEINUNGSBILD" }
                Card {
                    content: [
                        SettingRow {
                            title: "Thema"
                            description: "Wählen Sie das helle oder dunkle Erscheinungsbild der App."
                            control: Component {
                                RowLayout {
                                    spacing: 10
                                    ThemeButton { text: "Hell"; isChecked: root.theme === "Hell"; onClicked: root.theme = "Hell" }
                                    ThemeButton { text: "Dunkel"; isChecked: root.theme === "Dunkel"; onClicked: root.theme = "Dunkel" }
                                }
                            }
                        },
                        Separator {},
                        SettingRow {
                            title: "Systemeinstellung verwenden"
                            description: "Passt das App-Thema automatisch an Ihre Systemeinstellung an."
                            control: Component { Switch { checked: root.useSystem; onCheckedChanged: root.useSystem = checked } }
                        },
                        Separator {},
                        SettingRow {
                            title: "Schriftgröße"
                            description: "Erhöhen Sie die Lesbarkeit durch eine größere Schrift."
                            control: Component {
                                SegmentedButton {
                                    segments: ["Standard", "Groß"]
                                    currentIndex: root.textSize === "Standard" ? 0 : 1
                                    onSegmentChanged: (index) => { root.textSize = index === 0 ? "Standard" : "Groß" }
                                }
                            }
                        }
                    ]
                }

                SectionHeader { text: "LIZENZ" }
                Card {
                    content: [
                        SettingRow { title: "Lizenzschlüssel"; description: "Dies ist Ihr eindeutiger Produktschlüssel."; control: Component { InfoLabel { text: root.licenseKey } } },
                        Separator {},
                        SettingRow { title: "Gültig bis"; description: "Das Ablaufdatum Ihrer aktuellen Lizenz."; control: Component { InfoLabel { text: root.licenseExpiry } } },
                        Separator {},
                        SettingRow { title: "Geräte-ID"; description: "Die ID dieses Geräts, an das die Lizenz gebunden ist."; control: Component { InfoLabel { text: root.deviceId } } }
                    ]
                }

                SectionHeader { text: "ÜBER DIE APP" }
                Card {
                    content: [
                        SettingRow { title: "Version"; description: "Die aktuell installierte Version der Anwendung."; control: Component { InfoLabel { text: root.appVersion } } }
                    ]
                }
            
                Column {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 40
                    spacing: 4
                    Text { text: "Entwickelt von"; color: textSecondary; font.pixelSize: 11; anchors.horizontalCenter: parent.horizontalCenter }
                    Image { source: "qrc:/assets/an_logo.png"; width: 90; height: 32; fillMode: Image.PreserveAspectFit; anchors.horizontalCenter: parent.horizontalCenter }
                    Text { text: "Alpha Nex Digital Solutions"; color: textPrimary; font.pixelSize: 12; anchors.horizontalCenter: parent.horizontalCenter }
                }
            }
        }
    }
}