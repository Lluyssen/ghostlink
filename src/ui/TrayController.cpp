#include "TrayController.h"

#include "AppIcon.h"

#include <QMenu>
#include <QSystemTrayIcon>
#include <QWidget>

namespace ghostlink {

TrayController::TrayController(QWidget *window)
    : QObject(window)
    , m_window(window)
{
    if (!QSystemTrayIcon::isSystemTrayAvailable())
        return;
    m_tray = new QSystemTrayIcon(appIcon(), this);
    auto *menu = new QMenu(window);
    menu->addAction(tr("Afficher GhostLink"), this, &TrayController::showWindow);
    m_toggle = menu->addAction(tr("Se connecter"), this, &TrayController::toggleRequested);
    menu->addSeparator();
    menu->addAction(tr("Quitter"), this, &TrayController::quitRequested);
    m_tray->setContextMenu(menu);
    m_tray->setToolTip(tr("GhostLink — non protégé"));
    connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason r) {
        if (r != QSystemTrayIcon::Trigger)
            return;
        if (m_window->isVisible() && !m_window->isMinimized())
            m_window->hide();
        else
            showWindow();
    });
    m_tray->show();
}

void TrayController::showWindow()
{
    m_window->showNormal();
    m_window->raise();
    m_window->activateWindow();
}

void TrayController::setState(ConnectionManager::State state)
{
    using State = ConnectionManager::State;
    m_connected = state == State::Connected;
    if (!m_tray)
        return;
    m_tray->setIcon(appIcon(m_connected));
    m_tray->setToolTip(state == State::Connected    ? tr("GhostLink — protégé")
                       : state == State::Connecting ? tr("GhostLink — connexion…")
                                                    : tr("GhostLink — non protégé"));
    m_toggle->setText(state == State::Disconnected ? tr("Se connecter") : tr("Se déconnecter"));
}

void TrayController::notify(const QString &title, const QString &body)
{
    if (m_tray && m_notify)
        m_tray->showMessage(title, body, appIcon(m_connected), 4000);
}

} // namespace ghostlink
