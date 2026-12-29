#pragma once

#include <QString>

// Start GhostLink in the system tray when the user logs in, through an
// XDG autostart entry (~/.config/autostart/io.github.lluyssen.GhostLink.desktop).
namespace ghostlink::autostart {

QString entryPath();
bool isEnabled();
// Writes or removes the entry. Returns false when the file cannot be written.
bool setEnabled(bool enabled);

} // namespace ghostlink::autostart
