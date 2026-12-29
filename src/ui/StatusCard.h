#pragma once

#include "app/ConnectionManager.h"

#include <QElapsedTimer>
#include <QFrame>
#include <QTimer>

class QLabel;

namespace ghostlink {

class PowerButton;

// Top card: power button, status, location pill and IP / place / duration tiles.
class StatusCard : public QFrame
{
    Q_OBJECT
public:
    explicit StatusCard(QWidget *parent = nullptr);

    // `whereHtml` is the location as rich text; `host` goes in a tooltip.
    void setState(ConnectionManager::State state, const QString &whereHtml, const QString &host);
    void setIdleText(const QString &html); // pill text while disconnected
    void setPowerEnabled(bool enabled);

    void setPublicIp(const QString &ip, const QString &placeHtml);
    void setPublicIpPending();
    void setPublicIpUnavailable();

    void showError(const QString &message);
    void clearError();

signals:
    void powerClicked();

private:
    void tick();

    PowerButton *m_power;
    QLabel *m_status;
    QLabel *m_pill;
    QLabel *m_ip;
    QLabel *m_place;
    QLabel *m_duration;
    QLabel *m_error;
    QTimer m_ticker;
    QElapsedTimer m_since;
};

} // namespace ghostlink
