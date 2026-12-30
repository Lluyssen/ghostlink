#pragma once

#include "core/Locations.h"
#include "core/NmParse.h"

#include <QObject>
#include <QTimer>
#include <functional>

namespace ghostlink {

class CgCatalog;
class NmController;
class Settings;

// Owns the VPN state: which CyberGhost profile is used, where it points to,
// and whether it is up. The UI only calls connectTo()/disconnect() and
// listens to the signals.
class ConnectionManager : public QObject
{
    Q_OBJECT
public:
    enum class State { Disconnected, Connecting, Connected };
    Q_ENUM(State)

    ConnectionManager(NmController *nm, CgCatalog *catalog, Settings *settings,
                      QObject *parent = nullptr);

    void start();
    void refreshProfiles();

    State state() const { return m_state; }
    Target currentTarget() const { return m_currentTarget; }
    QString activeHost() const;      // server name of the active profile
    QString prefix() const { return m_prefix; }

    bool hasProfile() const { return baseProfile() != nullptr; }
    QStringList profileUuids() const;
    const VpnProfile *baseProfile() const;

    void connectTo(const Target &t);
    void disconnect(std::function<void()> then = {});

signals:
    void stateChanged(ghostlink::ConnectionManager::State state);
    void profilesChanged();
    void profilesLoadedFirstTime();
    void errorOccurred(const QString &message);
    // The profile has no stored password: ask for it, then call connectTo(target).
    void credentialsRequired(const ghostlink::Target &target);

private:
    void onProfiles(const QList<VpnProfile> &profiles);
    void onActive(const QList<ActiveConnection> &active);
    void setState(State s);
    void fail(const QString &uuid, const QString &message);
    void resolveHost(const Target &t,
                     std::function<void(const QString &host, const QString &err)> done);
    const VpnProfile *profile(const QString &uuid) const;

    NmController *m_nm;
    CgCatalog *m_catalog;
    Settings *m_settings;
    QTimer m_poll;

    QList<VpnProfile> m_profiles;
    QString m_prefix;
    QString m_activeUuid;   // profile currently up (or going up)
    QString m_pendingUuid;  // profile we asked NetworkManager to start
    Target m_currentTarget;
    State m_state = State::Disconnected;
    bool m_loaded = false;
};

} // namespace ghostlink
