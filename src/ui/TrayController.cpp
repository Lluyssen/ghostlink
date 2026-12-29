#include "TrayController.h"

#include "AppIcon.h"

#include <QMenu>
#include <QSystemTrayIcon>
#include <QWidget>

namespace ghostlink {

namespace {
constexpr int kRetryMs = 2000;
constexpr int kMaxAttempts = 30; // about one minute
} // namespace

TrayController::TrayController(QWidget *window)
    : QObject(window)
    , m_window(window)
{
    m_retry.setInterval(kRetryMs);
    connect(&m_retry, &QTimer::timeout, this, &TrayController::tryCreate);
    tryCreate();
}

void TrayController::tryCreate()
{
    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        m_retry.stop();
        create();
        return;
    }
    if (++m_attempts >= kMaxAttempts) {
        m_retry.stop();
        emit unavailable();
        return;
    }
    if (!m_retry.isActive())
        m_retry.start();
}

void TrayController::create()
{
    m_tray = new QSystemTrayIcon(this);
    auto *menu = new QMenu(m_window);
    menu->addAction(tr("Afficher GhostLink"), this, &TrayController::showWindow);
    m_toggle = menu->addAction(QString(), this, &TrayController::toggleRequested);
    menu->addSeparator();
    menu->addAction(tr("Quitter"), this, &TrayController::quitRequested);
    m_tray->setContextMenu(menu);
    connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason r) {
        if (r != QSystemTrayIcon::Trigger)
            return;
        if (m_window->isVisible() && !m_window->isMinimized())
            m_window->hide();
        else
            showWindow();
    });
    applyState();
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
    m_state = state;
    applyState();
}

void TrayController::applyState()
{
    if (!m_tray)
        return;
    using State = ConnectionManager::State;
    m_tray->setIcon(trayIcon(m_state == State::Connected));
    m_tray->setToolTip(m_state == State::Connected    ? tr("GhostLink — protégé")
                       : m_state == State::Connecting ? tr("GhostLink — connexion…")
                                                      : tr("GhostLink — non protégé"));
    m_toggle->setText(m_state == State::Disconnected ? tr("Se connecter") : tr("Se déconnecter"));
}

void TrayController::notify(const QString &title, const QString &body)
{
    if (m_tray && m_notify)
        m_tray->showMessage(title, body, appIcon(m_state == ConnectionManager::State::Connected), 4000);
}

} // namespace ghostlink
