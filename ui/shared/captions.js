.pragma library

// The list with one text changed. Subtitles made from the voice share one look: style, size and height go to all.
function changed(list, index, values) {
    const look = {};
    if (list[index].spoken)
        for (const key of ["style", "size", "y"])
            if (key in values)
                look[key] = values[key];
    return list.map((c, i) => i === index ? Object.assign({}, c, values) : c.spoken ? Object.assign({}, c, look) : c);
}
