#include "CrosshairCode.h"
#include <QJsonDocument>
namespace cf {
namespace {
const QString kPrefix =
    QStringLiteral("CFV1-"); // the number changes if an older ClipForge could not read the code
}
QString crosshairCode(const CrosshairDesign &design) {
    auto o = design.json();
    o.remove("id");
    return kPrefix +
           QString::fromLatin1(QJsonDocument(o)
                                   .toJson(QJsonDocument::Compact)
                                   .toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
}
std::optional<CrosshairDesign> crosshairFromCode(const QString &text) {
    QString code = text;
    code.remove(QChar('`')); // pasted from a Discord code block
    code = code.simplified().remove(' ');
    if (!code.startsWith(kPrefix) || code.size() > 2'500'000)
        return {};
    const auto bytes = QByteArray::fromBase64Encoding(code.mid(kPrefix.size()).toLatin1(),
                                                      QByteArray::Base64UrlEncoding |
                                                          QByteArray::AbortOnBase64DecodingErrors);
    const auto doc = bytes ? QJsonDocument::fromJson(*bytes) : QJsonDocument();
    auto design = CrosshairDesign::fromJson(doc.object());
    design.id.clear();
    if (design.layers.isEmpty())
        return {};
    return design;
}
} // namespace cf
