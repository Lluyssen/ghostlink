#pragma once

#include <QNetworkAccessManager>
#include <QObject>

namespace ghostlink {

// Asks ipinfo.io which public address and place the internet sees.
class PublicIpService : public QObject
{
    Q_OBJECT
public:
    explicit PublicIpService(QObject *parent = nullptr);
    void refresh();

signals:
    void resolved(const QString &ip, const QString &city, const QString &countryCode);
    void failed();

private:
    QNetworkAccessManager m_net;
};

} // namespace ghostlink
