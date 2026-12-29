#include "PublicIpService.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QUrl>

namespace ghostlink {

PublicIpService::PublicIpService(QObject *parent)
    : QObject(parent)
{
}

void PublicIpService::refresh()
{
    QNetworkRequest req(QUrl(QStringLiteral("https://ipinfo.io/json")));
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("GhostLink"));
    req.setTransferTimeout(8000);
    QNetworkReply *reply = m_net.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit failed();
            return;
        }
        const QJsonObject o = QJsonDocument::fromJson(reply->readAll()).object();
        emit resolved(o.value("ip").toString(), o.value("city").toString(),
                      o.value("country").toString());
    });
}

} // namespace ghostlink
