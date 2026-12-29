#pragma once

#include "core/Locations.h"

#include <QSettings>
#include <QStringList>

namespace ghostlink {

// User choices shown in the settings dialog.
struct Preferences {
    bool ipv6Protection = true;
    bool connectOnStart = false;
    bool closeToTray = true;
    bool notifications = true;
    bool startAtLogin = true;   // stored as the XDG autostart entry, not here
};

// Typed access to everything GhostLink remembers between runs
// (~/.config/ghostlink/ghostlink.conf).
class Settings
{
public:
    Preferences preferences() const;
    void setPreferences(const Preferences &p);

    QStringList favorites() const; // Target keys
    void setFavorites(const QStringList &keys);

    Target lastTarget() const;     // last successful connection
    void setLastTarget(const Target &t);

    Target currentTarget() const;  // where the base profile points to
    void setCurrentTarget(const Target &t);

    QString baseUuid() const;      // NetworkManager profile used for every location
    void setBaseUuid(const QString &uuid);

    QString hostPrefix() const;    // "87-1" part of "87-1-fr.cg-dialup.net"
    void setHostPrefix(const QString &prefix);

    QString vpnUser() const;
    void setVpnUser(const QString &user);

private:
    mutable QSettings m_store;
};

} // namespace ghostlink
