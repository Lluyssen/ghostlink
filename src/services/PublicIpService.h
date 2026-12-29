#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QTimer>

class QNetworkReply;

namespace ghostlink {

// Asks which public address and place the internet sees.
// Each refresh replaces the previous one, starts on fresh connections (the
// route changes when the tunnel goes up or down) and retries a few times,
// falling back to an address-only service.
class PublicIpService : public QObject
{
    Q_OBJECT
public:
    explicit PublicIpService(QObject *parent = nullptr);

    // `delayMs` lets routes and DNS settle after a connection change.
    void refresh(int delayMs = 0);

signals:
    void resolved(const QString &ip, const QString &city, const QString &countryCode);
    void failed();

private:
    void request();
    void onFinished(QNetworkReply *reply, int generation);

    QNetworkAccessManager m_net;
    QTimer m_delay;
    QPointer<QNetworkReply> m_reply;
    int m_generation = 0;
    int m_attempt = 0;
};

} // namespace ghostlink
