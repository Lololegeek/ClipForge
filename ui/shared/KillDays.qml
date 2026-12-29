import QtQuick
import "../theme"
import "../next/controls"
import "../next/controls/format.js" as Format

// Kills per day, as bars. days: [{date, kills}], oldest first.
Item {
    id: chart
    property var days: []
    readonly property int most: Math.max(1, ...days.map(d => d.kills))
    readonly property real slot: width / Math.max(1, days.length)
    implicitHeight: 176
    Repeater {
        model: chart.days
        Item {
            id: day
            required property var modelData
            required property int index
            readonly property bool today: index === chart.days.length - 1
            readonly property date when: new Date(modelData.date + "T12:00")
            x: index * chart.slot
            width: chart.slot
            height: chart.height
            Accessible.name: Format.day(modelData.date + "T12:00") + " : " + Format.plural(modelData.kills, "kill")
            HoverHandler {
                id: hover
            }
            Tip {
                visible: hover.hovered
                text: parent.Accessible.name
            }
            Rectangle {
                id: bar
                anchors.horizontalCenter: parent.horizontalCenter
                y: chart.height - 26 - height
                width: Math.min(34, chart.slot * 0.62)
                height: day.modelData.kills ? Math.max(4, day.modelData.kills / chart.most * (chart.height - 50)) : 2
                topLeftRadius: day.modelData.kills ? 4 : 1
                topRightRadius: topLeftRadius
                color: day.modelData.kills ? Theme.kill : Theme.line
                opacity: hover.hovered || !day.modelData.kills ? 1 : 0.85
            }
            Text {
                visible: day.modelData.kills > 0
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: bar.top
                anchors.bottomMargin: 4
                text: day.modelData.kills
                color: Theme.text
                font.family: Theme.font
                font.pixelSize: 13
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                text: day.today ? "Auj." : day.when.toLocaleDateString(Qt.locale("fr_FR"), "ddd d")
                visible: chart.slot > 44 || (chart.days.length - 1 - day.index) % 2 === 0
                color: day.today ? Theme.text : Theme.secondary
                font.family: Theme.font
                font.pixelSize: 12
            }
        }
    }
}
