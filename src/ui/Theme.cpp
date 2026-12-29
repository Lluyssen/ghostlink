#include "Theme.h"


namespace ghostlink::theme {

QString styleSheet()
{
    return QStringLiteral(R"(
QWidget { background: #141415; color: #ededed; font-family: "Ubuntu Sans"; font-size: 14px; }
QLabel { background: transparent; }

QLabel#brand { font-size: 17px; font-weight: 600; }
QLabel#title { font-size: 20px; font-weight: 500; }
QLabel#section { font-size: 15px; font-weight: 500; }
QLabel#status { font-size: 24px; font-weight: 500; }
QLabel#status[tone="danger"] { color: #e5484d; }
QLabel#status[tone="busy"] { color: #a1a1a6; }
QLabel#status[tone="ok"] { color: #2dd4bf; }
QLabel#muted { color: #a1a1a6; }
QLabel#hint { color: #85858b; font-size: 12px; }
QLabel#pill { color: #a1a1a6; font-size: 14px; padding: 0; }
QLabel#caption { color: #85858b; font-size: 12px; }
QLabel#value { font-size: 14px; color: #ededed; }
QLabel#error {
    background: rgba(229, 72, 77, 0.10); border: 1px solid rgba(229, 72, 77, 0.24);
    border-radius: 8px; padding: 8px 12px; color: #f0a0a3;
}
QLabel#rowTitle { font-size: 14px; font-weight: 500; }
QLabel#rowSub { color: #85858b; font-size: 12px; }
QLabel#badge { color: #2dd4bf; font-size: 12px; padding: 0 4px; }
QLabel#flag { font-family: "Noto Color Emoji"; font-size: 18px; }
QLabel#flagSmall { font-family: "Noto Color Emoji"; font-size: 14px; }
QLabel#figure { font-family: "Ubuntu Mono"; font-size: 15px; color: #ededed; }
QLabel#code {
    font-family: "Ubuntu Mono"; font-size: 12px; color: #85858b;
    border: 1px solid rgba(237, 237, 237, 0.10); border-radius: 4px; padding: 0 4px;
}

QFrame#card { background: #19191b; border: 1px solid rgba(237, 237, 237, 0.08); border-radius: 16px; }
QFrame#tile { background: #141415; border: 1px solid rgba(237, 237, 237, 0.06); border-radius: 8px; }

QLineEdit {
    background: #19191b; border: 1px solid rgba(237, 237, 237, 0.08); border-radius: 8px;
    padding: 0 12px; min-height: 36px; color: #ededed; selection-background-color: #2dd4bf;
    selection-color: #0f0f10;
}
QLineEdit:focus { border-color: rgba(45, 212, 191, 0.60); }

QPushButton {
    background: #232325; border: 1px solid rgba(237, 237, 237, 0.08); border-radius: 8px;
    padding: 0 16px; min-height: 36px; color: #ededed;
}
QPushButton:hover { background: #2a2a2d; }
QPushButton:pressed { background: #1f1f21; }
QPushButton:focus { border-color: rgba(45, 212, 191, 0.60); }
QPushButton#primary { background: #ededed; color: #0f0f10; border: none; font-weight: 500; }
QPushButton#primary:hover { background: #ffffff; }
QPushButton#segment {
    background: transparent; border: 1px solid transparent; border-radius: 6px;
    padding: 0 12px; min-height: 28px; color: #85858b; font-size: 13px;
}
QPushButton#segment:hover { color: #ededed; }
QPushButton#segment:checked { background: #232325; border-color: rgba(237, 237, 237, 0.08); color: #ededed; }

QToolButton { background: transparent; border: none; border-radius: 6px; color: #85858b; }
QToolButton:hover { background: #232325; color: #ededed; }
QToolButton::menu-indicator { image: none; width: 0; }
QToolButton#iconButton { min-width: 32px; min-height: 32px; font-size: 18px; }
QToolButton#star { min-width: 28px; min-height: 28px; font-size: 14px; color: #3a3a3e; }
QToolButton#star:hover { color: #85858b; background: transparent; }
QToolButton#star:checked { color: #ededed; }
QToolButton#chevron { min-width: 28px; min-height: 28px; font-size: 18px; color: #85858b; }
QToolButton#chevron:hover { color: #ededed; }

QListWidget { background: transparent; border: none; outline: none; }
QListWidget::item { border: 1px solid transparent; border-radius: 8px; margin: 0 0 2px 0; }
QListWidget::item:hover { background: #19191b; }
QListWidget::item:selected { background: #232325; border-color: rgba(237, 237, 237, 0.08); }

QScrollBar:vertical { background: transparent; width: 8px; margin: 2px 0; }
QScrollBar::handle:vertical { background: #2a2a2d; border-radius: 4px; min-height: 28px; }
QScrollBar::handle:vertical:hover { background: #3a3a3e; }
QScrollBar::add-line, QScrollBar::sub-line { height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

QMenu { background: #19191b; border: 1px solid rgba(237, 237, 237, 0.08); border-radius: 12px; padding: 4px; }
QMenu::item { padding: 8px 16px; border-radius: 8px; }
QMenu::item:selected { background: #232325; }
QMenu::separator { height: 1px; background: rgba(237, 237, 237, 0.08); margin: 4px 8px; }

QCheckBox { spacing: 12px; background: transparent; }
QCheckBox::indicator { width: 16px; height: 16px; border-radius: 4px; border: 1px solid #3a3a3e; background: #19191b; }
QCheckBox::indicator:checked { background: #2dd4bf; border-color: #2dd4bf; }
QDialog { background: #141415; }
QToolTip { background: #232325; color: #ededed; border: 1px solid rgba(237, 237, 237, 0.08); padding: 4px 8px; }
)");
}

} // namespace ghostlink::theme
