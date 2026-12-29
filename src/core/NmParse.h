#pragma once

#include <QList>
#include <QString>
#include <QStringList>

namespace ghostlink {

struct VpnProfile {
    QString uuid;
    QString name;
    QString host;        // remote server, e.g. 87-1-fr.cg-dialup.net
    QString countryCode; // "FR" (empty for city servers)
    int port = 443;
};

struct ActiveConnection {
    QString uuid;
    QString type;
    QString state; // activating / activated / deactivating
};

// Splits one line of `nmcli -t` output on unescaped ':' and removes the
// backslash escapes ("\:" -> ":", "\\" -> "\").
QStringList splitTerse(const QString &line);

// Extracts the host of the first "remote = host:port" entry of vpn.data.
QString remoteFromVpnData(const QString &vpnData);

// Port of the first "remote = host:port" entry (443 when absent).
int remotePortFromVpnData(const QString &vpnData);

// Parses `nmcli -g connection.uuid,connection.id,vpn.data connection show ...`
// (blocks of three lines separated by a blank line). Only profiles whose
// remote is a CyberGhost host (*.cg-dialup.net) are returned.
QList<VpnProfile> parseProfiles(const QString &output);

// Parses `nmcli -t -f UUID,TYPE,STATE connection show --active`.
QList<ActiveConnection> parseActive(const QString &output);

// Reads the UUID printed by `nmcli connection import`.
QString uuidFromImportOutput(const QString &output);

bool isCyberGhostHost(const QString &host);

} // namespace ghostlink
