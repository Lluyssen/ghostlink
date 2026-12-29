#pragma once

#include <QIcon>

namespace ghostlink {

// Application / tray icon drawn at run time (no image plugin needed).
// `connected` switches the accent to green for the tray.
QIcon appIcon(bool connected = false);

} // namespace ghostlink
