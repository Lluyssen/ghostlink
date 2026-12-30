#include "MainWindow.h"

#include "AppIcon.h"
#include "app/Autostart.h"
#include "CredentialsDialog.h"
#include "Html.h"
#include "LocationList.h"
#include "SettingsDialog.h"
#include "StatusCard.h"
#include "TrayController.h"
#include "core/Countries.h"
#include "services/CgCatalog.h"
#include "services/NmController.h"
#include "services/PublicIpService.h"

#include <QApplication>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QStandardPaths>
#include <QTimer>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>

namespace ghostlink {

using State = ConnectionManager::State;
using ui::makeLabel;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_prefs(m_settings.preferences())
    , m_nm(new NmController(this))
    , m_catalog(new CgCatalog(this))
    , m_ip(new PublicIpService(this))
    , m_conn(new ConnectionManager(m_nm, m_catalog, &m_settings, this))
{
    setWindowTitle(QStringLiteral("GhostLink"));
    setWindowIcon(appIcon());
    resize(430, 780);
    setMinimumSize(380, 640);

    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(20, 16, 20, 16);
    root->setSpacing(16);

    m_card = new StatusCard(central);
    m_list = new LocationList(m_catalog, central);
    m_list->setFavorites(m_settings.favorites());
    auto *footer = makeLabel(tr("Client non officiel · non affilié à CyberGhost"), "hint", central);
    footer->setAlignment(Qt::AlignCenter);

    root->addWidget(buildHeader());
    root->addWidget(m_card);
    root->addWidget(m_list, 1);
    root->addWidget(footer);
    setCentralWidget(central);

    m_tray = new TrayController(this);
    m_tray->setNotificationsEnabled(m_prefs.notifications);

    wire();
    refreshStatus();

    if (!m_nm->nmcliAvailable()) {
        showError(tr("nmcli introuvable : installez NetworkManager et network-manager-openvpn."));
        m_card->setPowerEnabled(false);
        return;
    }
    m_conn->start();
    m_ip->refresh();
}

QWidget *MainWindow::buildHeader()
{
    auto *header = new QWidget(this);
    auto *lay = new QHBoxLayout(header);
    lay->setContentsMargins(0, 0, 0, 0);

    auto *logo = new QLabel(header);
    logo->setPixmap(appIcon().pixmap(24, 24));
    auto *name = makeLabel(QStringLiteral("GhostLink"), "brand", header);

    auto *menuBtn = new QToolButton(header);
    menuBtn->setObjectName(QStringLiteral("iconButton"));
    menuBtn->setText(QStringLiteral("⋮"));
    menuBtn->setToolTip(tr("Menu"));
    menuBtn->setPopupMode(QToolButton::InstantPopup);
    auto *menu = new QMenu(menuBtn);
    menu->addAction(tr("Importer un profil CyberGhost…"), this, &MainWindow::importProfile);
    menu->addAction(tr("Identifiants VPN…"), this, [this] { editCredentials(m_conn->profileUuids()); });
    menu->addAction(tr("Paramètres…"), this, &MainWindow::openSettings);
    menu->addSeparator();
    menu->addAction(tr("Obtenir un profil (espace CyberGhost)"), this, [] {
        QDesktopServices::openUrl(QUrl(QStringLiteral("https://my.cyberghostvpn.com/")));
    });
    menu->addAction(tr("À propos"), this, &MainWindow::showAbout);
    menu->addSeparator();
    menu->addAction(tr("Quitter"), this, &MainWindow::quitApp);
    menuBtn->setMenu(menu);

    lay->addWidget(logo);
    lay->addSpacing(8);
    lay->addWidget(name);
    lay->addStretch();
    lay->addWidget(menuBtn);
    return header;
}

void MainWindow::wire()
{
    connect(m_card, &StatusCard::powerClicked, this, &MainWindow::togglePower);

    connect(m_list, &LocationList::connectRequested, this, &MainWindow::connectTo);
    connect(m_list, &LocationList::disconnectRequested, this, [this] { m_conn->disconnect(); });
    connect(m_list, &LocationList::importRequested, this, &MainWindow::importProfile);
    connect(m_list, &LocationList::selectionChanged, this, &MainWindow::refreshStatus);
    connect(m_list, &LocationList::favoritesChanged, this,
            [this](const QStringList &keys) { m_settings.setFavorites(keys); });

    connect(m_conn, &ConnectionManager::stateChanged, this, &MainWindow::onStateChanged);
    connect(m_conn, &ConnectionManager::profilesChanged, this, &MainWindow::refreshStatus);
    connect(m_conn, &ConnectionManager::errorOccurred, this, &MainWindow::showError);
    connect(m_conn, &ConnectionManager::credentialsRequired, this, [this](const Target &t) {
        showNormal();
        raise();
        activateWindow();
        m_card->showError(NmController::missingSecretsMessage());
        editCredentials(m_conn->profileUuids(), [this, t] {
            m_card->clearError();
            m_conn->connectTo(t);
        });
    });
    connect(m_conn, &ConnectionManager::profilesLoadedFirstTime, this, [this] {
        if (m_autoConnectDone || !m_prefs.connectOnStart || !m_conn->hasProfile())
            return;
        m_autoConnectDone = true;
        QTimer::singleShot(800, this, [this] {
            if (m_conn->state() == State::Disconnected)
                connectTo(defaultTarget());
        });
    });

    connect(m_ip, &PublicIpService::resolved, this,
            [this](const QString &ip, const QString &city, const QString &cc) {
                const QString place = city.isEmpty() ? countryName(cc) : city;
                m_card->setPublicIp(ip, place.isEmpty() ? QString()
                                    : ui::flagHtml(cc) + QLatin1Char(' ') + place.toHtmlEscaped());
            });
    connect(m_ip, &PublicIpService::failed, m_card, &StatusCard::setPublicIpUnavailable);

    connect(m_tray, &TrayController::toggleRequested, this, &MainWindow::togglePower);
    connect(m_tray, &TrayController::quitRequested, this, &MainWindow::quitApp);
    connect(m_tray, &TrayController::unavailable, this, [this] {
        if (!isVisible())
            show(); // started hidden but there is no tray to reach it from
    });
}

// ---------------------------------------------------------------- state

void MainWindow::onStateChanged(State state)
{
    refreshStatus();
    m_tray->setState(state);
    switch (state) {
    case State::Connected:
        m_card->clearError();
        m_card->setPublicIpPending();
        m_ip->refresh(1500); // let routes and DNS settle first
        m_tray->notify(tr("VPN connecté"), ui::locationHtml(m_conn->currentTarget(), false));
        break;
    case State::Disconnected:
        m_card->setPublicIpPending();
        m_ip->refresh(1500);
        m_tray->notify(tr("VPN déconnecté"), tr("Votre trafic n'est plus protégé."));
        break;
    case State::Connecting:
        m_card->setPublicIpPending();
        break;
    }
}

void MainWindow::refreshStatus()
{
    const State state = m_conn->state();
    m_list->setHasProfile(m_conn->hasProfile());
    m_list->setActive(m_conn->currentTarget(), state);
    m_card->setState(state, ui::locationHtml(m_conn->currentTarget()), m_conn->activeHost());
    if (state == State::Disconnected)
        m_card->setIdleText(m_conn->hasProfile()
                                ? tr("Prêt : %1").arg(ui::locationHtml(defaultTarget()))
                                : tr("Importez un profil pour commencer"));
}

Target MainWindow::defaultTarget() const
{
    const Target selected = m_list->selectedTarget();
    if (selected.isValid())
        return selected;
    const Target last = m_settings.lastTarget();
    if (last.isValid())
        return last;
    for (const QString &f : m_list->favorites())
        if (Target::fromKey(f).isValid())
            return Target::fromKey(f);
    if (m_conn->currentTarget().isValid())
        return m_conn->currentTarget();
    return Target{QStringLiteral("FR"), QString()};
}

void MainWindow::togglePower()
{
    if (m_conn->state() != State::Disconnected)
        m_conn->disconnect();
    else if (!m_conn->hasProfile())
        importProfile();
    else
        connectTo(defaultTarget());
}

void MainWindow::connectTo(const Target &t)
{
    if (!m_conn->hasProfile()) {
        importProfile();
        return;
    }
    m_card->clearError();
    m_conn->connectTo(t);
}

// ---------------------------------------------------------------- menu actions

void MainWindow::importProfile()
{
    const QString start = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    const QString path = QFileDialog::getOpenFileName(this, tr("Importer un profil CyberGhost"), start,
                                                      tr("Profils OpenVPN (*.zip *.ovpn *.conf)"));
    if (path.isEmpty())
        return;

    m_nm->importProfile(path, m_prefs.ipv6Protection, [this](bool ok, const QString &msg) {
        if (!ok) {
            QMessageBox::warning(this, tr("Import impossible"), msg);
            return;
        }
        const QString uuid = msg;
        m_settings.setBaseUuid(uuid);
        m_tray->notify(tr("Profil importé"), tr("Saisissez maintenant vos identifiants VPN."));
        m_conn->refreshProfiles();
        editCredentials({uuid});
    });
}

void MainWindow::editCredentials(const QStringList &uuids, std::function<void()> onSaved)
{
    if (uuids.isEmpty()) {
        QMessageBox::information(this, tr("Identifiants"), tr("Importez d'abord un profil CyberGhost."));
        return;
    }
    CredentialsDialog dlg(m_settings.vpnUser(), this);
    if (dlg.exec() != QDialog::Accepted || dlg.user().isEmpty())
        return;
    if (dlg.user().contains(QLatin1Char('@'))) {
        const auto answer = QMessageBox::question(
            this, tr("Identifiant inhabituel"),
            tr("Cet identifiant ressemble à une adresse e-mail. CyberGhost attend ici le nom "
               "d'utilisateur généré pour l'appareil, pas l'e-mail du compte.\n\nContinuer quand même ?"));
        if (answer != QMessageBox::Yes)
            return;
    }
    m_settings.setVpnUser(dlg.user());
    m_nm->setCredentials(uuids, dlg.user(), dlg.password(), [this, onSaved](bool ok, const QString &msg) {
        if (!ok) {
            showError(msg);
            return;
        }
        if (onSaved)
            onSaved();
        else
            m_tray->notify(tr("Identifiants enregistrés"), tr("Vous pouvez vous connecter."));
    });
}

void MainWindow::openSettings()
{
    m_prefs.startAtLogin = autostart::isEnabled();
    SettingsDialog dlg(m_prefs, m_tray->isAvailable(), this);
    if (dlg.exec() != QDialog::Accepted)
        return;
    const Preferences p = dlg.settings();
    const bool ipv6Changed = p.ipv6Protection != m_prefs.ipv6Protection;
    m_prefs = p;
    m_settings.setPreferences(p);
    m_tray->setNotificationsEnabled(p.notifications);
    if (!autostart::setEnabled(p.startAtLogin))
        showError(tr("Impossible d'écrire %1").arg(autostart::entryPath()));
    if (!ipv6Changed || !m_conn->hasProfile())
        return;
    m_nm->setIpv6Protection(m_conn->profileUuids(), p.ipv6Protection, [this](bool ok, const QString &msg) {
        if (!ok)
            showError(msg);
        else if (m_conn->state() != State::Disconnected)
            m_tray->notify(tr("Paramètres"), tr("Reconnectez-vous pour appliquer la protection IPv6."));
    });
}

void MainWindow::showAbout()
{
    QMessageBox::about(this, tr("À propos de GhostLink"),
                       tr("<h3>GhostLink %1</h3>"
                          "<p>Interface graphique pour vos profils OpenVPN CyberGhost sous Linux, "
                          "basée sur NetworkManager.</p>"
                          "<p>Client non officiel, non affilié à CyberGhost.</p>")
                           .arg(QApplication::applicationVersion()));
}

void MainWindow::showError(const QString &message)
{
    m_card->showError(message);
    m_tray->notify(QStringLiteral("GhostLink"), message);
}

void MainWindow::openCities(const QString &countryCode)
{
    m_list->showCities(countryCode);
}

// ---------------------------------------------------------------- window

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (!m_quitting && m_tray->isAvailable() && m_prefs.closeToTray) {
        hide();
        event->ignore();
        if (!m_trayHintShown) {
            m_trayHintShown = true;
            m_tray->notify(tr("GhostLink reste actif"), tr("L'application continue dans la barre système."));
        }
        return;
    }
    event->accept();
    quitApp();
}

// Quitting also brings the VPN down: the tunnel belongs to NetworkManager and
// would otherwise stay up with no window or tray icon left to stop it.
void MainWindow::quitApp()
{
    if (m_quitting)
        return;
    m_quitting = true;
    hide();
    if (m_conn->state() == ConnectionManager::State::Disconnected) {
        qApp->quit();
        return;
    }
    // Leave anyway if NetworkManager does not answer in time.
    QTimer::singleShot(10000, qApp, &QCoreApplication::quit);
    m_conn->disconnect([] { qApp->quit(); });
}

} // namespace ghostlink
