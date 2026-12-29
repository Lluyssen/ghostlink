#pragma once

#include "core/NmParse.h"

#include <QObject>
#include <QStringList>
#include <functional>

namespace ghostlink {

// Thin asynchronous wrapper around `nmcli`. Every call runs in a QProcess
// so the interface never blocks; results come back through callbacks or
// signals on the GUI thread.
class NmController : public QObject
{
    Q_OBJECT
public:
    using Callback = std::function<void(bool ok, const QString &message)>;

    explicit NmController(QObject *parent = nullptr);

    void refreshProfiles();
    void pollActive();

    void activate(const QString &uuid, Callback done);
    void deactivate(const QString &uuid, Callback done);
    void remove(const QString &uuid, Callback done);

    // Stores the VPN user name and password in the given profiles
    // (password kept by NetworkManager, readable by root only).
    void setCredentials(const QStringList &uuids, const QString &user,
                        const QString &password, Callback done);

    // Routes all IPv6 traffic to a blackhole while the VPN is up, so the
    // real IPv6 address cannot leak outside the tunnel.
    void setIpv6Protection(const QStringList &uuids, bool enabled, Callback done);

    // Points a profile at another CyberGhost server (same certificates).
    void setRemote(const QString &uuid, const QString &host, int port, Callback done);

    // Imports a CyberGhost "OpenVPN" archive (.zip) or a single .ovpn file.
    // On success `done` receives the new profile UUID as message.
    void importProfile(const QString &path, bool ipv6Protection, Callback done);

    bool nmcliAvailable() const;

    // Error text returned when the VPN password is not stored in the profile.
    static QString missingSecretsMessage();

signals:
    void profilesChanged(const QList<ghostlink::VpnProfile> &profiles);
    void activeChanged(const QList<ghostlink::ActiveConnection> &active);

private:
    using RawCallback = std::function<void(int exitCode, const QString &out, const QString &err)>;
    void run(const QStringList &args, RawCallback done);
    void runChain(QList<QStringList> commands, Callback done);

    bool m_polling = false;
    bool m_refreshing = false;
};

} // namespace ghostlink
