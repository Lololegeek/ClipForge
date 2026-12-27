import QtQuick
import "../../theme"

// Messages in the bottom right corner. show({title, sub, image, error, actions, life, progress, key, ended}):
//   actions: [{name, run}] · life in ms, 0 = until closed · progress: function returning 0 to 1
//   key: replaces the toast with the same key · ended: called when it goes away without an action
Item {
    id: host
    property var entries: ({})
    property int counter: 0
    readonly property int count: rows.count
    function show(entry) {
        if (entry.key)
            for (let i = 0; i < rows.count; ++i)
                if (entries[rows.get(i).uid].key === entry.key) {
                    drop(rows.get(i).uid, true);
                    break;
                }
        const uid = ++counter;
        entries[uid] = entry;
        rows.append({ uid: uid });
        while (rows.count > 4)
            drop(rows.get(0).uid, true);
        return uid;
    }
    function close(key) {
        for (let i = 0; i < rows.count; ++i)
            if (entries[rows.get(i).uid].key === key)
                return drop(rows.get(i).uid, true);
    }
    function drop(uid, notify) {
        for (let i = 0; i < rows.count; ++i)
            if (rows.get(i).uid === uid) {
                const entry = entries[uid];
                rows.remove(i);
                delete entries[uid];
                if (notify && entry.ended)
                    entry.ended();
                return;
            }
    }
    ListModel {
        id: rows
    }
    ListView {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 16
        width: Math.min(420, host.width - 32)
        height: Math.min(contentHeight, host.height - 32)
        interactive: false
        spacing: 8
        model: rows
        delegate: Toast {
            required property int uid
            width: ListView.view.width
            entry: host.entries[uid] || ({})
            onDismissed: byUser => host.drop(uid, byUser)
        }
        add: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.time(180) }
            NumberAnimation { property: "x"; from: Theme.motion ? 24 : 0; to: 0; duration: Theme.time(220); easing.type: Easing.OutCubic }
        }
        displaced: Transition {
            NumberAnimation { property: "y"; duration: Theme.time(180); easing.type: Easing.OutCubic }
            NumberAnimation { property: "opacity"; to: 1; duration: Theme.time(80) }
        }
        remove: Transition {
            NumberAnimation { property: "opacity"; to: 0; duration: Theme.time(120) }
        }
    }
}
