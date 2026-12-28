import QtQuick

// One row of cards. A "lead" row starts with a double-size card, its neighbours stacked on two lines beside it.
Item {
    id: row
    required property var library
    required property var ids
    property bool lead: false
    property int columns: 4
    readonly property real gapX: 14
    readonly property real gapY: 22
    readonly property real cell: (width - gapX * (columns - 1)) / columns
    readonly property real cardHeight: Math.round(cell * 9 / 16) + 50
    signal opened(int clipId)
    signal menuRequested(int clipId, Item from)
    implicitHeight: (lead ? cardHeight * 2 + gapY : cardHeight) + gapY
    Repeater {
        model: row.ids
        ClipCard {
            required property int modelData
            required property int index
            readonly property int place: row.lead ? index - 1 : index
            readonly property int perLine: row.lead ? row.columns - 2 : row.columns
            library: row.library
            clipId: modelData
            big: row.lead && index === 0
            x: big ? 0 : ((row.lead ? 2 : 0) + place % perLine) * (row.cell + row.gapX)
            y: big ? 0 : Math.floor(place / perLine) * (row.cardHeight + row.gapY)
            width: big ? row.cell * 2 + row.gapX : row.cell
            height: big ? row.cardHeight * 2 + row.gapY : row.cardHeight
            onOpened: id => row.opened(id)
            onMenuRequested: (id, from) => row.menuRequested(id, from)
        }
    }
}
