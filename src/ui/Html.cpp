#include "Html.h"

#include "core/Countries.h"

#include <QLabel>

namespace ghostlink::ui {

QString emojiFont()
{
    return QStringLiteral("Noto Color Emoji");
}

QString flagHtml(const QString &countryCode)
{
    return QStringLiteral("<span style=\"font-family:'%1';\">%2</span>")
        .arg(emojiFont(), flagEmoji(countryCode));
}

QString locationHtml(const Target &t, bool withFlag)
{
    if (!t.isValid())
        return QString();
    QString text = countryName(t.countryCode).toHtmlEscaped();
    if (!t.isCountry())
        text = t.city.toHtmlEscaped() + QStringLiteral(", ") + text;
    return withFlag ? flagHtml(t.countryCode) + QLatin1Char(' ') + text : text;
}

QLabel *makeLabel(const QString &text, const char *objectName, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    l->setObjectName(QString::fromLatin1(objectName));
    return l;
}

} // namespace ghostlink::ui
