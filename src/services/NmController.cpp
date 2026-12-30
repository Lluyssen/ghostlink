#include "NmController.h"

#include "core/Countries.h"
#include "core/Ovpn.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>

namespace ghostlink {

namespace {

constexpr qint64 kMaxImportSize = 2 * 1024 * 1024;
const QString kIpv6Address = QStringLiteral("fd00:6767::2/128");
const QString kIpv6Routes = QStringLiteral("::/1 type=blackhole, 8000::/1 type=blackhole");

QProcessEnvironment cleanEnv()
{
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
    return env;
}

// Short synchronous helper, only used for local tools that finish at once.
bool runSync(const QString &program, const QStringList &args, QString *out, QString *err)
{
    QProcess p;
    p.setProcessEnvironment(cleanEnv());
    p.start(program, args);
    if (!p.waitForFinished(15000)) {
        p.kill();
        if (err)
            *err = QStringLiteral("%1 ne répond pas.").arg(program);
        return false;
    }
    if (out)
        *out = QString::fromUtf8(p.readAllStandardOutput());
    if (err)
        *err = QString::fromUtf8(p.readAllStandardError()).trimmed();
    return p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0;
}

QString firstLine(const QString &s)
{
    const QString t = s.trimmed();
    const int nl = t.indexOf(QLatin1Char('\n'));
    return nl < 0 ? t : t.left(nl);
}

QString humanError(const QString &err)
{
    QString e = firstLine(err);
    if (e.startsWith(QLatin1String("Error: ")))
        e = e.mid(7);
    // nmcli runs without a terminal here, so it cannot ask for a password that
    // is not stored in the profile ("... not given in passwd-file and nmcli
    // cannot ask without '--ask' option").
    if (e.contains(QLatin1String("secrets were required"), Qt::CaseInsensitive)
        || e.contains(QLatin1String("no secrets"), Qt::CaseInsensitive)
        || e.contains(QLatin1String("passwd-file"), Qt::CaseInsensitive)
        || e.contains(QLatin1String("cannot ask"), Qt::CaseInsensitive))
        return NmController::missingSecretsMessage();
    if (e.contains(QLatin1String("Timeout"), Qt::CaseInsensitive))
        return QStringLiteral("Le serveur ne répond pas (délai dépassé). Identifiants corrects ?");
    return e.isEmpty() ? QStringLiteral("Erreur inconnue de NetworkManager.") : e;
}

} // namespace

NmController::NmController(QObject *parent)
    : QObject(parent)
{
}

QString NmController::missingSecretsMessage()
{
    return QStringLiteral("Mot de passe VPN introuvable : saisissez les identifiants de l'appareil.");
}

bool NmController::nmcliAvailable() const
{
    return !QStandardPaths::findExecutable(QStringLiteral("nmcli")).isEmpty();
}

void NmController::run(const QStringList &args, RawCallback done)
{
    auto *p = new QProcess(this);
    p->setProcessEnvironment(cleanEnv());
    connect(p, &QProcess::finished, this, [p, done](int code, QProcess::ExitStatus status) {
        const QString out = QString::fromUtf8(p->readAllStandardOutput());
        const QString err = QString::fromUtf8(p->readAllStandardError());
        p->deleteLater();
        if (done)
            done(status == QProcess::NormalExit ? code : -1, out, err);
    });
    connect(p, &QProcess::errorOccurred, this, [p, done](QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart)
            return;
        p->deleteLater();
        if (done)
            done(-1, QString(), QStringLiteral("Impossible de lancer nmcli."));
    });
    p->start(QStringLiteral("nmcli"), args);
}

void NmController::runChain(QList<QStringList> commands, Callback done)
{
    if (commands.isEmpty()) {
        if (done)
            done(true, QString());
        return;
    }
    const QStringList first = commands.takeFirst();
    run(first, [this, commands, done](int code, const QString &, const QString &err) {
        if (code != 0) {
            if (done)
                done(false, humanError(err));
            return;
        }
        runChain(commands, done);
    });
}

void NmController::refreshProfiles()
{
    if (m_refreshing)
        return;
    m_refreshing = true;
    run({"-t", "-f", "UUID,TYPE", "connection", "show"},
        [this](int code, const QString &out, const QString &) {
            QStringList uuids;
            if (code == 0) {
                for (const QString &line : out.split('\n', Qt::SkipEmptyParts)) {
                    const QStringList f = splitTerse(line);
                    if (f.size() >= 2 && f[1] == QLatin1String("vpn"))
                        uuids << f[0];
                }
            }
            if (uuids.isEmpty()) {
                m_refreshing = false;
                emit profilesChanged({});
                return;
            }
            QStringList args{"-g", "connection.uuid,connection.id,vpn.data", "connection", "show"};
            args += uuids;
            run(args, [this](int code2, const QString &out2, const QString &) {
                m_refreshing = false;
                emit profilesChanged(code2 == 0 ? parseProfiles(out2) : QList<VpnProfile>{});
            });
        });
}

void NmController::pollActive()
{
    if (m_polling)
        return;
    m_polling = true;
    run({"-t", "-f", "UUID,TYPE,STATE", "connection", "show", "--active"},
        [this](int code, const QString &out, const QString &) {
            m_polling = false;
            if (code == 0)
                emit activeChanged(parseActive(out));
        });
}

void NmController::activate(const QString &uuid, Callback done)
{
    run({"--wait", "60", "connection", "up", "uuid", uuid},
        [done](int code, const QString &, const QString &err) {
            if (done)
                done(code == 0, code == 0 ? QString() : humanError(err));
        });
}

void NmController::deactivate(const QString &uuid, Callback done)
{
    run({"connection", "down", "uuid", uuid},
        [done](int code, const QString &, const QString &err) {
            if (done)
                done(code == 0, code == 0 ? QString() : humanError(err));
        });
}

void NmController::remove(const QString &uuid, Callback done)
{
    run({"connection", "delete", "uuid", uuid},
        [done](int code, const QString &, const QString &err) {
            if (done)
                done(code == 0, code == 0 ? QString() : humanError(err));
        });
}

void NmController::setCredentials(const QStringList &uuids, const QString &user,
                                  const QString &password, Callback done)
{
    QList<QStringList> cmds;
    for (const QString &uuid : uuids) {
        QStringList args{"connection", "modify", "uuid", uuid, "vpn.user-name", user};
        if (!password.isEmpty())
            args << "+vpn.data" << "password-flags=0"
                 << "vpn.secrets" << QStringLiteral("password=%1").arg(password);
        cmds << args;
    }
    runChain(cmds, done);
}

void NmController::setIpv6Protection(const QStringList &uuids, bool enabled, Callback done)
{
    QList<QStringList> cmds;
    for (const QString &uuid : uuids) {
        if (enabled)
            cmds << QStringList{"connection", "modify", "uuid", uuid,
                                "ipv6.method", "manual",
                                "ipv6.addresses", kIpv6Address,
                                "ipv6.routes", kIpv6Routes};
        else
            cmds << QStringList{"connection", "modify", "uuid", uuid,
                                "ipv6.routes", "", "ipv6.addresses", "",
                                "ipv6.method", "auto"};
    }
    runChain(cmds, done);
}

void NmController::setRemote(const QString &uuid, const QString &host, int port, Callback done)
{
    runChain({{"connection", "modify", "uuid", uuid, "+vpn.data",
               QStringLiteral("remote=%1:%2").arg(host).arg(port)}},
             done);
}

void NmController::importProfile(const QString &path, bool ipv6Protection, Callback done)
{
    auto fail = [done](const QString &msg) { if (done) done(false, msg); };

    const QFileInfo src(path);
    if (!src.isFile())
        return fail(QStringLiteral("Fichier introuvable."));
    if (src.size() > kMaxImportSize)
        return fail(QStringLiteral("Fichier trop gros pour un profil VPN."));

    QTemporaryDir tmp;
    if (!tmp.isValid())
        return fail(QStringLiteral("Impossible de créer un dossier temporaire."));
    const QDir work(tmp.path());

    QString ovpnName;
    if (src.suffix().compare(QLatin1String("zip"), Qt::CaseInsensitive) == 0) {
        QString list, err;
        if (!runSync(QStringLiteral("unzip"), {"-Z1", src.absoluteFilePath()}, &list, &err))
            return fail(QStringLiteral("Archive illisible (unzip est-il installé ?) %1").arg(err));
        QStringList members;
        for (const QString &m : list.split('\n', Qt::SkipEmptyParts)) {
            if (m.endsWith('/'))
                continue;
            if (!isSafeArchiveEntry(m))
                return fail(QStringLiteral("L'archive contient un fichier inattendu : « %1 ».").arg(m));
            members << m;
        }
        if (members.isEmpty())
            return fail(QStringLiteral("Archive vide."));
        QStringList args{"-o", "-j", "-q", src.absoluteFilePath()};
        args += members;
        args << "-d" << work.path();
        if (!runSync(QStringLiteral("unzip"), args, nullptr, &err))
            return fail(QStringLiteral("Extraction impossible : %1").arg(err));
        for (const QString &m : members)
            if (m.endsWith(QLatin1String(".ovpn"), Qt::CaseInsensitive)
                || m.endsWith(QLatin1String(".conf"), Qt::CaseInsensitive)) {
                if (!ovpnName.isEmpty())
                    return fail(QStringLiteral("L'archive contient plusieurs profils."));
                ovpnName = m;
            }
    } else {
        ovpnName = src.fileName();
        if (!QFile::copy(src.absoluteFilePath(), work.filePath(ovpnName)))
            return fail(QStringLiteral("Copie du profil impossible."));
    }
    if (ovpnName.isEmpty())
        return fail(QStringLiteral("Aucun fichier .ovpn dans l'archive."));

    QFile f(work.filePath(ovpnName));
    if (!f.open(QIODevice::ReadOnly))
        return fail(QStringLiteral("Lecture du profil impossible."));
    const SanitizeResult res = sanitizeOvpn(QString::fromUtf8(f.readAll()));
    f.close();
    if (!res.ok)
        return fail(res.error);

    // Referenced certificates: from the archive, or next to the .ovpn file.
    for (const QString &ref : res.info.referencedFiles) {
        if (QFileInfo::exists(work.filePath(ref)))
            continue;
        const QString beside = src.absoluteDir().filePath(ref);
        if (!QFileInfo(beside).isFile() || !QFile::copy(beside, work.filePath(ref)))
            return fail(QStringLiteral("Fichier manquant pour ce profil : « %1 ».").arg(ref));
    }

    const QString host = res.info.remoteHost.toLower();
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/profiles");
    QString destPath = base + '/' + host;
    for (int n = 2; QFileInfo::exists(destPath); ++n)
        destPath = QStringLiteral("%1/%2-%3").arg(base, host).arg(n);
    QDir dest;
    if (!dest.mkpath(destPath))
        return fail(QStringLiteral("Impossible de créer %1.").arg(destPath));
    dest.setPath(destPath);
    QFile::setPermissions(destPath, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);

    const QString ovpnDest = dest.filePath(host + QStringLiteral(".ovpn"));
    QFile out(ovpnDest);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return fail(QStringLiteral("Écriture du profil impossible."));
    out.write(res.text.toUtf8());
    out.close();
    QStringList written{ovpnDest};
    for (const QString &ref : res.info.referencedFiles) {
        const QString target = dest.filePath(ref);
        QFile::remove(target);
        if (!QFile::copy(work.filePath(ref), target))
            return fail(QStringLiteral("Copie de « %1 » impossible.").arg(ref));
        written << target;
    }
    for (const QString &w : written)
        QFile::setPermissions(w, QFile::ReadOwner | QFile::WriteOwner);

    const QString cc = countryCodeFromHost(host);
    const QString name = QStringLiteral("GhostLink · %1 · %2")
                             .arg(cc.isEmpty() ? host : countryName(cc), host.section('.', 0, 0));

    run({"connection", "import", "type", "openvpn", "file", ovpnDest},
        [this, done, name, ipv6Protection, destPath](int code, const QString &outText, const QString &err) {
            const QString uuid = uuidFromImportOutput(outText);
            if (code != 0 || uuid.isEmpty()) {
                QDir(destPath).removeRecursively();
                if (done)
                    done(false, QStringLiteral("Import refusé par NetworkManager : %1").arg(humanError(err)));
                return;
            }
            QList<QStringList> cmds{
                {"connection", "modify", "uuid", uuid, "connection.id", name,
                 "connection.autoconnect", "no"}};
            if (ipv6Protection)
                cmds << QStringList{"connection", "modify", "uuid", uuid,
                                    "ipv6.method", "manual", "ipv6.addresses", kIpv6Address,
                                    "ipv6.routes", kIpv6Routes};
            runChain(cmds, [done, uuid](bool ok, const QString &msg) {
                if (done)
                    done(ok, ok ? uuid : msg);
            });
        });
}

} // namespace ghostlink
