#include "Ovpn.h"

#include <QRegularExpression>
#include <QSet>

namespace ghostlink {

namespace {

bool isPlainFileName(const QString &name)
{
    return !name.isEmpty() && !name.contains(QLatin1Char('/'))
        && !name.contains(QLatin1Char('\\')) && name != QLatin1String(".")
        && name != QLatin1String("..") && !name.startsWith(QLatin1Char('-'));
}

QString unquote(QString s)
{
    s = s.trimmed();
    if (s.size() >= 2
        && ((s.startsWith('"') && s.endsWith('"'))
            || (s.startsWith('\'') && s.endsWith('\''))))
        s = s.mid(1, s.size() - 2);
    return s;
}

} // namespace

SanitizeResult sanitizeOvpn(const QString &text)
{
    // Directives that make OpenVPN execute external programs or load code.
    static const QSet<QString> forbidden = {
        "up", "down", "down-pre", "route-up", "route-pre-down", "ipchange",
        "tls-verify", "plugin", "client-connect", "client-disconnect",
        "learn-address", "auth-user-pass-verify", "iproute", "setenv-safe",
        "up-restart", "management", "daemon", "log", "log-append",
        "writepid", "status", "config", "cd", "chroot",
    };
    // Directives whose argument is a file next to the configuration.
    static const QSet<QString> fileDirectives = {
        "ca", "cert", "key", "tls-auth", "tls-crypt", "tls-crypt-v2",
        "pkcs12", "crl-verify", "dh",
    };
    static const QRegularExpression ws(QStringLiteral("\\s+"));
    static const QRegularExpression openTag(QStringLiteral(R"(^<([a-z0-9-]+)>$)"));

    SanitizeResult r;
    QStringList out;
    QString inlineBlock; // name of the <tag> block we are inside, if any
    bool sawClient = false;

    const QStringList lines = text.split(QLatin1Char('\n'));
    for (int i = 0; i < lines.size(); ++i) {
        QString raw = lines[i];
        if (raw.endsWith(QLatin1Char('\r')))
            raw.chop(1);
        const QString line = raw.trimmed();

        if (!inlineBlock.isEmpty()) {
            out << raw;
            if (line == QStringLiteral("</%1>").arg(inlineBlock))
                inlineBlock.clear();
            continue;
        }
        if (line.isEmpty() || line.startsWith('#') || line.startsWith(';')) {
            out << raw;
            continue;
        }
        auto tag = openTag.match(line.toLower());
        if (tag.hasMatch()) {
            inlineBlock = tag.captured(1);
            out << raw;
            continue;
        }

        QStringList parts = line.split(ws, Qt::SkipEmptyParts);
        const QString directive = parts.value(0).toLower();
        const QString arg = unquote(parts.mid(1).join(QLatin1Char(' ')));

        if (forbidden.contains(directive)) {
            r.error = QStringLiteral("Directive interdite dans le profil (ligne %1) : « %2 ».")
                          .arg(i + 1).arg(directive);
            return r;
        }
        if (directive == QLatin1String("script-security"))
            continue; // never needed for a client profile
        if (directive == QLatin1String("client"))
            sawClient = true;

        if (fileDirectives.contains(directive)) {
            QString file = parts.value(1);
            file = unquote(file);
            if (file != QLatin1String("[inline]")) {
                if (!isPlainFileName(file)) {
                    r.error = QStringLiteral("Chemin de fichier refusé (ligne %1) : « %2 ».")
                                  .arg(i + 1).arg(file);
                    return r;
                }
                r.info.referencedFiles << file;
            }
        }

        if (directive == QLatin1String("remote") && r.info.remoteHost.isEmpty()) {
            r.info.remoteHost = parts.value(1);
            bool okPort = false;
            const int port = parts.value(2).toInt(&okPort);
            if (okPort && port > 0 && port < 65536)
                r.info.remotePort = port;
            if (parts.size() > 3)
                r.info.proto = parts.value(3).toLower();
        }
        if (directive == QLatin1String("proto") && r.info.proto.isEmpty())
            r.info.proto = parts.value(1).toLower();

        Q_UNUSED(arg);
        out << raw;
    }

    if (!inlineBlock.isEmpty()) {
        r.error = QStringLiteral("Bloc <%1> non refermé dans le profil.").arg(inlineBlock);
        return r;
    }
    if (r.info.remoteHost.isEmpty()) {
        r.error = QStringLiteral("Aucun serveur (« remote ») dans le profil.");
        return r;
    }
    static const QRegularExpression hostRe(QStringLiteral(R"(^[A-Za-z0-9.-]{1,253}$)"));
    if (!hostRe.match(r.info.remoteHost).hasMatch()) {
        r.error = QStringLiteral("Nom de serveur invalide : « %1 ».").arg(r.info.remoteHost);
        return r;
    }
    if (!sawClient) {
        r.error = QStringLiteral("Ce fichier n'est pas un profil client OpenVPN.");
        return r;
    }

    r.text = out.join(QLatin1Char('\n'));
    if (!r.text.endsWith(QLatin1Char('\n')))
        r.text += QLatin1Char('\n');
    r.ok = true;
    return r;
}

bool isSafeArchiveEntry(const QString &name)
{
    if (!isPlainFileName(name) || name.startsWith(QLatin1Char('.')))
        return false;
    static const QRegularExpression ext(
        QStringLiteral(R"(\.(ovpn|conf|crt|key|pem)$)"),
        QRegularExpression::CaseInsensitiveOption);
    return ext.match(name).hasMatch();
}

} // namespace ghostlink
