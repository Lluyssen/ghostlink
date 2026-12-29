#pragma once

#include "app/ConnectionManager.h"

#include <QObject>

class QAction;
class QSystemTrayIcon;
class QWidget;

namespace ghostlink {

// System tray icon with a small menu and desktop notifications.
// Does nothing when the desktop has no tray.
class TrayController : public QObject
{
    Q_OBJECT
public:
    explicit TrayController(QWidget *window);

    bool isAvailable() const { return m_tray != nullptr; }
    void setState(ConnectionManager::State state);
    void notify(const QString &title, const QString &body);
    void setNotificationsEnabled(bool on) { m_notify = on; }

signals:
    void toggleRequested();
    void quitRequested();

private:
    void showWindow();

    QWidget *m_window;
    QSystemTrayIcon *m_tray = nullptr;
    QAction *m_toggle = nullptr;
    bool m_notify = true;
    bool m_connected = false;
};

} // namespace ghostlink
