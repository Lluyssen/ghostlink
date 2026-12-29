#pragma once

#include <QIcon>

namespace ghostlink {

// Application / tray icon drawn at run time (no image plugin needed).
// `connected` switches the accent to green for the tray.
QIcon appIcon(bool connected = false);

// Tray icon: teal while the VPN is up, grey otherwise.
QIcon trayIcon(bool connected);

} // namespace ghostlink
