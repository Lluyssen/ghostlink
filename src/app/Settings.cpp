#include "Settings.h"

namespace ghostlink {

namespace {
const QString kDefaultPrefix = QStringLiteral("87-1");
}

Preferences Settings::preferences() const
{
    Preferences p;
    p.ipv6Protection = m_store.value("ipv6Protection", true).toBool();
    p.connectOnStart = m_store.value("connectOnStart", false).toBool();
    p.closeToTray = m_store.value("closeToTray", true).toBool();
    p.notifications = m_store.value("notifications", true).toBool();
    return p;
}

void Settings::setPreferences(const Preferences &p)
{
    m_store.setValue("ipv6Protection", p.ipv6Protection);
    m_store.setValue("connectOnStart", p.connectOnStart);
    m_store.setValue("closeToTray", p.closeToTray);
    m_store.setValue("notifications", p.notifications);
}

QStringList Settings::favorites() const
{
    QStringList keys;
    for (const QString &k : m_store.value("favorites").toStringList())
        if (Target::fromKey(k).isValid())
            keys << Target::fromKey(k).key();
    keys.removeDuplicates();
    return keys;
}

void Settings::setFavorites(const QStringList &keys) { m_store.setValue("favorites", keys); }

Target Settings::lastTarget() const { return Target::fromKey(m_store.value("lastTarget").toString()); }
void Settings::setLastTarget(const Target &t) { m_store.setValue("lastTarget", t.key()); }

Target Settings::currentTarget() const { return Target::fromKey(m_store.value("currentTarget").toString()); }
void Settings::setCurrentTarget(const Target &t) { m_store.setValue("currentTarget", t.key()); }

QString Settings::baseUuid() const { return m_store.value("baseUuid").toString(); }
void Settings::setBaseUuid(const QString &uuid) { m_store.setValue("baseUuid", uuid); }

QString Settings::hostPrefix() const { return m_store.value("hostPrefix", kDefaultPrefix).toString(); }
void Settings::setHostPrefix(const QString &prefix) { m_store.setValue("hostPrefix", prefix); }

QString Settings::vpnUser() const { return m_store.value("vpnUser").toString(); }
void Settings::setVpnUser(const QString &user) { m_store.setValue("vpnUser", user); }

} // namespace ghostlink
