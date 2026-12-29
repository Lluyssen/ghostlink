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

QLabel#brand { font-size: 15pt; font-weight: 800; letter-spacing: 0.5px; }
QLabel#title { font-size: 14pt; font-weight: 700; }
QLabel#section { font-size: 12.5pt; font-weight: 700; }
QLabel#status { font-size: 18pt; font-weight: 800; letter-spacing: 0.3px; }
QLabel#muted, QLabel#hint { color: #94a3b8; }
QLabel#hint { font-size: 9pt; }
QLabel#pill {
    background: #16213a; border: 1px solid #22314f; border-radius: 13px;
    padding: 4px 14px; color: #cbd5e1;
}
QLabel#caption { color: #64748b; font-size: 7.5pt; font-weight: 700; letter-spacing: 1px; }
QLabel#value { font-size: 10pt; font-weight: 600; color: #e2e8f0; }
QLabel#error {
    background: rgba(244, 63, 94, 0.12); border: 1px solid rgba(244, 63, 94, 0.35);
    border-radius: 9px; padding: 7px 10px; color: #fda4af;
}
QLabel#rowTitle { font-weight: 600; font-size: 10.5pt; }
QLabel#rowSub { color: #8494ab; font-size: 9pt; }
QLabel#badge {
    color: #10b981; font-weight: 700; font-size: 8.5pt;
    background: rgba(16, 185, 129, 0.12); border-radius: 9px; padding: 2px 8px;
}

QFrame#card {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #131d33, stop:1 #0f1729);
    border: 1px solid #1e2a44; border-radius: 18px;
}
QFrame#tile { background: #0d1526; border: 1px solid #1a2640; border-radius: 11px; }

QLineEdit {
    background: #111a2e; border: 1px solid #1e2a44; border-radius: 11px;
    padding: 8px 12px; selection-background-color: #2dd4bf; selection-color: #0b1220;
}
QLineEdit:focus { border-color: #2dd4bf; background: #121d33; }

QPushButton {
    background: #1b2742; border: 1px solid #263656; border-radius: 10px;
    padding: 8px 16px; font-weight: 600;
}
QPushButton:hover { background: #22314f; }
QPushButton:pressed { background: #16213a; }
QPushButton#primary { background: #2dd4bf; color: #062a26; border: none; }
QPushButton#primary:hover { background: #5eead4; }
QPushButton#segment {
    background: transparent; border: 1px solid #1e2a44; border-radius: 13px;
    padding: 4px 12px; font-size: 9pt; color: #94a3b8;
}
QPushButton#segment:hover { color: #e2e8f0; border-color: #2c3d60; }
QPushButton#segment:checked { background: #133a3a; border-color: #2dd4bf; color: #5eead4; }

QToolButton { background: transparent; border: none; border-radius: 8px; padding: 6px; }
QToolButton:hover { background: #1b2742; }
QToolButton#iconButton { font-size: 16pt; font-weight: 700; padding: 0 10px; color: #cbd5e1; }
QToolButton#star { font-size: 13pt; color: #2c3a52; }
QToolButton#star:hover { color: #64748b; }
QToolButton#star:checked { color: #fbbf24; }
QToolButton#chevron { font-size: 16pt; color: #64748b; padding: 0 8px; }
QToolButton#chevron:hover { color: #2dd4bf; }
QToolButton::menu-indicator { image: none; }

QListWidget { background: transparent; border: none; outline: none; }
QListWidget::item { border-radius: 12px; margin: 1px 0; border: 1px solid transparent; }
QListWidget::item:hover { background: #101a2d; }
QListWidget::item:selected { background: #10263a; border: 1px solid #1d4b57; }

QScrollBar:vertical { background: transparent; width: 8px; margin: 2px 0; }
QScrollBar::handle:vertical { background: #22314f; border-radius: 4px; min-height: 28px; }
QScrollBar::handle:vertical:hover { background: #2c3d60; }
QScrollBar::add-line, QScrollBar::sub-line { height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

QMenu { background: #111a2e; border: 1px solid #22314f; border-radius: 10px; padding: 6px; }
QMenu::item { padding: 7px 20px; border-radius: 6px; }
QMenu::item:selected { background: #1b2742; }
QMenu::separator { height: 1px; background: #22314f; margin: 5px 8px; }

QCheckBox { spacing: 10px; background: transparent; }
QCheckBox::indicator { width: 18px; height: 18px; border-radius: 5px; border: 1px solid #334766; background: #111a2e; }
QCheckBox::indicator:checked { background: #2dd4bf; border-color: #2dd4bf; }
QDialog { background: #0b1220; }
QToolTip { background: #111a2e; color: #e2e8f0; border: 1px solid #22314f; padding: 4px; }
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
