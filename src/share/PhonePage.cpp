#include "PhonePage.h"
#include <QLocale>
namespace cf {
QByteArray phonePage(const QString &name, const QString &video, qint64 bytes) {
    static const QString page = QStringLiteral(R"(<!doctype html>
<html lang="fr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="robots" content="noindex"><title>%1</title>
<style>
*{box-sizing:border-box}
body{margin:0;min-height:100dvh;display:flex;flex-direction:column;justify-content:center;gap:20px;
padding:20px max(20px,env(safe-area-inset-right)) 28px max(20px,env(safe-area-inset-left));
background:#0c0c0e;color:#f4f4f5;font:16px/1.45 system-ui,sans-serif}
video{width:100%;max-height:62dvh;border-radius:12px;background:#000}
h1{font-size:20px;line-height:1.25;margin:0;overflow-wrap:anywhere}
p{margin:4px 0 0;color:#a1a1aa}
a{display:block;padding:15px;border-radius:12px;background:#f4f4f5;color:#0c0c0e;font-weight:600;text-align:center;text-decoration:none}
a:active{opacity:.8}
</style></head><body>
<video src="%2" controls playsinline preload="metadata"></video>
<div><h1>%1</h1><p>%3, envoyé par ClipForge</p></div>
<div><a href="%2?download" download="%1.mp4">Enregistrer la vidéo</a>
<p>Garde ClipForge ouvert sur ton PC jusqu'à la fin du téléchargement.</p></div>
</body></html>)");
    return page.arg(name.toHtmlEscaped(), video.toHtmlEscaped(), QLocale(QLocale::French).formattedDataSize(bytes, 1, QLocale::DataSizeTraditionalFormat).toHtmlEscaped()).toUtf8();
}
} // namespace cf
