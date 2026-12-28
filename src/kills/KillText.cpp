#include "KillText.h"
#include "PlayerName.h"
#include <QRegularExpression>
namespace cf {
QString minecraftUser(const QString &line) {
    static const QRegularExpression re(R"(Setting user: (\w+))");
    return re.match(line).captured(1);
}
bool minecraftKill(const QString &line, const QStringList &names) {
    const auto chat = line.indexOf("[CHAT] ");
    if (chat < 0)
        return false;
    static const QRegularExpression colours("§.");
    const QString text = line.mid(chat + 7).remove(colours).trimmed();
    // "<Name> hello" and "[VIP] Name: hello" are players talking.
    if (text.startsWith('<') || text.contains(": ") || text.contains(" » "))
        return false;
    static const QRegularExpression death(
        R"(^(.+?) (?:was|got|died|walked|fell|drowned|burned|hit|tried|didn't|suffocated|a été|est|s'est|a|n'a|brûla)\b.*?\b(?:by|escape|fighting|par|échapper à|combattant|combattait) (\w+)(?: (?:using|with|avec|à l'aide de|en utilisant) .+)?[.!]?$)",
        QRegularExpression::UseUnicodePropertiesOption);
    const auto m = death.match(text);
    return m.hasMatch() && names.contains(m.captured(2), Qt::CaseInsensitive) && !names.contains(m.captured(1), Qt::CaseInsensitive);
}
bool warThunderKill(const QString &message, const QStringList &names) {
    static const QRegularExpression kill(R"(^(.+?) \([^)]*\) (?:destroyed|shot down|a détruit|a abattu|détruit|abat) (.+)$)");
    QString text = message;
    text.replace(QChar(0xa0), ' ');
    const auto m = kill.match(text.trimmed());
    if (!m.hasMatch())
        return false;
    const QString killer = m.captured(1).section(' ', -1); // a squadron tag may come first
    for (const auto &name : names)
        if (killer.compare(name, Qt::CaseInsensitive) == 0 || m.captured(1).endsWith(' ' + name, Qt::CaseInsensitive) ||
            m.captured(1).compare(name, Qt::CaseInsensitive) == 0)
            return true;
    return false;
}
} // namespace cf
