#pragma once

#include <QList>
#include <QString>
#include <QStringList>

namespace ghostlink {

// A place the user can connect to: a whole country (city empty) or one city.
struct Target {
    QString countryCode; // "FR"
    QString city;        // "Paris", empty for "best server of the country"

    bool isValid() const { return countryCode.size() == 2; }
    bool isCountry() const { return city.isEmpty(); }
    QString key() const;                       // "FR" or "FR/Paris"
    static Target fromKey(const QString &key); // inverse of key()
    bool operator==(const Target &o) const { return key() == o.key(); }
};

// One row of a `cyberghostvpn` table (city list or server list).
struct CliRow {
    QString city;
    QString instance; // server name, or number of servers for a city list
    int load = -1;    // percent, -1 when unknown
};

// "87-1-fr.cg-dialup.net" -> "87-1". Empty when the host is not a
// country-level CyberGhost host.
QString hostPrefix(const QString &host);

// ("87-1", "DE") -> "87-1-de.cg-dialup.net"
QString countryHost(const QString &prefix, const QString &countryCode);

// "paris-s404-i01" -> "paris-s404-i01.cg-dialup.net"; empty if the name
// contains anything but letters, digits and dashes.
QString serverHost(const QString &instance);

// "paris-s404-i01.cg-dialup.net" -> "Paris"; "new-york-s12-i03" -> "New York".
QString cityFromServer(const QString &hostOrInstance);

// Parses the ASCII tables printed by `cyberghostvpn --country-code XX`
// (cities) and `--country-code XX --city NAME` (servers). ANSI colour
// codes and decoration lines are ignored.
QList<CliRow> parseCliTable(const QString &text);

// Lowest-load row (first one when loads are unknown); nullptr if empty.
const CliRow *bestRow(const QList<CliRow> &rows);

// Every ISO code GhostLink knows a French name for, sorted.
QStringList knownCountryCodes();

} // namespace ghostlink
