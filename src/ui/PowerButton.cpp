#include "PowerButton.h"
#include "Theme.h"

#include <QPainter>
#include <QPainterPath>

namespace ghostlink {

PowerButton::PowerButton(QWidget *parent)
    : QAbstractButton(parent)
{
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setAccessibleName(tr("Connexion VPN"));
    m_spin.setStartValue(0.0);
    m_spin.setEndValue(360.0);
    m_spin.setDuration(1200);
    m_spin.setLoopCount(-1);
    connect(&m_spin, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_angle = v.toReal();
        update();
    });
}

void PowerButton::setState(State s)
{
    if (s == m_state)
        return;
    m_state = s;
    if (s == State::Connecting)
        m_spin.start();
    else
        m_spin.stop();
    update();
}

void PowerButton::enterEvent(QEnterEvent *e)
{
    m_hover = true;
    update();
    QAbstractButton::enterEvent(e);
}

void PowerButton::leaveEvent(QEvent *e)
{
    m_hover = false;
    update();
    QAbstractButton::leaveEvent(e);
}

void PowerButton::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const qreal side = qMin(width(), height()) - 8;
    const QRectF outer((width() - side) / 2.0, (height() - side) / 2.0, side, side);
    const QPointF c = outer.center();

    QColor accent;
    switch (m_state) {
    case State::Disconnected: accent = theme::kIdle; break;
    case State::Connecting:   accent = theme::kBusy; break;
    case State::Connected:    accent = theme::kOk; break;
    }

    // Flat body on a raised surface; the ring carries the state colour.
    const QRectF body = outer.adjusted(side * 0.08, side * 0.08, -side * 0.08, -side * 0.08);
    p.setBrush(m_hover || isDown() ? theme::kCardHigh.lighter(108) : theme::kCardHigh);
    QPen ring(accent, side * 0.03);
    if (m_state == State::Disconnected && (m_hover || hasFocus()))
        ring.setColor(theme::kSecondary);
    p.setPen(ring);
    p.drawEllipse(body);

    // Spinner arc while connecting
    if (m_state == State::Connecting) {
        QPen arc(accent.lighter(130), side * 0.045, Qt::SolidLine, Qt::RoundCap);
        p.setPen(arc);
        p.setBrush(Qt::NoBrush);
        const QRectF r = body.adjusted(-side * 0.055, -side * 0.055, side * 0.055, side * 0.055);
        p.drawArc(r, int(-m_angle * 16), 90 * 16);
    }

    // Power glyph
    const qreal g = body.width() * 0.30;
    QPen glyph(m_state == State::Disconnected ? theme::kText : accent, side * 0.04,
               Qt::SolidLine, Qt::RoundCap);
    if (isDown())
        glyph.setColor(glyph.color().darker(120));
    p.setPen(glyph);
    p.setBrush(Qt::NoBrush);
    const QRectF gr(c.x() - g / 2, c.y() - g / 2 + g * 0.06, g, g);
    p.drawArc(gr, 120 * 16, 300 * 16);
    p.drawLine(QPointF(c.x(), c.y() - g * 0.62), QPointF(c.x(), c.y() - g * 0.05));
}

} // namespace ghostlink
