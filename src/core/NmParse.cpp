#include "NmParse.h"
#include "Countries.h"

#include <QRegularExpression>

namespace ghostlink {

QStringList splitTerse(const QString &line)
{
    QStringList fields;
    QString cur;
    for (int i = 0; i < line.size(); ++i) {
        const QChar c = line[i];
        if (c == QLatin1Char('\\') && i + 1 < line.size()) {
            cur += line[++i];
        } else if (c == QLatin1Char(':')) {
            fields << cur;
            cur.clear();
        } else {
            cur += c;
        }
    }
    fields << cur;
    return fields;
}

QString remoteFromVpnData(const QString &vpnData)
{
    static const QRegularExpression re(QStringLiteral(R"((?:^|,)\s*remote\s*=\s*([A-Za-z0-9.-]+))"));
    const auto m = re.match(vpnData);
    return m.hasMatch() ? m.captured(1) : QString();
}

bool isCyberGhostHost(const QString &host)
{
    return host.endsWith(QLatin1String(".cg-dialup.net"), Qt::CaseInsensitive);
}

QList<VpnProfile> parseProfiles(const QString &output)
{
    QList<VpnProfile> profiles;
    const QStringList blocks = output.split(QRegularExpression(QStringLiteral("\\n\\s*\\n")),
                                            Qt::SkipEmptyParts);
    for (const QString &block : blocks) {
        const QStringList lines = block.split(QLatin1Char('\n'));
        if (lines.size() < 3)
            continue;
        VpnProfile p;
        p.uuid = lines[0].trimmed();
        p.name = lines[1].trimmed();
        p.host = remoteFromVpnData(lines.mid(2).join(QLatin1Char(' ')));
        if (p.uuid.isEmpty() || !isCyberGhostHost(p.host))
            continue;
        p.countryCode = countryCodeFromHost(p.host);
        profiles << p;
    }
    return profiles;
}

QList<ActiveConnection> parseActive(const QString &output)
{
    QList<ActiveConnection> list;
    const QStringList lines = output.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const QStringList f = splitTerse(line);
        if (f.size() < 3)
            continue;
        list << ActiveConnection{f[0], f[1], f[2]};
    }
    return list;
}

QString uuidFromImportOutput(const QString &output)
{
    static const QRegularExpression re(QStringLiteral(
        R"(\(([0-9a-fA-F]{8}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{12})\))"));
    const auto m = re.match(output);
    return m.hasMatch() ? m.captured(1).toLower() : QString();
}

} // namespace ghostlink
