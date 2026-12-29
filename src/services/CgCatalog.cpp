#include "CgCatalog.h"

#include <QHostInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QTimer>

namespace ghostlink {

CgCatalog::CgCatalog(QObject *parent)
    : QObject(parent)
{
}

bool CgCatalog::citiesAvailable() const
{
    return !QStandardPaths::findExecutable(QStringLiteral("cyberghostvpn")).isEmpty();
}

void CgCatalog::checkCountries(const QString &prefix)
{
    if (prefix.isEmpty() || prefix == m_checkedPrefix)
        return;
    m_checkedPrefix = prefix;
    m_available.clear();
    for (const QString &cc : knownCountryCodes()) {
        const QString host = countryHost(prefix, cc);
        QHostInfo::lookupHost(host, this, [this, cc, prefix](const QHostInfo &info) {
            if (prefix != m_checkedPrefix)
                return; // stale answer for an older prefix
            const bool ok = info.error() == QHostInfo::NoError && !info.addresses().isEmpty();
            m_available.insert(cc, ok);
            emit countryChecked(cc, ok);
        });
    }
}

void CgCatalog::cities(const QString &cc, RowsCallback done)
{
    const QString code = cc.toUpper();
    if (m_cityCache.contains(code)) {
        done(m_cityCache.value(code), QString());
        return;
    }
    runCli({QStringLiteral("--country-code"), code},
           [this, code, done](const QList<CliRow> &rows, const QString &err) {
               if (err.isEmpty())
                   m_cityCache.insert(code, rows);
               done(rows, err);
           });
}

void CgCatalog::servers(const QString &cc, const QString &city, RowsCallback done)
{
    runCli({QStringLiteral("--country-code"), cc.toUpper(), QStringLiteral("--city"), city},
           [done](const QList<CliRow> &rows, const QString &err) {
               // The tool prints only real server names here; keep valid ones.
               QList<CliRow> valid;
               for (const CliRow &r : rows)
                   if (!serverHost(r.instance).isEmpty())
                       valid << r;
               done(valid, err.isEmpty() && valid.isEmpty()
                               ? QObject::tr("Aucun serveur trouvé pour cette ville.") : err);
           });
}

void CgCatalog::runCli(const QStringList &args, RowsCallback done)
{
    if (!citiesAvailable()) {
        done({}, tr("Liste des villes indisponible : l'outil « cyberghostvpn » n'est pas installé."));
        return;
    }
    auto *p = new QProcess(this);
    auto *timer = new QTimer(p);
    timer->setSingleShot(true);
    connect(timer, &QTimer::timeout, p, [p] { p->kill(); });
    connect(p, &QProcess::finished, this, [p, done](int code, QProcess::ExitStatus status) {
        const QString out = QString::fromUtf8(p->readAllStandardOutput());
        p->deleteLater();
        const QList<CliRow> rows = parseCliTable(out);
        if (status != QProcess::NormalExit)
            done({}, QObject::tr("L'outil cyberghostvpn ne répond pas."));
        else if (rows.isEmpty())
            done({}, code == 0 ? QObject::tr("Aucune ville trouvée.")
                               : QObject::tr("L'outil cyberghostvpn a échoué (compte configuré ?)."));
        else
            done(rows, QString());
    });
    connect(p, &QProcess::errorOccurred, this, [p, done](QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart)
            return;
        p->deleteLater();
        done({}, QObject::tr("Impossible de lancer cyberghostvpn."));
    });
    timer->start(45000);
    p->start(QStringLiteral("cyberghostvpn"), args);
}

} // namespace ghostlink
