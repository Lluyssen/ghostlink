#pragma once

#include <QColor>
#include <QIcon>
#include <QString>

// GhostLink's own palette: deep navy with a teal accent.
namespace ghostlink::theme {

inline const QColor kBackground{0x0b, 0x12, 0x20};
inline const QColor kCard{0x11, 0x1a, 0x2e};
inline const QColor kCardHigh{0x1b, 0x27, 0x42};
inline const QColor kText{0xe2, 0xe8, 0xf0};
inline const QColor kMuted{0x94, 0xa3, 0xb8};
inline const QColor kAccent{0x2d, 0xd4, 0xbf};
inline const QColor kIdle{0x64, 0x74, 0x8b};
inline const QColor kBusy{0xf5, 0x9e, 0x0b};
inline const QColor kOk{0x10, 0xb9, 0x81};
inline const QColor kDanger{0xf4, 0x3f, 0x5e};

QString styleSheet();

// Application / tray icon drawn at run time (no image plugin needed).
// `connected` switches the badge colour for the tray.
QIcon appIcon(bool connected = false);

} // namespace ghostlink::theme
