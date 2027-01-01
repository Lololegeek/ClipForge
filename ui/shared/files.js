.pragma library
// Address of a file for the players and pictures. "%" and "#" are allowed in a Windows name but mean something
// else in an address: a clip called "1v3 #2" would not open.
function toUrl(path) {
    return path ? "file:///" + String(path).replace(/\\/g, "/").replace(/%/g, "%25").replace(/#/g, "%23") : "";
}
