#include "ConnectionManager.h"

#include "Settings.h"
#include "core/Countries.h"
#include "services/CgCatalog.h"
#include "services/NmController.h"

namespace ghostlink {

ConnectionManager::ConnectionManager(NmController *nm, CgCatalog *catalog, Settings *settings,
                                     QObject *parent)
    : QObject(parent)
    , m_nm(nm)
    , m_catalog(catalog)
    , m_settings(settings)
    , m_prefix(settings->hostPrefix())
    , m_currentTarget(settings->currentTarget())
{
    connect(m_nm, &NmController::profilesChanged, this, &ConnectionManager::onProfiles);
    connect(m_nm, &NmController::activeChanged, this, &ConnectionManager::onActive);
    connect(&m_poll, &QTimer::timeout, m_nm, &NmController::pollActive);
}

void ConnectionManager::start()
{
    m_poll.start(2000);
    m_nm->refreshProfiles();
}

void ConnectionManager::refreshProfiles()
{
    m_nm->refreshProfiles();
}

const VpnProfile *ConnectionManager::profile(const QString &uuid) const
{
    if (uuid.isEmpty())
        return nullptr;
    for (const auto &p : m_profiles)
        if (p.uuid == uuid)
            return &p;
    return nullptr;
}

const VpnProfile *ConnectionManager::baseProfile() const
{
    if (const VpnProfile *p = profile(m_settings->baseUuid()))
        return p;
    return m_profiles.isEmpty() ? nullptr : &m_profiles.first();
}

QStringList ConnectionManager::profileUuids() const
{
    QStringList uuids;
    for (const auto &p : m_profiles)
        uuids << p.uuid;
    return uuids;
}

QString ConnectionManager::activeHost() const
{
    const VpnProfile *p = profile(m_activeUuid);
    return p ? p->host : QString();
}

// ---------------------------------------------------------------- NetworkManager events

void ConnectionManager::onProfiles(const QList<VpnProfile> &profiles)
{
    const bool first = !m_loaded;
    m_profiles = profiles;
    m_loaded = true;

    if (const VpnProfile *base = baseProfile()) {
        m_settings->setBaseUuid(base->uuid);
        const QString prefix = hostPrefix(base->host);
        if (!prefix.isEmpty() && prefix != m_prefix) {
            m_prefix = prefix;
            m_settings->setHostPrefix(prefix);
        }
        if (!m_currentTarget.isValid()) {
            const QString cc = countryCodeFromHost(base->host);
            if (!cc.isEmpty())
                m_currentTarget = Target{cc, QString()};
        }
        m_catalog->checkCountries(m_prefix);
    }
    emit profilesChanged();
    if (first)
        emit profilesLoadedFirstTime();
    m_nm->pollActive();
}

void ConnectionManager::onActive(const QList<ActiveConnection> &active)
{
    QString uuid, state;
    for (const auto &a : active) {
        if (a.type == QLatin1String("vpn") && profile(a.uuid)) {
            uuid = a.uuid;
            state = a.state;
            break;
        }
    }

    // A VPN profile started elsewhere that we do not know yet.
    if (uuid.isEmpty() && m_loaded) {
        for (const auto &a : active)
            if (a.type == QLatin1String("vpn") && !profile(a.uuid)) {
                m_nm->refreshProfiles();
                break;
            }
    }

    State s;
    if (state == QLatin1String("activated"))
        s = State::Connected;
    else if (!state.isEmpty())
        s = State::Connecting;
    else
        s = m_pendingUuid.isEmpty() ? State::Disconnected : State::Connecting;

    if (!uuid.isEmpty())
        m_activeUuid = uuid;
    else if (m_pendingUuid.isEmpty())
        m_activeUuid.clear();
    setState(s);
}

void ConnectionManager::setState(State s)
{
    if (s == m_state)
        return;
    m_state = s;
    if (s == State::Connected) {
        m_pendingUuid.clear();
        m_settings->setLastTarget(m_currentTarget);
        m_nm->refreshProfiles(); // up-to-date server name
    }
    emit stateChanged(s);
}

// ---------------------------------------------------------------- actions

void ConnectionManager::resolveHost(const Target &t,
                                    std::function<void(const QString &, const QString &)> done)
{
    if (t.isCountry()) {
        const QString host = countryHost(m_prefix, t.countryCode);
        done(host, host.isEmpty() ? tr("Pays invalide.") : QString());
        return;
    }
    m_catalog->servers(t.countryCode, t.city, [done](const QList<CliRow> &rows, const QString &err) {
        const CliRow *best = bestRow(rows);
        if (!best)
            done(QString(), err.isEmpty() ? tr("Aucun serveur disponible.") : err);
        else
            done(serverHost(best->instance), QString());
    });
}

void ConnectionManager::fail(const QString &uuid, const QString &message)
{
    if (m_pendingUuid == uuid)
        m_pendingUuid.clear();
    if (m_activeUuid == uuid)
        m_activeUuid.clear();
    setState(State::Disconnected);
    emit errorOccurred(message);
    m_nm->pollActive();
}

void ConnectionManager::connectTo(const Target &t)
{
    const VpnProfile *base = baseProfile();
    if (!t.isValid() || !base)
        return;
    if (m_state != State::Disconnected) {
        if (t == m_currentTarget)
            return;
        disconnect([this, t] { connectTo(t); });
        return;
    }

    const QString uuid = base->uuid;
    const int port = base->port;
    m_pendingUuid = uuid;
    m_activeUuid = uuid;
    m_currentTarget = t;
    setState(State::Connecting);

    resolveHost(t, [this, t, uuid, port](const QString &host, const QString &err) {
        if (m_pendingUuid != uuid || !(m_currentTarget == t))
            return; // cancelled meanwhile
        if (host.isEmpty())
            return fail(uuid, err);
        m_nm->setRemote(uuid, host, port, [this, t, uuid](bool ok, const QString &msg) {
            if (!ok)
                return fail(uuid, msg);
            m_settings->setCurrentTarget(t);
            m_nm->activate(uuid, [this, t, uuid](bool ok2, const QString &msg2) {
                if (!ok2 && m_pendingUuid == uuid && msg2 == NmController::missingSecretsMessage()) {
                    m_pendingUuid.clear();
                    m_activeUuid.clear();
                    setState(State::Disconnected);
                    emit credentialsRequired(t);
                } else if (!ok2 && m_pendingUuid == uuid)
                    fail(uuid, msg2);
                else
                    m_nm->pollActive();
            });
        });
    });
}

void ConnectionManager::disconnect(std::function<void()> then)
{
    const QString uuid = m_activeUuid;
    m_pendingUuid.clear();
    if (uuid.isEmpty()) {
        setState(State::Disconnected);
        if (then)
            then();
        return;
    }
    m_nm->deactivate(uuid, [this, then](bool ok, const QString &msg) {
        if (!ok && !msg.contains(QLatin1String("not an active"), Qt::CaseInsensitive))
            emit errorOccurred(msg);
        m_activeUuid.clear();
        setState(State::Disconnected);
        m_nm->pollActive();
        if (then)
            QTimer::singleShot(400, this, then);
    });
}

} // namespace ghostlink
