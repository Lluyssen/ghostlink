#include "PublicIpService.h"

#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QUrl>

namespace ghostlink {

namespace {
constexpr int kTimeoutMs = 6000;
constexpr int kMaxAttempts = 4;    // attempts 0-1 on ipinfo, 2-3 on ipify
constexpr int kRetryStepMs = 1500;

QUrl endpoint(int attempt)
{
    return QUrl(attempt < 2 ? QStringLiteral("https://ipinfo.io/json")
                            : QStringLiteral("https://api.ipify.org/?format=json"));
}
} // namespace

PublicIpService::PublicIpService(QObject *parent)
    : QObject(parent)
{
    m_delay.setSingleShot(true);
    connect(&m_delay, &QTimer::timeout, this, &PublicIpService::request);
}

void PublicIpService::refresh(int delayMs)
{
    ++m_generation; // any reply still in flight is now stale
    m_attempt = 0;
    if (m_reply)
        m_reply->abort();
    m_delay.start(qMax(0, delayMs));
}

void PublicIpService::request()
{
    // Connections kept alive from before a route change would hang.
    m_net.clearConnectionCache();

    QNetworkRequest req(endpoint(m_attempt));
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("GhostLink"));
    req.setTransferTimeout(kTimeoutMs);
    QNetworkReply *reply = m_net.get(req);
    m_reply = reply;
    const int generation = m_generation;
    connect(reply, &QNetworkReply::finished, this,
            [this, reply, generation] { onFinished(reply, generation); });
}

void PublicIpService::onFinished(QNetworkReply *reply, int generation)
{
    reply->deleteLater();
    if (generation != m_generation)
        return; // superseded by a newer refresh

    const QJsonObject o = reply->error() == QNetworkReply::NoError
        ? QJsonDocument::fromJson(reply->readAll()).object()
        : QJsonObject();
    const QString ip = o.value(QStringLiteral("ip")).toString();
    if (!QHostAddress(ip).isNull()) {
        emit resolved(ip, o.value(QStringLiteral("city")).toString(),
                      o.value(QStringLiteral("country")).toString());
        return;
    }

    if (++m_attempt < kMaxAttempts) {
        m_delay.start(kRetryStepMs * m_attempt);
        return;
    }
    emit failed();
}

} // namespace ghostlink
