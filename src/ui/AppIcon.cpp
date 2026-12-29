#include "AppIcon.h"
#include "Theme.h"

#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

namespace ghostlink {

namespace {

QIcon drawIcon(const QColor &ink)
{
    QIcon icon;
    for (int size : {16, 22, 24, 32, 48, 64, 128, 256}) {
        QPixmap pm(size, size);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        const qreal s = size;

        // Rounded hexagon-like shield
        QPainterPath shield;
        shield.moveTo(s * 0.50, s * 0.06);
        shield.lineTo(s * 0.88, s * 0.22);
        shield.cubicTo(s * 0.88, s * 0.62, s * 0.70, s * 0.84, s * 0.50, s * 0.95);
        shield.cubicTo(s * 0.30, s * 0.84, s * 0.12, s * 0.62, s * 0.12, s * 0.22);
        shield.closeSubpath();
        p.setBrush(theme::kCardHigh);
        p.setPen(QPen(ink, qMax(1.0, s * 0.05)));
        p.drawPath(shield);

        // Two interlocked links
        QPen link(ink, qMax(1.2, s * 0.075), Qt::SolidLine, Qt::RoundCap);
        p.setPen(link);
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(QRectF(s * 0.27, s * 0.36, s * 0.28, s * 0.20), s * 0.10, s * 0.10);
        p.drawRoundedRect(QRectF(s * 0.45, s * 0.46, s * 0.28, s * 0.20), s * 0.10, s * 0.10);
        p.end();
        icon.addPixmap(pm);
    }
    return icon;
}

} // namespace

QIcon appIcon(bool connected)
{
    return drawIcon(connected ? theme::kOk : theme::kAccent);
}

QIcon trayIcon(bool connected)
{
    return drawIcon(connected ? theme::kAccent : theme::kMuted);
}

} // namespace ghostlink
