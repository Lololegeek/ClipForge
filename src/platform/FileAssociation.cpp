#include "FileAssociation.h"
#include <QDir>
#include <QList>
#include <windows.h>
// After windows.h, which it needs.
#include <shlobj.h>
namespace cf::association {
namespace {
struct Value {
    QString key;  // relative to the classes key
    QString name; // empty = the key's default value
    QString data;
};
QString native(const QString &exe) {
    return QDir::toNativeSeparators(exe);
}
QList<Value> values(const QString &exe) {
    const QString prog = kProgId;
    const QString icon = native(exe) + ",0";
    return {
        {".cfclip", {}, prog},
        {".cfclip\\OpenWithProgids", prog, {}},
        {prog, {}, "Clip ClipForge"},
        {prog, "FriendlyTypeName", "Clip ClipForge"},
        {prog + "\\DefaultIcon", {}, icon},
        {prog + "\\shell", {}, "open"},
        {prog + "\\shell\\open", "MUIVerb", "Ouvrir avec ClipForge"},
        {prog + "\\shell\\open", "Icon", icon},
        {prog + "\\shell\\open\\command", {}, openCommand(exe)},
        {prog + "\\shell\\exportmp4", "MUIVerb", "Exporter en MP4 avec ClipForge"},
        {prog + "\\shell\\exportmp4", "Icon", icon},
        {prog + "\\shell\\exportmp4\\command", {}, exportCommand(exe)},
    };
}
std::wstring wide(const QString &s) {
    return s.toStdWString();
}
bool read(const QString &key, const QString &name, QString *out) {
    HKEY h = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, wide(key).c_str(), 0, KEY_QUERY_VALUE, &h) != ERROR_SUCCESS)
        return false;
    DWORD type = 0, size = 0;
    const std::wstring n = wide(name);
    LSTATUS s = RegQueryValueExW(h, n.empty() ? nullptr : n.c_str(), nullptr, &type, nullptr, &size);
    bool ok = s == ERROR_SUCCESS && type == REG_SZ;
    if (ok) {
        std::wstring buffer(size / sizeof(wchar_t) + 1, L'\0');
        s = RegQueryValueExW(h, n.empty() ? nullptr : n.c_str(), nullptr, &type,
                             reinterpret_cast<BYTE *>(buffer.data()), &size);
        ok = s == ERROR_SUCCESS;
        if (ok)
            *out = QString::fromWCharArray(buffer.c_str());
    }
    RegCloseKey(h);
    return ok;
}
bool write(const QString &key, const QString &name, const QString &data) {
    HKEY h = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, wide(key).c_str(), 0, nullptr, 0, KEY_SET_VALUE, nullptr, &h,
                        nullptr) != ERROR_SUCCESS)
        return false;
    const std::wstring n = wide(name), d = wide(data);
    const LSTATUS s =
        RegSetValueExW(h, n.empty() ? nullptr : n.c_str(), 0, REG_SZ,
                       reinterpret_cast<const BYTE *>(d.c_str()), DWORD((d.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(h);
    return s == ERROR_SUCCESS;
}
} // namespace
QString openCommand(const QString &exe) {
    return "\"" + native(exe) + "\" \"%1\"";
}
QString exportCommand(const QString &exe) {
    return "\"" + native(exe) + "\" --export-mp4 \"%1\"";
}
bool isRegistered(const QString &exe, const QString &classesKey) {
    for (const auto &v : values(exe)) {
        QString current;
        if (!read(classesKey + "\\" + v.key, v.name, &current) || current != v.data)
            return false;
    }
    return true;
}
bool registerCfclip(const QString &exe, const QString &classesKey) {
    bool changed = false, ok = true;
    for (const auto &v : values(exe)) {
        QString current;
        if (read(classesKey + "\\" + v.key, v.name, &current) && current == v.data)
            continue;
        ok = write(classesKey + "\\" + v.key, v.name, v.data) && ok;
        changed = true;
    }
    // Explorer caches icons and verbs: without this the old icon stays until the next sign-in.
    if (changed && classesKey == kClasses)
        SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
    return ok;
}
} // namespace cf::association
