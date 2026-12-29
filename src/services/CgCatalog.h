#pragma once

#include "core/Locations.h"

#include <QHash>
#include <QObject>
#include <functional>

namespace ghostlink {

// Where GhostLink can connect:
//  - countries: every known code whose "<prefix>-<cc>.cg-dialup.net" host
//    resolves in DNS;
//  - cities and their servers: read from the official `cyberghostvpn` tool
//    when it is installed (it lists them without root rights).
class CgCatalog : public QObject
{
    Q_OBJECT
public:
    using RowsCallback = std::function<void(const QList<CliRow> &rows, const QString &error)>;

    explicit CgCatalog(QObject *parent = nullptr);

    bool citiesAvailable() const;

    // Resolves the country hosts for `prefix`; emits countryChecked for each.
    void checkCountries(const QString &prefix);
    bool isCountryAvailable(const QString &cc) const { return m_available.value(cc, false); }
    bool isCountryChecked(const QString &cc) const { return m_available.contains(cc); }

    void cities(const QString &cc, RowsCallback done);
    void servers(const QString &cc, const QString &city, RowsCallback done);

    // Cached city list (empty until cities() has answered for this code).
    QList<CliRow> cachedCities(const QString &cc) const { return m_cityCache.value(cc); }

signals:
    void countryChecked(const QString &cc, bool available);

private:
    void runCli(const QStringList &args, RowsCallback done);

    QString m_checkedPrefix;
    QHash<QString, bool> m_available;
    QHash<QString, QList<CliRow>> m_cityCache;
};

} // namespace ghostlink
