#pragma once

#include <QString>
#include <QStringList>

namespace ghostlink {

struct OvpnInfo {
    QString remoteHost;
    int remotePort = 1194;
    QString proto;
    QStringList referencedFiles; // ca / cert / key / tls-auth ... file names
};

struct SanitizeResult {
    bool ok = false;
    QString error;     // French message for the user when !ok
    QString text;      // cleaned configuration, ready to import
    OvpnInfo info;
};

// Validates an OpenVPN client configuration before it is handed to
// NetworkManager. Any directive able to run a program (up, down, plugin...)
// makes the file rejected; "script-security" lines are dropped; referenced
// key/cert files must be plain file names next to the .ovpn file.
SanitizeResult sanitizeOvpn(const QString &text);

// True when a member name of a downloaded archive is safe to extract:
// no directory part, no hidden file, and an expected extension.
bool isSafeArchiveEntry(const QString &name);

} // namespace ghostlink
