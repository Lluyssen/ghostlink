#include "Locations.h"
#include "Countries.h"

#include <QRegularExpression>
#include <algorithm>

namespace ghostlink {

QString Target::key() const
{
    return city.isEmpty() ? countryCode.toUpper()
                          : countryCode.toUpper() + QLatin1Char('/') + city;
}

Target Target::fromKey(const QString &key)
{
    Target t;
    const int slash = key.indexOf(QLatin1Char('/'));
    t.countryCode = (slash < 0 ? key : key.left(slash)).trimmed().toUpper();
    if (slash >= 0)
        t.city = key.mid(slash + 1).trimmed();
    if (!t.isValid())
        return {};
    return t;
}

QString hostPrefix(const QString &host)
{
    static const QRegularExpression re(QStringLiteral(R"(^(\d+-\d+)-[a-z]{2}\.cg-dialup\.net$)"),
                                       QRegularExpression::CaseInsensitiveOption);
    const auto m = re.match(host.trimmed());
    return m.hasMatch() ? m.captured(1) : QString();
}

QString countryHost(const QString &prefix, const QString &countryCode)
{
    if (prefix.isEmpty() || countryCode.size() != 2)
        return {};
    return QStringLiteral("%1-%2.cg-dialup.net").arg(prefix, countryCode.toLower());
}

QString serverHost(const QString &instance)
{
    static const QRegularExpression re(QStringLiteral(R"(^[A-Za-z0-9][A-Za-z0-9-]{0,62}$)"));
    const QString name = instance.trimmed();
    if (!re.match(name).hasMatch())
        return {};
    return name.toLower() + QStringLiteral(".cg-dialup.net");
}

QString cityFromServer(const QString &hostOrInstance)
{
    QString name = hostOrInstance.trimmed().toLower();
    const int dot = name.indexOf(QLatin1Char('.'));
    if (dot >= 0)
        name = name.left(dot);
    static const QRegularExpression suffix(QStringLiteral(R"(-s\d+(-i\d+)?$)"));
    const auto m = suffix.match(name);
    if (!m.hasMatch())
        return {};
    name.truncate(m.capturedStart());
    QStringList words = name.split(QLatin1Char('-'), Qt::SkipEmptyParts);
    for (QString &w : words)
        w[0] = w[0].toUpper();
    return words.join(QLatin1Char(' '));
}

QList<CliRow> parseCliTable(const QString &text)
{
    static const QRegularExpression ansi(QStringLiteral("\x1b\\[[0-9;]*[A-Za-z]"));
    static const QRegularExpression pct(QStringLiteral(R"(^(\d{1,3})\s*%$)"));
    QList<CliRow> rows;
    QString clean = text;
    clean.remove(ansi);
    for (const QString &raw : clean.split(QLatin1Char('\n'))) {
        const QString line = raw.trimmed();
        if (!line.startsWith(QLatin1Char('|')))
            continue;
        QStringList cells = line.split(QLatin1Char('|'));
        // "| 1 | Paris | x | 30% |" -> ["", " 1 ", " Paris ", " x ", " 30% ", ""]
        if (cells.size() < 6)
            continue;
        cells = cells.mid(1, cells.size() - 2);
        for (QString &c : cells)
            c = c.trimmed();
        bool isNumber = false;
        cells[0].toInt(&isNumber);
        if (!isNumber || cells[1].isEmpty())
            continue; // header line
        CliRow r;
        r.city = cells[1];
        r.instance = cells[2];
        const auto m = pct.match(cells.value(3));
        if (m.hasMatch())
            r.load = m.captured(1).toInt();
        rows << r;
    }
    return rows;
}

const CliRow *bestRow(const QList<CliRow> &rows)
{
    if (rows.isEmpty())
        return nullptr;
    auto it = std::min_element(rows.begin(), rows.end(), [](const CliRow &a, const CliRow &b) {
        const int la = a.load < 0 ? 1000 : a.load;
        const int lb = b.load < 0 ? 1000 : b.load;
        return la < lb;
    });
    return &*it;
}

QStringList knownCountryCodes()
{
    QStringList codes = countryNames().keys();
    codes.removeAll(QStringLiteral("UK")); // alias of GB
    std::sort(codes.begin(), codes.end());
    return codes;
}

} // namespace ghostlink
