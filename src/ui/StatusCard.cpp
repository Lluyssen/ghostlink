#include "StatusCard.h"

#include "Html.h"
#include "PowerButton.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QStyle>
#include <QVBoxLayout>

namespace ghostlink {

using ui::makeLabel;

namespace {

QFrame *makeTile(const QString &caption, QLabel **value, const char *valueStyle, QWidget *parent)
{
    auto *tile = new QFrame(parent);
    tile->setObjectName(QStringLiteral("tile"));
    auto *lay = new QVBoxLayout(tile);
    lay->setContentsMargins(12, 8, 12, 8);
    lay->setSpacing(2);
    lay->addWidget(makeLabel(caption, "caption", tile));
    *value = makeLabel(QStringLiteral("—"), valueStyle, tile);
    (*value)->setTextInteractionFlags(Qt::TextSelectableByMouse);
    lay->addWidget(*value);
    return tile;
}

} // namespace

StatusCard::StatusCard(QWidget *parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("card"));
    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(20, 20, 20, 20);
    lay->setSpacing(8);

    m_power = new PowerButton(this);
    connect(m_power, &QAbstractButton::clicked, this, &StatusCard::powerClicked);

    m_status = makeLabel(tr("Non protégé"), "status", this);
    m_status->setAlignment(Qt::AlignCenter);
    m_pill = makeLabel(QString(), "pill", this);
    m_pill->setTextFormat(Qt::RichText);
    m_pill->setAlignment(Qt::AlignCenter);

    auto *tiles = new QHBoxLayout;
    tiles->setSpacing(8);
    tiles->addWidget(makeTile(tr("Adresse IP"), &m_ip, "figure", this), 3);
    tiles->addWidget(makeTile(tr("Localisation"), &m_place, "value", this), 3);
    tiles->addWidget(makeTile(tr("Durée"), &m_duration, "figure", this), 2);

    m_error = makeLabel(QString(), "error", this);
    m_error->setWordWrap(true);
    m_error->hide();

    lay->addWidget(m_power, 0, Qt::AlignHCenter);
    lay->addWidget(m_status);
    lay->addWidget(m_pill, 0, Qt::AlignHCenter);
    lay->addSpacing(12);
    lay->addLayout(tiles);
    lay->addWidget(m_error);

    connect(&m_ticker, &QTimer::timeout, this, &StatusCard::tick);
    m_ticker.start(1000);
}

void StatusCard::setState(ConnectionManager::State state, const QString &whereHtml,
                          const QString &host)
{
    using State = ConnectionManager::State;
    switch (state) {
    case State::Disconnected:
        m_power->setState(PowerButton::State::Disconnected);
        m_status->setText(tr("Non protégé"));
        m_status->setProperty("tone", "danger");
        m_pill->setToolTip(QString());
        m_duration->setText(QStringLiteral("—"));
        m_since.invalidate();
        break;
    case State::Connecting:
        m_power->setState(PowerButton::State::Connecting);
        m_status->setText(tr("Connexion…"));
        m_status->setProperty("tone", "busy");
        m_pill->setText(whereHtml);
        m_duration->setText(QStringLiteral("…"));
        break;
    case State::Connected:
        m_power->setState(PowerButton::State::Connected);
        m_status->setText(tr("Protégé"));
        m_status->setProperty("tone", "ok");
        m_pill->setText(whereHtml);
        m_pill->setToolTip(host.isEmpty() ? QString() : tr("Serveur : %1").arg(host));
        if (!m_since.isValid())
            m_since.start();
        tick();
        break;
    }
    // Re-apply the style sheet rule that depends on the "tone" property.
    m_status->style()->unpolish(m_status);
    m_status->style()->polish(m_status);
}

void StatusCard::setIdleText(const QString &html)
{
    m_pill->setText(html);
}

void StatusCard::setPowerEnabled(bool enabled)
{
    m_power->setEnabled(enabled);
}

void StatusCard::setPublicIp(const QString &ip, const QString &placeHtml)
{
    m_ip->setText(ip.isEmpty() ? QStringLiteral("—") : ip);
    m_place->setText(placeHtml.isEmpty() ? QStringLiteral("—") : placeHtml);
}

void StatusCard::setPublicIpPending()
{
    m_ip->setText(QStringLiteral("…"));
    m_place->setText(QStringLiteral("…"));
}

void StatusCard::setPublicIpUnavailable()
{
    m_ip->setText(tr("indisponible"));
    m_place->setText(QStringLiteral("—"));
}

void StatusCard::showError(const QString &message)
{
    m_error->setText(message);
    m_error->show();
}

void StatusCard::clearError()
{
    m_error->hide();
}

void StatusCard::tick()
{
    if (!m_since.isValid())
        return;
    const qint64 s = m_since.elapsed() / 1000;
    m_duration->setText(QStringLiteral("%1:%2:%3")
                            .arg(s / 3600, 2, 10, QLatin1Char('0'))
                            .arg((s / 60) % 60, 2, 10, QLatin1Char('0'))
                            .arg(s % 60, 2, 10, QLatin1Char('0')));
}

} // namespace ghostlink
