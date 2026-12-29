#include "Theme.h"

#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

namespace ghostlink::theme {

QString styleSheet()
{
    return QStringLiteral(R"(
QWidget { background: #0b1220; color: #e2e8f0; font-size: 10.5pt; }
QLabel { background: transparent; }
QLabel#title { font-size: 15pt; font-weight: 700; letter-spacing: 1px; }
QLabel#title[accent="true"] { color: #2dd4bf; }
QLabel#status { font-size: 17pt; font-weight: 700; }
QLabel#muted, QLabel#hint { color: #94a3b8; }
QLabel#timer { font-family: monospace; font-size: 12pt; color: #cbd5e1; }
QFrame#card { background: #111a2e; border: 1px solid #1e2a44; border-radius: 14px; }
QLineEdit {
    background: #111a2e; border: 1px solid #22314f; border-radius: 10px;
    padding: 8px 12px; selection-background-color: #2dd4bf; selection-color: #0b1220;
}
QLineEdit:focus { border-color: #2dd4bf; }
QPushButton {
    background: #1b2742; border: 1px solid #263656; border-radius: 10px;
    padding: 8px 16px; font-weight: 600;
}
QPushButton:hover { background: #22314f; }
QPushButton:pressed { background: #16213a; }
QPushButton#primary { background: #2dd4bf; color: #062a26; border: none; }
QPushButton#primary:hover { background: #5eead4; }
QPushButton#danger { color: #f43f5e; }
QToolButton { background: transparent; border: none; border-radius: 8px; padding: 6px; }
QToolButton:hover { background: #1b2742; }
QToolButton#star { font-size: 14pt; color: #475569; }
QToolButton#star:checked { color: #fbbf24; }
QToolButton::menu-indicator { image: none; }
QListWidget { background: transparent; border: none; outline: none; }
QListWidget::item { border-radius: 10px; margin: 2px 0; }
QListWidget::item:hover { background: #111a2e; }
QListWidget::item:selected { background: #15314a; }
QScrollBar:vertical { background: transparent; width: 8px; margin: 0; }
QScrollBar::handle:vertical { background: #22314f; border-radius: 4px; min-height: 24px; }
QScrollBar::add-line, QScrollBar::sub-line { height: 0; }
QMenu { background: #111a2e; border: 1px solid #22314f; padding: 6px; }
QMenu::item { padding: 6px 18px; border-radius: 6px; }
QMenu::item:selected { background: #1b2742; }
QMenu::separator { height: 1px; background: #22314f; margin: 4px 8px; }
QCheckBox { spacing: 10px; background: transparent; }
QCheckBox::indicator { width: 18px; height: 18px; border-radius: 5px; border: 1px solid #334766; background: #111a2e; }
QCheckBox::indicator:checked { background: #2dd4bf; border-color: #2dd4bf; }
QDialog { background: #0b1220; }
QToolTip { background: #111a2e; color: #e2e8f0; border: 1px solid #22314f; }
)");
}

QIcon appIcon(bool connected)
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
        QLinearGradient g(0, 0, s, s);
        g.setColorAt(0, QColor(0x1b, 0x27, 0x42));
        g.setColorAt(1, kBackground);
        p.setBrush(g);
        p.setPen(QPen(connected ? kOk : kAccent, qMax(1.0, s * 0.05)));
        p.drawPath(shield);

        // Two interlocked links
        QPen link(connected ? kOk : kAccent, qMax(1.2, s * 0.075), Qt::SolidLine, Qt::RoundCap);
        p.setPen(link);
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(QRectF(s * 0.27, s * 0.36, s * 0.28, s * 0.20), s * 0.10, s * 0.10);
        p.drawRoundedRect(QRectF(s * 0.45, s * 0.46, s * 0.28, s * 0.20), s * 0.10, s * 0.10);
        p.end();
        icon.addPixmap(pm);
    }
    return icon;
}

} // namespace ghostlink::theme
