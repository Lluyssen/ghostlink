#include "MainWindow.h"

#include "NmController.h"
#include "Theme.h"
#include "core/Countries.h"

#include <QApplication>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QNetworkReply>
#include <QPushButton>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>

namespace ghostlink {

namespace {

constexpr int kUuidRole = Qt::UserRole + 1;
constexpr int kSortRole = Qt::UserRole + 2;

QString displayCountry(const VpnProfile &p)
{
    return p.countryCode.isEmpty() ? p.name : countryName(p.countryCode);
}

// Flags need a colour emoji font; Qt does not always fall back to it alone.
const QString kEmojiFont = QStringLiteral("Noto Color Emoji");

QString flagHtml(const QString &cc)
{
    return QStringLiteral("<span style=\"font-family:'%1';\">%2</span>").arg(kEmojiFont, flagEmoji(cc));
}

QLabel *label(const QString &text, const char *objectName, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    l->setObjectName(QString::fromLatin1(objectName));
    return l;
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_nm(new NmController(this))
{
    setWindowTitle(QStringLiteral("GhostLink"));
    setWindowIcon(theme::appIcon());
    resize(430, 760);
    setMinimumSize(380, 620);

    m_settings.ipv6Protection = m_store.value("ipv6Protection", true).toBool();
    m_settings.connectOnStart = m_store.value("connectOnStart", false).toBool();
    m_settings.closeToTray = m_store.value("closeToTray", true).toBool();
    m_settings.notifications = m_store.value("notifications", true).toBool();
    m_favorites = m_store.value("favorites").toStringList();

    buildUi();
    buildTray();

    connect(m_nm, &NmController::profilesChanged, this, &MainWindow::onProfiles);
    connect(m_nm, &NmController::activeChanged, this, &MainWindow::onActive);
    connect(&m_poll, &QTimer::timeout, m_nm, &NmController::pollActive);
    connect(&m_tick, &QTimer::timeout, this, &MainWindow::tick);
    m_poll.start(2000);
    m_tick.start(1000);

    if (!m_nm->nmcliAvailable()) {
        showError(tr("nmcli introuvable : installez NetworkManager et network-manager-openvpn."));
        m_power->setEnabled(false);
        return;
    }
    m_nm->refreshProfiles();
    fetchPublicIp();
}

// ---------------------------------------------------------------- UI build

void MainWindow::buildUi()
{
    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(18, 14, 18, 14);
    root->setSpacing(12);

    // Header: logo + name + menu
    auto *header = new QHBoxLayout;
    auto *logo = new QLabel(central);
    logo->setPixmap(theme::appIcon().pixmap(30, 30));
    auto *name = label(QStringLiteral("Ghost"), "title", central);
    auto *name2 = label(QStringLiteral("Link"), "title", central);
    name2->setProperty("accent", true);
    auto *menuBtn = new QToolButton(central);
    menuBtn->setText(QStringLiteral("☰"));
    menuBtn->setToolTip(tr("Menu"));
    menuBtn->setPopupMode(QToolButton::InstantPopup);
    auto *menu = new QMenu(menuBtn);
    menu->addAction(tr("Importer un profil CyberGhost…"), this, &MainWindow::importProfile);
    menu->addAction(tr("Identifiants VPN…"), this, [this] {
        QStringList all;
        for (const auto &p : m_profiles)
            all << p.uuid;
        editCredentials(all);
    });
    menu->addAction(tr("Paramètres…"), this, &MainWindow::openSettings);
    menu->addSeparator();
    menu->addAction(tr("Obtenir un profil (espace CyberGhost)"), this, [] {
        QDesktopServices::openUrl(QUrl(QStringLiteral("https://my.cyberghostvpn.com/")));
    });
    menu->addAction(tr("À propos"), this, &MainWindow::showAbout);
    menu->addSeparator();
    menu->addAction(tr("Quitter"), this, &MainWindow::quitApp);
    menuBtn->setMenu(menu);
    header->addWidget(logo);
    header->addSpacing(4);
    header->addWidget(name);
    header->addWidget(name2);
    header->addStretch();
    header->addWidget(menuBtn);
    root->addLayout(header);

    // Status card
    auto *card = new QFrame(central);
    card->setObjectName(QStringLiteral("card"));
    auto *cardLay = new QVBoxLayout(card);
    cardLay->setContentsMargins(16, 18, 16, 18);
    cardLay->setSpacing(6);
    m_power = new PowerButton(card);
    connect(m_power, &QAbstractButton::clicked, this, &MainWindow::togglePower);
    m_status = label(tr("Non protégé"), "status", card);
    m_server = label(QString(), "muted", card);
    m_server->setTextFormat(Qt::RichText);
    m_ip = label(tr("IP visible : …"), "muted", card);
    m_timer = label(QStringLiteral("00:00:00"), "timer", card);
    m_error = label(QString(), "hint", card);
    m_error->setStyleSheet(QStringLiteral("color:#f43f5e;"));
    m_error->setWordWrap(true);
    m_error->hide();
    for (QLabel *l : {m_status, m_server, m_ip, m_timer, m_error})
        l->setAlignment(Qt::AlignCenter);
    m_ip->setTextInteractionFlags(Qt::TextSelectableByMouse);
    cardLay->addWidget(m_power, 0, Qt::AlignHCenter);
    cardLay->addWidget(m_status);
    cardLay->addWidget(m_server);
    cardLay->addWidget(m_timer);
    cardLay->addWidget(m_ip);
    cardLay->addWidget(m_error);
    root->addWidget(card);

    // Server list
    auto *listHeader = new QHBoxLayout;
    listHeader->addWidget(label(tr("Serveurs"), "title", central));
    listHeader->addStretch();
    auto *importBtn = new QPushButton(tr("+ Importer"), central);
    importBtn->setToolTip(tr("Importer un fichier .zip ou .ovpn téléchargé sur CyberGhost"));
    connect(importBtn, &QPushButton::clicked, this, &MainWindow::importProfile);
    listHeader->addWidget(importBtn);
    root->addLayout(listHeader);

    m_search = new QLineEdit(central);
    m_search->setPlaceholderText(tr("Rechercher un pays ou un serveur"));
    m_search->setClearButtonEnabled(true);
    connect(m_search, &QLineEdit::textChanged, this, &MainWindow::applyFilter);
    root->addWidget(m_search);

    m_listStack = new QStackedWidget(central);
    m_list = new QListWidget(m_listStack);
    m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_list->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *it) {
        connectTo(it->data(kUuidRole).toString());
    });
    connect(m_list, &QListWidget::customContextMenuRequested, this, &MainWindow::showRowMenu);

    auto *empty = new QWidget(m_listStack);
    auto *emptyLay = new QVBoxLayout(empty);
    emptyLay->addStretch();
    auto *emptyText = label(tr("Aucun serveur CyberGhost.\n\nTéléchargez un profil OpenVPN "
                               "(configuration manuelle) dans votre espace CyberGhost, "
                               "puis importez le fichier .zip."), "muted", empty);
    emptyText->setWordWrap(true);
    emptyText->setAlignment(Qt::AlignCenter);
    auto *emptyBtn = new QPushButton(tr("Importer un profil"), empty);
    emptyBtn->setObjectName(QStringLiteral("primary"));
    connect(emptyBtn, &QPushButton::clicked, this, &MainWindow::importProfile);
    emptyLay->addWidget(emptyText);
    emptyLay->addSpacing(10);
    emptyLay->addWidget(emptyBtn, 0, Qt::AlignHCenter);
    emptyLay->addStretch();

    m_listStack->addWidget(m_list);
    m_listStack->addWidget(empty);
    m_listStack->setCurrentIndex(1);
    root->addWidget(m_listStack, 1);

    auto *footer = label(tr("Client non officiel · non affilié à CyberGhost"), "hint", central);
    footer->setAlignment(Qt::AlignCenter);
    root->addWidget(footer);

    setCentralWidget(central);
}

void MainWindow::buildTray()
{
    if (!QSystemTrayIcon::isSystemTrayAvailable())
        return;
    m_tray = new QSystemTrayIcon(theme::appIcon(), this);
    auto *menu = new QMenu(this);
    menu->addAction(tr("Afficher GhostLink"), this, [this] {
        showNormal();
        raise();
        activateWindow();
    });
    m_trayToggle = menu->addAction(tr("Se connecter"), this, &MainWindow::togglePower);
    menu->addSeparator();
    menu->addAction(tr("Quitter"), this, &MainWindow::quitApp);
    m_tray->setContextMenu(menu);
    m_tray->setToolTip(tr("GhostLink — non protégé"));
    connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason r) {
        if (r != QSystemTrayIcon::Trigger)
            return;
        if (isVisible() && !isMinimized()) {
            hide();
        } else {
            showNormal();
            raise();
            activateWindow();
        }
    });
    m_tray->show();
}

QWidget *MainWindow::buildRow(const VpnProfile &p)
{
    auto *w = new QWidget;
    w->setAttribute(Qt::WA_TranslucentBackground);
    auto *lay = new QHBoxLayout(w);
    lay->setContentsMargins(10, 8, 6, 8);
    lay->setSpacing(10);

    auto *flag = new QLabel(flagEmoji(p.countryCode), w);
    QFont f(kEmojiFont);
    f.setPointSize(18);
    flag->setFont(f);

    auto *texts = new QVBoxLayout;
    texts->setSpacing(0);
    auto *country = new QLabel(displayCountry(p), w);
    QFont cf = country->font();
    cf.setBold(true);
    country->setFont(cf);
    auto *host = label(p.host, "muted", w);
    texts->addWidget(country);
    texts->addWidget(host);

    auto *badge = new QLabel(w);
    badge->setObjectName(QStringLiteral("badge"));
    badge->setStyleSheet(QStringLiteral("color:#10b981; font-weight:600;"));

    auto *star = new QToolButton(w);
    star->setObjectName(QStringLiteral("star"));
    star->setCheckable(true);
    star->setChecked(m_favorites.contains(p.uuid));
    star->setText(QStringLiteral("★"));
    star->setToolTip(tr("Favori"));
    const QString uuid = p.uuid;
    connect(star, &QToolButton::clicked, this, [this, uuid] { toggleFavorite(uuid); });

    lay->addWidget(flag);
    lay->addLayout(texts, 1);
    lay->addWidget(badge);
    lay->addWidget(star);
    return w;
}

// ---------------------------------------------------------------- state

void MainWindow::onProfiles(const QList<VpnProfile> &profiles)
{
    m_profiles = profiles;
    m_profilesLoaded = true;
    rebuildList();
    m_nm->pollActive();

    if (!m_autoConnectDone) {
        m_autoConnectDone = true;
        if (m_settings.connectOnStart && m_state == UiState::Disconnected) {
            const QString target = defaultTarget();
            if (!target.isEmpty())
                QTimer::singleShot(800, this, [this, target] {
                    if (m_state == UiState::Disconnected)
                        connectTo(target);
                });
        }
    }
}

void MainWindow::onActive(const QList<ActiveConnection> &active)
{
    QString uuid, state;
    for (const auto &a : active) {
        if (a.type == QLatin1String("vpn") && profile(a.uuid)) {
            uuid = a.uuid;
            state = a.state;
            break;
        }
    }

    // A profile activated outside the app that we don't know yet.
    if (uuid.isEmpty()) {
        for (const auto &a : active)
            if (a.type == QLatin1String("vpn") && !profile(a.uuid) && m_profilesLoaded) {
                m_nm->refreshProfiles();
                break;
            }
    }

    UiState s;
    if (state == QLatin1String("activated"))
        s = UiState::Connected;
    else if (!state.isEmpty())
        s = UiState::Connecting;
    else
        s = m_pendingUuid.isEmpty() ? UiState::Disconnected : UiState::Connecting;

    if (!uuid.isEmpty())
        m_activeUuid = uuid;
    else if (m_pendingUuid.isEmpty())
        m_activeUuid.clear();
    setUiState(s);
}

void MainWindow::setUiState(UiState s)
{
    const UiState old = m_state;
    m_state = s;
    const VpnProfile *p = profile(m_activeUuid.isEmpty() ? m_pendingUuid : m_activeUuid);

    switch (s) {
    case UiState::Disconnected:
        m_power->setState(PowerButton::State::Disconnected);
        m_status->setText(tr("Non protégé"));
        m_status->setStyleSheet(QStringLiteral("color:#f43f5e;"));
        if (const VpnProfile *t = profile(defaultTarget()))
            m_server->setText(tr("Prêt : %1 %2").arg(flagHtml(t->countryCode), displayCountry(*t).toHtmlEscaped()));
        else
            m_server->setText(m_profiles.isEmpty() ? tr("Importez un profil pour commencer")
                                                   : QString());
        m_timer->hide();
        m_since.invalidate();
        break;
    case UiState::Connecting:
        m_power->setState(PowerButton::State::Connecting);
        m_status->setText(tr("Connexion…"));
        m_status->setStyleSheet(QStringLiteral("color:#f59e0b;"));
        if (p)
            m_server->setText(QStringLiteral("%1 %2 · %3").arg(flagHtml(p->countryCode),
                                                               displayCountry(*p).toHtmlEscaped(), p->host));
        m_timer->hide();
        break;
    case UiState::Connected:
        m_power->setState(PowerButton::State::Connected);
        m_status->setText(tr("Protégé"));
        m_status->setStyleSheet(QStringLiteral("color:#10b981;"));
        if (p)
            m_server->setText(QStringLiteral("%1 %2 · %3").arg(flagHtml(p->countryCode),
                                                               displayCountry(*p).toHtmlEscaped(), p->host));
        if (!m_since.isValid())
            m_since.start();
        m_timer->show();
        tick();
        break;
    }

    if (old != s) {
        if (s == UiState::Connected) {
            m_error->hide();
            m_pendingUuid.clear();
            m_store.setValue("lastUuid", m_activeUuid);
            fetchPublicIp();
            if (p)
                notify(tr("VPN connecté"), tr("%1 · %2").arg(displayCountry(*p), p->host));
        } else if (s == UiState::Disconnected) {
            fetchPublicIp();
            if (old == UiState::Connected)
                notify(tr("VPN déconnecté"), tr("Votre trafic n'est plus protégé."));
        } else {
            m_ip->setText(tr("IP visible : …"));
        }
    }

    if (m_tray) {
        m_tray->setIcon(theme::appIcon(s == UiState::Connected));
        m_tray->setToolTip(s == UiState::Connected ? tr("GhostLink — protégé")
                           : s == UiState::Connecting ? tr("GhostLink — connexion…")
                                                      : tr("GhostLink — non protégé"));
        m_trayToggle->setText(s == UiState::Disconnected ? tr("Se connecter") : tr("Se déconnecter"));
    }
    refreshRowBadges();
}

void MainWindow::rebuildList()
{
    const QString selected = m_list->currentItem()
        ? m_list->currentItem()->data(kUuidRole).toString() : QString();
    m_list->clear();

    QList<VpnProfile> sorted = m_profiles;
    std::sort(sorted.begin(), sorted.end(), [this](const VpnProfile &a, const VpnProfile &b) {
        const bool fa = m_favorites.contains(a.uuid), fb = m_favorites.contains(b.uuid);
        if (fa != fb)
            return fa;
        const int c = QString::localeAwareCompare(displayCountry(a), displayCountry(b));
        return c != 0 ? c < 0 : a.host < b.host;
    });

    for (const auto &p : sorted) {
        auto *item = new QListWidgetItem(m_list);
        item->setData(kUuidRole, p.uuid);
        item->setData(kSortRole, QStringLiteral("%1 %2 %3 %4")
                                     .arg(displayCountry(p), p.countryCode, p.host, p.name).toLower());
        QWidget *row = buildRow(p);
        item->setSizeHint(row->sizeHint());
        m_list->setItemWidget(item, row);
        if (p.uuid == selected)
            m_list->setCurrentItem(item);
    }
    m_listStack->setCurrentIndex(m_profiles.isEmpty() ? 1 : 0);
    applyFilter();
    refreshRowBadges();
    setUiState(m_state);
}

void MainWindow::refreshRowBadges()
{
    for (int i = 0; i < m_list->count(); ++i) {
        QListWidgetItem *it = m_list->item(i);
        QWidget *row = m_list->itemWidget(it);
        if (!row)
            continue;
        auto *badge = row->findChild<QLabel *>(QStringLiteral("badge"));
        if (!badge)
            continue;
        const QString uuid = it->data(kUuidRole).toString();
        if (uuid == m_activeUuid && m_state == UiState::Connected)
            badge->setText(tr("● Connecté"));
        else if ((uuid == m_activeUuid || uuid == m_pendingUuid) && m_state == UiState::Connecting)
            badge->setText(tr("…"));
        else
            badge->clear();
    }
}

void MainWindow::applyFilter()
{
    const QString q = m_search->text().trimmed().toLower();
    for (int i = 0; i < m_list->count(); ++i) {
        QListWidgetItem *it = m_list->item(i);
        it->setHidden(!q.isEmpty() && !it->data(kSortRole).toString().contains(q));
    }
}

const VpnProfile *MainWindow::profile(const QString &uuid) const
{
    if (uuid.isEmpty())
        return nullptr;
    for (const auto &p : m_profiles)
        if (p.uuid == uuid)
            return &p;
    return nullptr;
}

QString MainWindow::defaultTarget() const
{
    if (m_list->currentItem())
        return m_list->currentItem()->data(kUuidRole).toString();
    const QString last = m_store.value("lastUuid").toString();
    if (profile(last))
        return last;
    for (const QString &f : m_favorites)
        if (profile(f))
            return f;
    return m_profiles.isEmpty() ? QString() : m_profiles.first().uuid;
}

// ---------------------------------------------------------------- actions

void MainWindow::togglePower()
{
    if (m_state != UiState::Disconnected) {
        disconnectActive();
        return;
    }
    const QString target = defaultTarget();
    if (target.isEmpty()) {
        importProfile();
        return;
    }
    connectTo(target);
}

void MainWindow::connectTo(const QString &uuid)
{
    if (!profile(uuid))
        return;
    if (!m_activeUuid.isEmpty() && m_activeUuid != uuid && m_state != UiState::Disconnected) {
        disconnectActive([this, uuid] { connectTo(uuid); });
        return;
    }
    if (m_activeUuid == uuid && m_state != UiState::Disconnected)
        return;

    m_error->hide();
    m_pendingUuid = uuid;
    m_activeUuid = uuid;
    setUiState(UiState::Connecting);
    m_nm->activate(uuid, [this, uuid](bool ok, const QString &msg) {
        if (!ok) {
            if (m_pendingUuid == uuid)
                m_pendingUuid.clear();
            if (m_activeUuid == uuid)
                m_activeUuid.clear();
            setUiState(UiState::Disconnected);
            showError(msg);
        }
        m_nm->pollActive();
    });
}

void MainWindow::disconnectActive(std::function<void()> then)
{
    const QString uuid = m_activeUuid;
    m_pendingUuid.clear();
    if (uuid.isEmpty()) {
        setUiState(UiState::Disconnected);
        if (then)
            then();
        return;
    }
    m_nm->deactivate(uuid, [this, then](bool ok, const QString &msg) {
        if (!ok && !msg.contains(QLatin1String("not an active"), Qt::CaseInsensitive))
            showError(msg);
        m_activeUuid.clear();
        setUiState(UiState::Disconnected);
        m_nm->pollActive();
        if (then)
            QTimer::singleShot(400, this, then);
    });
}

void MainWindow::importProfile()
{
    const QString start = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Importer un profil CyberGhost"), start,
        tr("Profils OpenVPN (*.zip *.ovpn *.conf)"));
    if (path.isEmpty())
        return;

    m_nm->importProfile(path, m_settings.ipv6Protection, [this](bool ok, const QString &msg) {
        if (!ok) {
            QMessageBox::warning(this, tr("Import impossible"), msg);
            return;
        }
        const QString uuid = msg;
        notify(tr("Profil importé"), tr("Saisissez maintenant vos identifiants VPN."));
        m_nm->refreshProfiles();
        editCredentials({uuid});
    });
}

void MainWindow::editCredentials(const QStringList &uuids)
{
    if (uuids.isEmpty()) {
        QMessageBox::information(this, tr("Identifiants"),
                                 tr("Importez d'abord un profil CyberGhost."));
        return;
    }
    CredentialsDialog dlg(m_store.value("vpnUser").toString(), this);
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
    m_store.setValue("vpnUser", dlg.user());
    m_nm->setCredentials(uuids, dlg.user(), dlg.password(), [this](bool ok, const QString &msg) {
        if (ok)
            notify(tr("Identifiants enregistrés"), tr("Vous pouvez vous connecter."));
        else
            showError(msg);
    });
}

void MainWindow::openSettings()
{
    SettingsDialog dlg(m_settings, m_tray != nullptr, this);
    if (dlg.exec() != QDialog::Accepted)
        return;
    const AppSettings s = dlg.settings();
    const bool ipv6Changed = s.ipv6Protection != m_settings.ipv6Protection;
    m_settings = s;
    m_store.setValue("ipv6Protection", s.ipv6Protection);
    m_store.setValue("connectOnStart", s.connectOnStart);
    m_store.setValue("closeToTray", s.closeToTray);
    m_store.setValue("notifications", s.notifications);
    if (ipv6Changed && !m_profiles.isEmpty()) {
        QStringList all;
        for (const auto &p : m_profiles)
            all << p.uuid;
        m_nm->setIpv6Protection(all, s.ipv6Protection, [this](bool ok, const QString &msg) {
            if (!ok)
                showError(msg);
            else if (m_state != UiState::Disconnected)
                notify(tr("Paramètres"), tr("Reconnectez-vous pour appliquer la protection IPv6."));
        });
    }
}

void MainWindow::showAbout()
{
    QMessageBox::about(this, tr("À propos de GhostLink"),
        tr("<h3>GhostLink %1</h3>"
           "<p>Interface graphique pour vos profils OpenVPN CyberGhost sous Linux, "
           "basée sur NetworkManager.</p>"
           "<p><b>Client non officiel</b>, non affilié à CyberGhost S.A. ni approuvé par elle. "
           "« CyberGhost » est une marque de son propriétaire.</p>"
           "<p>Licence MIT.</p>").arg(QApplication::applicationVersion()));
}

void MainWindow::deleteProfile(const QString &uuid)
{
    const VpnProfile *p = profile(uuid);
    if (!p)
        return;
    const auto answer = QMessageBox::question(
        this, tr("Supprimer le profil"),
        tr("Supprimer « %1 » de NetworkManager ?\nVous pourrez le réimporter plus tard.")
            .arg(p->name));
    if (answer != QMessageBox::Yes)
        return;
    auto doRemove = [this, uuid] {
        m_nm->remove(uuid, [this, uuid](bool ok, const QString &msg) {
            if (!ok)
                showError(msg);
            m_favorites.removeAll(uuid);
            m_store.setValue("favorites", m_favorites);
            m_nm->refreshProfiles();
        });
    };
    if (uuid == m_activeUuid && m_state != UiState::Disconnected)
        disconnectActive(doRemove);
    else
        doRemove();
}

void MainWindow::toggleFavorite(const QString &uuid)
{
    if (m_favorites.contains(uuid))
        m_favorites.removeAll(uuid);
    else
        m_favorites << uuid;
    m_store.setValue("favorites", m_favorites);
    QTimer::singleShot(0, this, &MainWindow::rebuildList);
}

void MainWindow::showRowMenu(const QPoint &pos)
{
    QListWidgetItem *it = m_list->itemAt(pos);
    if (!it)
        return;
    const QString uuid = it->data(kUuidRole).toString();
    QMenu menu(this);
    const bool isActive = uuid == m_activeUuid && m_state != UiState::Disconnected;
    if (isActive)
        menu.addAction(tr("Se déconnecter"), this, [this] { disconnectActive(); });
    else
        menu.addAction(tr("Se connecter"), this, [this, uuid] { connectTo(uuid); });
    menu.addAction(m_favorites.contains(uuid) ? tr("Retirer des favoris") : tr("Ajouter aux favoris"),
                   this, [this, uuid] { toggleFavorite(uuid); });
    menu.addAction(tr("Identifiants de ce profil…"), this, [this, uuid] { editCredentials({uuid}); });
    menu.addSeparator();
    QAction *del = menu.addAction(tr("Supprimer le profil…"), this, [this, uuid] { deleteProfile(uuid); });
    del->setEnabled(true);
    menu.exec(m_list->viewport()->mapToGlobal(pos));
}

// ---------------------------------------------------------------- misc

void MainWindow::fetchPublicIp()
{
    QNetworkRequest req(QUrl(QStringLiteral("https://ipinfo.io/json")));
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("GhostLink"));
    req.setTransferTimeout(8000);
    QNetworkReply *reply = m_net.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            m_ip->setText(tr("IP visible : indisponible"));
            return;
        }
        const QJsonObject o = QJsonDocument::fromJson(reply->readAll()).object();
        const QString ip = o.value("ip").toString();
        const QString city = o.value("city").toString();
        const QString cc = o.value("country").toString();
        QString where = city;
        if (!cc.isEmpty())
            where += (where.isEmpty() ? QString() : QStringLiteral(", ")) + countryName(cc);
        m_ip->setText(where.isEmpty() ? tr("IP visible : %1").arg(ip)
                                      : tr("IP visible : %1 · %2").arg(ip, where));
    });
}

void MainWindow::showError(const QString &msg)
{
    m_error->setText(msg);
    m_error->show();
    notify(tr("GhostLink"), msg);
}

void MainWindow::notify(const QString &title, const QString &body)
{
    if (m_tray && m_settings.notifications)
        m_tray->showMessage(title, body, theme::appIcon(m_state == UiState::Connected), 4000);
}

void MainWindow::tick()
{
    if (m_state != UiState::Connected || !m_since.isValid())
        return;
    const qint64 s = m_since.elapsed() / 1000;
    m_timer->setText(QStringLiteral("%1:%2:%3")
                         .arg(s / 3600, 2, 10, QLatin1Char('0'))
                         .arg((s / 60) % 60, 2, 10, QLatin1Char('0'))
                         .arg(s % 60, 2, 10, QLatin1Char('0')));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (!m_quitting && m_tray && m_settings.closeToTray) {
        hide();
        event->ignore();
        if (!m_trayHintShown) {
            m_trayHintShown = true;
            notify(tr("GhostLink reste actif"),
                   tr("L'application continue dans la barre système."));
        }
        return;
    }
    event->accept();
    qApp->quit();
}

void MainWindow::quitApp()
{
    m_quitting = true;
    close();
    qApp->quit();
}

} // namespace ghostlink
