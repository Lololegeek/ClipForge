.pragma library
// What the editor knows of each shape: its name and the values that change it. The drawing itself is in
// src/crosshair/design; fields left out of a saved shape have the values of DEFAULTS (CrosshairLayer.h).
const DEFAULTS = {
    shape: "cross", color: "#00ff8c", opacity: 1, size: 8, thickness: 2, gap: 4, rotation: 0, outline: 1, outlineColor: "#000000",
    x: 0, y: 0, up: true, right: true, down: true, left: true, image: ""
};
const MAX_LAYERS = 8;
const COLORS = ["#ffffff", "#00ff8c", "#2ce8ff", "#5b8cff", "#9d8cff", "#ff5fd2", "#ff3b4a", "#ff9a2e", "#ffe14a", "#000000"];

const size = (label, to) => ({ key: "size", label: label, from: 1, to: to });
const thickness = { key: "thickness", label: "Épaisseur", from: 1, to: 20 };
const gap = (label, to, unit) => ({ key: "gap", label: label, from: 0, to: to, unit: unit });
const rotation = { key: "rotation", label: "Rotation", from: 0, to: 359, unit: "°" };
const outline = { key: "outline", label: "Contour", from: 0, to: 6 };

const SHAPES = [
    { id: "cross", name: "Croix", sides: "Branches", start: {}, fields: [size("Longueur", 100), thickness, gap("Écart au centre", 60), rotation, outline] },
    { id: "dot", name: "Point", start: { size: 4 }, fields: [size("Taille", 60), outline] },
    { id: "circle", name: "Cercle", sides: "Quarts", start: { size: 28, gap: 0 }, fields: [size("Diamètre", 200), thickness, gap("Ouverture", 85, "°"), rotation, outline] },
    { id: "square", name: "Carré", sides: "Côtés", start: { size: 24, gap: 0 }, fields: [size("Taille", 200), thickness, gap("Ouverture", 100), rotation, outline] },
    { id: "chevron", name: "Chevron", start: { size: 16, gap: 0 }, fields: [size("Largeur", 100), thickness, gap("Écart au centre", 100), rotation, outline] },
    { id: "image", name: "Image", start: { size: 48, outline: 0 }, fields: [size("Largeur", 200), rotation] }
];
const PLACE = [
    { key: "x", label: "Vers la droite", from: -200, to: 200 },
    { key: "y", label: "Vers le bas", from: -200, to: 200 }
];

function shapeOf(id) {
    return SHAPES.find(s => s.id === id) || SHAPES[0];
}
// A shape with all its values.
function full(layer) {
    return Object.assign({}, DEFAULTS, layer);
}
// picture: {image, size}, for an image only.
function create(id, color, picture) {
    const layer = Object.assign({}, DEFAULTS, shapeOf(id).start, { shape: id });
    if (color)
        layer.color = color;
    return Object.assign(layer, picture);
}
function open(design) {
    return { id: design.builtin ? "" : design.id || "", name: design.builtin ? design.name + " perso" : design.name, layers: design.layers.map(full) };
}
