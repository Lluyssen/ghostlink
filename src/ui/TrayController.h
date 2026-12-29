#pragma once

#include "app/ConnectionManager.h"

#include <QObject>
#include <QTimer>

class QAction;
class QSystemTrayIcon;
class QWidget;

namespace ghostlink {

// System tray icon with a small menu and desktop notifications.
// At login the panel may not be ready yet, so it keeps checking for a while;
// `unavailable()` is emitted if no tray ever shows up.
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
    void unavailable();

private:
    void tryCreate();
    void create();
    void applyState();
    void showWindow();

    QWidget *m_window;
    QSystemTrayIcon *m_tray = nullptr;
    QAction *m_toggle = nullptr;
    QTimer m_retry;
    int m_attempts = 0;
    ConnectionManager::State m_state = ConnectionManager::State::Disconnected;
    bool m_notify = true;
};

} // namespace ghostlink
