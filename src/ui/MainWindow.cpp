#include "MainWindow.h"

#include "CgCatalog.h"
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

constexpr int kKeyRole = Qt::UserRole + 1;    // Target key
constexpr int kSearchRole = Qt::UserRole + 2; // lower-case text used by the search box

// Flags need a colour emoji font; Qt does not always fall back to it alone.
const QString kEmojiFont = QStringLiteral("Noto Color Emoji");
const QString kDefaultPrefix = QStringLiteral("87-1");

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

QString loadText(int load)
{
    return load < 0 ? QString() : QObject::tr("Charge %1 %").arg(load);
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_nm(new NmController(this))
    , m_catalog(new CgCatalog(this))
{
    setWindowTitle(QStringLiteral("GhostLink"));
    setWindowIcon(theme::appIcon());
    resize(430, 780);
    setMinimumSize(380, 640);

    m_settings.ipv6Protection = m_store.value("ipv6Protection", true).toBool();
    m_settings.connectOnStart = m_store.value("connectOnStart", false).toBool();
    m_settings.closeToTray = m_store.value("closeToTray", true).toBool();
    m_settings.notifications = m_store.value("notifications", true).toBool();
    for (const QString &k : m_store.value("favorites").toStringList())
        if (Target::fromKey(k).isValid())
            m_favorites << k;
    m_prefix = m_store.value("hostPrefix", kDefaultPrefix).toString();
    m_currentTarget = Target::fromKey(m_store.value("currentTarget").toString());

    buildUi();
    buildTray();

    connect(m_nm, &NmController::profilesChanged, this, &MainWindow::onProfiles);
    connect(m_nm, &NmController::activeChanged, this, &MainWindow::onActive);
    connect(m_catalog, &CgCatalog::countryChecked, this, [this] {
        if (m_viewCountry.isEmpty())
            applyFilter();
    });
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
    logo->setPixmap(theme::appIcon().pixmap(28, 28));
    auto *name = label(QStringLiteral("Ghost<span style=\"color:#2dd4bf;\">Link</span>"),
                       "brand", central);
    name->setTextFormat(Qt::RichText);
    auto *menuBtn = new QToolButton(central);
    menuBtn->setObjectName(QStringLiteral("iconButton"));
    menuBtn->setText(QStringLiteral("⋮"));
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
    header->addSpacing(6);
    header->addWidget(name);
    header->addStretch();
    header->addWidget(menuBtn);
    root->addLayout(header);

    // Status card
    auto *card = new QFrame(central);
    card->setObjectName(QStringLiteral("card"));
    auto *cardLay = new QVBoxLayout(card);
    cardLay->setContentsMargins(16, 14, 16, 14);
    cardLay->setSpacing(8);
    m_power = new PowerButton(card);
    connect(m_power, &QAbstractButton::clicked, this, &MainWindow::togglePower);
    m_status = label(tr("Non protégé"), "status", card);
    m_status->setAlignment(Qt::AlignCenter);
    // Current / next location as a pill under the status
    m_server = label(QString(), "pill", card);
    m_server->setTextFormat(Qt::RichText);
    m_server->setAlignment(Qt::AlignCenter);

    // Three small stat tiles: IP, place, duration
    auto makeTile = [card](const QString &caption, QLabel **value) {
        auto *tile = new QFrame(card);
        tile->setObjectName(QStringLiteral("tile"));
        auto *tl = new QVBoxLayout(tile);
        tl->setContentsMargins(10, 7, 10, 7);
        tl->setSpacing(1);
        tl->addWidget(label(caption.toUpper(), "caption", tile));
        *value = label(QStringLiteral("—"), "value", tile);
        (*value)->setTextInteractionFlags(Qt::TextSelectableByMouse);
        tl->addWidget(*value);
        return tile;
    };
    auto *tiles = new QHBoxLayout;
    tiles->setSpacing(8);
    tiles->addWidget(makeTile(tr("Adresse IP"), &m_ip), 3);
    tiles->addWidget(makeTile(tr("Localisation"), &m_place), 3);
    tiles->addWidget(makeTile(tr("Durée"), &m_timer), 2);

    m_error = label(QString(), "error", card);
    m_error->setWordWrap(true);
    m_error->hide();

    cardLay->addWidget(m_power, 0, Qt::AlignHCenter);
    cardLay->addWidget(m_status);
    cardLay->addWidget(m_server, 0, Qt::AlignHCenter);
    cardLay->addSpacing(4);
    cardLay->addLayout(tiles);
    cardLay->addWidget(m_error);
    root->addWidget(card);

    // Location list header: back button (cities view) + title + All/Favourites
    auto *listHeader = new QHBoxLayout;
    listHeader->setSpacing(6);
    m_back = new QToolButton(central);
    m_back->setObjectName(QStringLiteral("iconButton"));
    m_back->setText(QStringLiteral("‹"));
    m_back->setToolTip(tr("Retour aux pays"));
    m_back->hide();
    connect(m_back, &QToolButton::clicked, this, &MainWindow::showCountries);
    m_listTitle = label(tr("Pays"), "section", central);
    m_listTitle->setTextFormat(Qt::RichText);
    m_segAll = new QPushButton(tr("Tous"), central);
    m_segFav = new QPushButton(tr("★ Favoris"), central);
    for (QPushButton *b : {m_segAll, m_segFav}) {
        b->setObjectName(QStringLiteral("segment"));
        b->setCheckable(true);
        b->setAutoExclusive(true);
        b->setCursor(Qt::PointingHandCursor);
    }
    m_segAll->setChecked(true);
    connect(m_segFav, &QPushButton::toggled, this, [this](bool on) {
        m_favOnly = on;
        applyFilter();
    });
    listHeader->addWidget(m_back);
    listHeader->addWidget(m_listTitle);
    listHeader->addStretch();
    listHeader->addWidget(m_segAll);
    listHeader->addWidget(m_segFav);
    root->addLayout(listHeader);

    m_search = new QLineEdit(central);
    m_search->setPlaceholderText(tr("Rechercher un pays"));
    m_search->setClearButtonEnabled(true);
    connect(m_search, &QLineEdit::textChanged, this, &MainWindow::applyFilter);
    root->addWidget(m_search);

    m_listInfo = label(QString(), "muted", central);
    m_listInfo->setAlignment(Qt::AlignCenter);
    m_listInfo->setWordWrap(true);
    m_listInfo->hide();
    root->addWidget(m_listInfo);

    m_listStack = new QStackedWidget(central);
    m_list = new QListWidget(m_listStack);
    m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_list->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *it) {
        connectTo(Target::fromKey(it->data(kKeyRole).toString()));
    });
    connect(m_list, &QListWidget::currentItemChanged, this, [this] { setUiState(m_state); });
    connect(m_list, &QListWidget::customContextMenuRequested, this, &MainWindow::showRowMenu);

    auto *empty = new QWidget(m_listStack);
    auto *emptyLay = new QVBoxLayout(empty);
    emptyLay->addStretch();
    auto *emptyText = label(tr("Aucun profil CyberGhost.\n\nTéléchargez un profil OpenVPN "
                               "(configuration manuelle) dans votre espace CyberGhost, "
                               "puis importez le fichier .zip. Un seul profil suffit : "
                               "tous les pays et villes deviennent accessibles."), "muted", empty);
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

QWidget *MainWindow::buildRow(const Target &t, const QString &title, const QString &subtitle,
                              bool withCitiesButton)
{
    auto *w = new QWidget;
    w->setAttribute(Qt::WA_TranslucentBackground);
    auto *lay = new QHBoxLayout(w);
    lay->setContentsMargins(12, 9, 8, 9);
    lay->setSpacing(12);

    auto *flag = new QLabel(flagEmoji(t.countryCode), w);
    QFont f(kEmojiFont);
    f.setPointSize(t.isCountry() ? 17 : 13);
    flag->setFont(f);
    flag->setFixedWidth(30);
    flag->setAlignment(Qt::AlignCenter);

    auto *texts = new QVBoxLayout;
    texts->setSpacing(0);
    auto *main = label(title, "rowTitle", w);
    texts->addWidget(main);
    if (!subtitle.isEmpty())
        texts->addWidget(label(subtitle, "rowSub", w));

    auto *badge = new QLabel(w);
    badge->setObjectName(QStringLiteral("badge"));
    badge->hide();


    auto *star = new QToolButton(w);
    star->setObjectName(QStringLiteral("star"));
    star->setCheckable(true);
    star->setChecked(m_favorites.contains(t.key()));
    star->setText(QStringLiteral("★"));
    star->setToolTip(tr("Favori"));
    connect(star, &QToolButton::clicked, this, [this, t] { toggleFavorite(t); });

    lay->addWidget(flag);
    lay->addLayout(texts, 1);
    lay->addWidget(badge);
    lay->addWidget(star);

    if (withCitiesButton) {
        auto *cities = new QToolButton(w);
        cities->setObjectName(QStringLiteral("chevron"));
        cities->setText(QStringLiteral("›"));
        cities->setToolTip(tr("Choisir une ville"));
        const QString cc = t.countryCode;
        connect(cities, &QToolButton::clicked, this, [this, cc] { showCities(cc); });
        lay->addWidget(cities);
    }
    return w;
}

// ---------------------------------------------------------------- lists

void MainWindow::showCountries()
{
    m_viewCountry.clear();
    ++m_cityRequest;
    m_back->hide();
    m_listTitle->setText(tr("Pays"));
    m_search->clear();
    m_search->setPlaceholderText(tr("Rechercher un pays"));
    m_listInfo->hide();
    fillCountries();
}

void MainWindow::showCities(const QString &cc)
{
    m_viewCountry = cc.toUpper();
    m_back->show();
    m_listTitle->setText(QStringLiteral("%1 %2").arg(flagHtml(cc), countryName(cc).toHtmlEscaped()));
    m_search->clear();
    m_search->setPlaceholderText(tr("Rechercher une ville"));
    m_list->clear();

    const QList<CliRow> cached = m_catalog->cachedCities(m_viewCountry);
    if (!cached.isEmpty()) {
        fillCities(m_viewCountry, cached);
        return;
    }
    fillCities(m_viewCountry, {});
    m_listInfo->setText(tr("Chargement des villes…"));
    m_listInfo->show();
    const int request = ++m_cityRequest;
    m_catalog->cities(m_viewCountry, [this, request, cc](const QList<CliRow> &rows, const QString &err) {
        if (request != m_cityRequest)
            return;
        if (!err.isEmpty()) {
            m_listInfo->setText(err);
            m_listInfo->show();
            return;
        }
        m_listInfo->hide();
        fillCities(cc.toUpper(), rows);
    });
}

void MainWindow::fillCountries()
{
    const QString selected = m_list->currentItem() ? m_list->currentItem()->data(kKeyRole).toString()
                                                   : QString();
    m_list->clear();
    QStringList codes = knownCountryCodes();
    std::sort(codes.begin(), codes.end(), [this](const QString &a, const QString &b) {
        const bool fa = m_favorites.contains(a), fb = m_favorites.contains(b);
        if (fa != fb)
            return fa;
        return QString::localeAwareCompare(countryName(a), countryName(b)) < 0;
    });

    // Favourite cities first, above the countries.
    for (const QString &key : m_favorites) {
        const Target t = Target::fromKey(key);
        if (t.isCountry())
            continue;
        auto *item = new QListWidgetItem(m_list);
        item->setData(kKeyRole, key);
        item->setData(kSearchRole, QStringLiteral("%1 %2 %3")
                                       .arg(t.city, countryName(t.countryCode), t.countryCode).toLower());
        QWidget *row = buildRow(t, t.city, countryName(t.countryCode), false);
        item->setSizeHint(row->sizeHint());
        m_list->setItemWidget(item, row);
        if (key == selected)
            m_list->setCurrentItem(item);
    }

    const bool cities = m_catalog->citiesAvailable();
    for (const QString &cc : codes) {
        const Target t{cc, QString()};
        auto *item = new QListWidgetItem(m_list);
        item->setData(kKeyRole, t.key());
        item->setData(kSearchRole, QStringLiteral("%1 %2").arg(countryName(cc), cc).toLower());
        QWidget *row = buildRow(t, countryName(cc), QString(), cities);
        item->setSizeHint(row->sizeHint());
        m_list->setItemWidget(item, row);
        if (t.key() == selected)
            m_list->setCurrentItem(item);
    }
    applyFilter();
    refreshRowBadges();
}

void MainWindow::fillCities(const QString &cc, const QList<CliRow> &rows)
{
    m_list->clear();
    // First row: best server of the whole country.
    {
        const Target t{cc, QString()};
        auto *item = new QListWidgetItem(m_list);
        item->setData(kKeyRole, t.key());
        item->setData(kSearchRole, QString());
        QWidget *row = buildRow(t, tr("Meilleur serveur du pays"), tr("Choix automatique"), false);
        item->setSizeHint(row->sizeHint());
        m_list->setItemWidget(item, row);
    }

    QList<CliRow> sorted = rows;
    std::sort(sorted.begin(), sorted.end(), [this, cc](const CliRow &a, const CliRow &b) {
        const bool fa = m_favorites.contains(Target{cc, a.city}.key());
        const bool fb = m_favorites.contains(Target{cc, b.city}.key());
        if (fa != fb)
            return fa;
        return QString::localeAwareCompare(a.city, b.city) < 0;
    });
    for (const CliRow &r : sorted) {
        const Target t{cc, r.city};
        QStringList sub;
        if (r.load >= 0)
            sub << loadText(r.load);
        const QString dot = r.load < 0 ? QString()
            : QStringLiteral("<span style=\"color:%1;\">●</span>&nbsp;")
                  .arg(r.load < 40 ? QStringLiteral("#10b981")
                       : r.load < 70 ? QStringLiteral("#f59e0b") : QStringLiteral("#f43f5e"));
        bool isCount = false;
        const int servers = r.instance.toInt(&isCount);
        if (isCount)
            sub << tr("%n serveur(s)", nullptr, servers);
        auto *item = new QListWidgetItem(m_list);
        item->setData(kKeyRole, t.key());
        item->setData(kSearchRole, r.city.toLower());
        QWidget *row = buildRow(t, r.city, dot + sub.join(QStringLiteral(" · ")), false);
        item->setSizeHint(row->sizeHint());
        m_list->setItemWidget(item, row);
    }
    applyFilter();
    refreshRowBadges();
}

void MainWindow::refreshRowBadges()
{
    const bool connected = m_state == UiState::Connected;
    const bool busy = m_state == UiState::Connecting;
    for (int i = 0; i < m_list->count(); ++i) {
        QListWidgetItem *it = m_list->item(i);
        QWidget *row = m_list->itemWidget(it);
        auto *badge = row ? row->findChild<QLabel *>(QStringLiteral("badge")) : nullptr;
        if (!badge)
            continue;
        const Target t = Target::fromKey(it->data(kKeyRole).toString());
        // A country row also lights up when one of its cities is in use.
        const bool match = t == m_currentTarget
            || (t.isCountry() && m_viewCountry.isEmpty() && t.countryCode == m_currentTarget.countryCode);
        if (match && connected)
            badge->setText(tr("Connecté"));
        else if (match && busy)
            badge->setText(tr("Connexion…"));
        else
            badge->clear();
        badge->setVisible(!badge->text().isEmpty());
    }
}

void MainWindow::applyFilter()
{
    const QString q = m_search->text().trimmed().toLower();
    for (int i = 0; i < m_list->count(); ++i) {
        QListWidgetItem *it = m_list->item(i);
        const Target t = Target::fromKey(it->data(kKeyRole).toString());
        bool hidden = !q.isEmpty() && !it->data(kSearchRole).toString().contains(q);
        if (m_favOnly && !m_favorites.contains(t.key()))
            hidden = true;
        if (m_viewCountry.isEmpty() && m_catalog->isCountryChecked(t.countryCode)
            && !m_catalog->isCountryAvailable(t.countryCode))
            hidden = true; // no CyberGhost server in this country
        it->setHidden(hidden);
    }
}

// ---------------------------------------------------------------- state

const VpnProfile *MainWindow::profile(const QString &uuid) const
{
    if (uuid.isEmpty())
        return nullptr;
    for (const auto &p : m_profiles)
        if (p.uuid == uuid)
            return &p;
    return nullptr;
}

const VpnProfile *MainWindow::baseProfile() const
{
    if (const VpnProfile *p = profile(m_store.value("baseUuid").toString()))
        return p;
    return m_profiles.isEmpty() ? nullptr : &m_profiles.first();
}

void MainWindow::onProfiles(const QList<VpnProfile> &profiles)
{
    const bool first = !m_profilesLoaded;
    m_profiles = profiles;
    m_profilesLoaded = true;

    if (const VpnProfile *base = baseProfile()) {
        m_store.setValue("baseUuid", base->uuid);
        const QString prefix = hostPrefix(base->host);
        if (!prefix.isEmpty() && prefix != m_prefix) {
            m_prefix = prefix;
            m_store.setValue("hostPrefix", prefix);
        }
        if (!m_currentTarget.isValid()) {
            const QString cc = countryCodeFromHost(base->host);
            if (!cc.isEmpty())
                m_currentTarget = Target{cc, QString()};
            else if (!m_currentTarget.isValid())
                m_currentTarget = {};
        }
        m_catalog->checkCountries(m_prefix);
    }
    m_listStack->setCurrentIndex(m_profiles.isEmpty() ? 1 : 0);
    if (first)
        fillCountries();
    m_nm->pollActive();

    if (!m_autoConnectDone) {
        m_autoConnectDone = true;
        if (m_settings.connectOnStart && m_state == UiState::Disconnected) {
            const Target target = defaultTarget();
            if (target.isValid())
                QTimer::singleShot(800, this, [this, target] {
                    if (m_state == UiState::Disconnected)
                        connectTo(target);
                });
        }
    }
    setUiState(m_state);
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

    // A CyberGhost profile activated outside the app that we don't know yet.
    if (uuid.isEmpty() && m_profilesLoaded) {
        for (const auto &a : active)
            if (a.type == QLatin1String("vpn") && !profile(a.uuid)) {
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

QString MainWindow::describe(const Target &t, bool withFlag) const
{
    if (!t.isValid())
        return QString();
    QString text = countryName(t.countryCode).toHtmlEscaped();
    if (!t.isCountry())
        text = t.city.toHtmlEscaped() + QStringLiteral(", ") + text;
    return withFlag ? flagHtml(t.countryCode) + QLatin1Char(' ') + text : text;
}

void MainWindow::setUiState(UiState s)
{
    const UiState old = m_state;
    m_state = s;
    const QString where = describe(m_currentTarget);

    switch (s) {
    case UiState::Disconnected:
        m_power->setState(PowerButton::State::Disconnected);
        m_status->setText(tr("Non protégé"));
        m_status->setStyleSheet(QStringLiteral("color:#f43f5e;"));
        if (m_profiles.isEmpty())
            m_server->setText(tr("Importez un profil pour commencer"));
        else
            m_server->setText(tr("Prêt : %1").arg(describe(defaultTarget())));
        m_server->setToolTip(QString());
        m_timer->setText(QStringLiteral("—"));
        m_since.invalidate();
        break;
    case UiState::Connecting:
        m_power->setState(PowerButton::State::Connecting);
        m_status->setText(tr("Connexion…"));
        m_status->setStyleSheet(QStringLiteral("color:#f59e0b;"));
        m_server->setText(where);
        m_timer->setText(QStringLiteral("…"));
        break;
    case UiState::Connected:
        m_power->setState(PowerButton::State::Connected);
        m_status->setText(tr("Protégé"));
        m_status->setStyleSheet(QStringLiteral("color:#10b981;"));
        m_server->setText(where);
        if (const VpnProfile *p = profile(m_activeUuid))
            m_server->setToolTip(tr("Serveur : %1").arg(p->host));
        if (!m_since.isValid())
            m_since.start();
        tick();
        break;
    }

    if (old != s) {
        if (s == UiState::Connected) {
            m_error->hide();
            m_pendingUuid.clear();
            m_store.setValue("lastTarget", m_currentTarget.key());
            m_nm->refreshProfiles(); // current server name for the status line
            fetchPublicIp();
            notify(tr("VPN connecté"), describe(m_currentTarget, false));
        } else if (s == UiState::Disconnected) {
            fetchPublicIp();
            if (old == UiState::Connected)
                notify(tr("VPN déconnecté"), tr("Votre trafic n'est plus protégé."));
        } else {
            m_ip->setText(QStringLiteral("…"));
            m_place->setText(QStringLiteral("…"));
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

Target MainWindow::defaultTarget() const
{
    if (m_list->currentItem()) {
        const Target t = Target::fromKey(m_list->currentItem()->data(kKeyRole).toString());
        if (t.isValid())
            return t;
    }
    const Target last = Target::fromKey(m_store.value("lastTarget").toString());
    if (last.isValid())
        return last;
    for (const QString &f : m_favorites)
        if (Target::fromKey(f).isValid())
            return Target::fromKey(f);
    if (m_currentTarget.isValid())
        return m_currentTarget;
    return Target{QStringLiteral("FR"), QString()};
}

// ---------------------------------------------------------------- actions

void MainWindow::togglePower()
{
    if (m_state != UiState::Disconnected) {
        disconnectActive();
        return;
    }
    if (!baseProfile()) {
        importProfile();
        return;
    }
    connectTo(defaultTarget());
}

void MainWindow::resolveHost(const Target &t,
                             std::function<void(const QString &host, const QString &err)> done)
{
    if (t.isCountry()) {
        const QString host = countryHost(m_prefix, t.countryCode);
        done(host, host.isEmpty() ? tr("Pays invalide.") : QString());
        return;
    }
    m_catalog->servers(t.countryCode, t.city, [done](const QList<CliRow> &rows, const QString &err) {
        const CliRow *best = bestRow(rows);
        if (!best) {
            done(QString(), err.isEmpty() ? tr("Aucun serveur disponible.") : err);
            return;
        }
        done(serverHost(best->instance), QString());
    });
}

void MainWindow::connectTo(const Target &t)
{
    const VpnProfile *base = baseProfile();
    if (!t.isValid())
        return;
    if (!base) {
        importProfile();
        return;
    }
    if (m_state != UiState::Disconnected) {
        if (t == m_currentTarget)
            return;
        disconnectActive([this, t] { connectTo(t); });
        return;
    }

    const QString uuid = base->uuid;
    const int port = base->port;
    m_error->hide();
    m_pendingUuid = uuid;
    m_activeUuid = uuid;
    m_currentTarget = t;
    setUiState(UiState::Connecting);

    auto fail = [this, uuid](const QString &msg) {
        if (m_pendingUuid == uuid)
            m_pendingUuid.clear();
        if (m_activeUuid == uuid)
            m_activeUuid.clear();
        setUiState(UiState::Disconnected);
        showError(msg);
        m_nm->pollActive();
    };

    resolveHost(t, [this, t, uuid, port, fail](const QString &host, const QString &err) {
        if (m_pendingUuid != uuid || !(m_currentTarget == t))
            return; // cancelled meanwhile
        if (host.isEmpty()) {
            fail(err);
            return;
        }
        m_nm->setRemote(uuid, host, port, [this, t, uuid, fail](bool ok, const QString &msg) {
            if (!ok) {
                fail(msg);
                return;
            }
            m_store.setValue("currentTarget", t.key());
            m_nm->activate(uuid, [this, uuid, fail](bool ok2, const QString &msg2) {
                if (!ok2 && m_pendingUuid == uuid)
                    fail(msg2);
                else
                    m_nm->pollActive();
            });
        });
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
        m_store.setValue("baseUuid", uuid);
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

void MainWindow::toggleFavorite(const Target &t)
{
    const QString key = t.key();
    if (m_favorites.contains(key))
        m_favorites.removeAll(key);
    else
        m_favorites << key;
    m_store.setValue("favorites", m_favorites);
    QTimer::singleShot(0, this, [this] {
        if (m_viewCountry.isEmpty())
            fillCountries();
        else
            fillCities(m_viewCountry, m_catalog->cachedCities(m_viewCountry));
    });
}

void MainWindow::showRowMenu(const QPoint &pos)
{
    QListWidgetItem *it = m_list->itemAt(pos);
    if (!it)
        return;
    const Target t = Target::fromKey(it->data(kKeyRole).toString());
    if (!t.isValid())
        return;
    QMenu menu(this);
    const bool isActive = t == m_currentTarget && m_state != UiState::Disconnected;
    if (isActive)
        menu.addAction(tr("Se déconnecter"), this, [this] { disconnectActive(); });
    else
        menu.addAction(tr("Se connecter"), this, [this, t] { connectTo(t); });
    if (t.isCountry() && m_viewCountry.isEmpty() && m_catalog->citiesAvailable())
        menu.addAction(tr("Choisir une ville…"), this, [this, t] { showCities(t.countryCode); });
    menu.addAction(m_favorites.contains(t.key()) ? tr("Retirer des favoris") : tr("Ajouter aux favoris"),
                   this, [this, t] { toggleFavorite(t); });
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
            m_ip->setText(tr("indisponible"));
            m_place->setText(QStringLiteral("—"));
            return;
        }
        const QJsonObject o = QJsonDocument::fromJson(reply->readAll()).object();
        const QString ip = o.value("ip").toString();
        const QString city = o.value("city").toString();
        const QString cc = o.value("country").toString();
        m_ip->setText(ip.isEmpty() ? QStringLiteral("—") : ip);
        const QString place = city.isEmpty() ? countryName(cc) : city;
        m_place->setText(place.isEmpty() ? QStringLiteral("—")
                         : QStringLiteral("%1 %2").arg(flagHtml(cc), place.toHtmlEscaped()));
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
