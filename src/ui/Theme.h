#pragma once

#include <QColor>
#include <QString>

// GhostLink palette: graphite neutrals, one teal accent.
// The colour lives in the connection button; everything else stays quiet.
namespace ghostlink::theme {

inline const QColor kDeep{0x0f, 0x0f, 0x10};       // deepest surface
inline const QColor kBackground{0x14, 0x14, 0x15}; // page
inline const QColor kCard{0x19, 0x19, 0x1b};       // card
inline const QColor kCardHigh{0x23, 0x23, 0x25};   // raised: input, active row
inline const QColor kText{0xed, 0xed, 0xed};       // primary text
inline const QColor kSecondary{0xa1, 0xa1, 0xa6};  // secondary text
inline const QColor kMuted{0x85, 0x85, 0x8b};      // meta, icons
inline const QColor kAccent{0x2d, 0xd4, 0xbf};     // the one accent
inline const QColor kIdle{0x85, 0x85, 0x8b};
inline const QColor kBusy{0xe5, 0xa4, 0x43};
inline const QColor kOk = kAccent;
inline const QColor kPositive{0x4c, 0xc3, 0x8a};
inline const QColor kDanger{0xe5, 0x48, 0x4d};

// Fonts: one interface family, a mono partner for figures and country codes.
inline const char *const kFont = "Ubuntu Sans";
inline const char *const kMono = "Ubuntu Mono";

QString styleSheet();

} // namespace ghostlink::theme
