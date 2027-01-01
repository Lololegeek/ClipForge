import QtQuick
import "../shapes.js" as Shapes

// The crosshair being changed, its history, and its file: every change is kept by itself a moment later, so the
// game shows it at once and leaving the page loses nothing.
QtObject {
    id: draft
    property var design: ({ id: "", name: "", layers: [] })
    property int selected: 0
    readonly property var layer: design.layers[selected] || null
    property var past: []
    property var future: []
    readonly property bool canUndo: past.length > 0
    readonly property bool canRedo: future.length > 0
    property string last: "" // what the last change was about: the steps of a slider are undone together
    function open(source) {
        design = Shapes.open(source);
        selected = Math.max(0, design.layers.length - 1);
        past = [];
        future = [];
        last = "";
    }
    // about: "" for a change undone on its own.
    function change(next, about) {
        if (!about || about !== last || !together.running) {
            past = past.concat([{ design: design, selected: selected }]).slice(-100);
            future = [];
        }
        last = about;
        together.restart();
        design = next;
        keep();
    }
    function rename(name) {
        change(Object.assign({}, design, { name: name }), "name");
    }
    function edit(values) {
        if (layer)
            setLayers(design.layers.map((l, i) => i === selected ? Object.assign({}, l, values) : l), selected + Object.keys(values).join());
    }
    function setLayers(layers, about) {
        change(Object.assign({}, design, { layers: layers }), about || "");
    }
    function add(shape, picture) {
        if (design.layers.length >= Shapes.MAX_LAYERS)
            return;
        setLayers(design.layers.concat([Shapes.create(shape, layer ? layer.color : "", picture)]));
        selected = design.layers.length - 1;
    }
    function duplicate(index) {
        if (design.layers.length >= Shapes.MAX_LAYERS)
            return;
        const list = design.layers.slice();
        list.splice(index + 1, 0, Object.assign({}, list[index]));
        setLayers(list);
        selected = index + 1;
    }
    function remove(index) {
        if (design.layers.length < 2)
            return;
        setLayers(design.layers.filter((l, i) => i !== index));
        selected = Math.min(selected > index ? selected - 1 : selected, design.layers.length - 1);
    }
    // step: 1 brings the shape forward, -1 sends it back.
    function move(index, step) {
        const to = index + step, list = design.layers.slice();
        if (to < 0 || to >= list.length)
            return;
        list.splice(to, 0, list.splice(index, 1)[0]);
        setLayers(list);
        selected = to;
    }
    function step(from, to) {
        const target = from[from.length - 1], here = { design: design, selected: selected };
        last = "";
        // The file keeps its id: undoing the first change of a copy does not make another copy.
        design = Object.assign({}, target.design, { id: design.id });
        selected = target.selected;
        keep();
        return [from.slice(0, -1), to.concat([here])];
    }
    function undo() {
        if (canUndo)
            [past, future] = step(past, future);
    }
    function redo() {
        if (canRedo)
            [future, past] = step(future, past);
    }
    property bool dirty: false
    function keep() {
        dirty = true;
        saving.restart();
    }
    function flush() {
        if (!dirty)
            return;
        dirty = false;
        const id = crosshairs.save(design);
        if (id && !design.id) { // a new crosshair, or the copy of a ready-made one: it is the one wanted in game
            design = Object.assign({}, design, { id: id });
            crosshairs.use(id);
        }
    }
    property Timer together: Timer {
        interval: 700
    }
    property Timer saving: Timer {
        interval: 350
        onTriggered: draft.flush()
    }
    Component.onDestruction: flush()
}
