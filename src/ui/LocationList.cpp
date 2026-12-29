#include "LocationList.h"

#include "Html.h"
#include "LocationRow.h"
#include "core/Countries.h"
#include "services/CgCatalog.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <QStackedWidget>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>

namespace ghostlink {

using ui::makeLabel;

namespace {

constexpr int kKeyRole = Qt::UserRole + 1;    // Target key
constexpr int kSearchRole = Qt::UserRole + 2; // lower-case text matched by the search box

QString loadDot(int load)
{
    const char *colour = load < 40 ? "#10b981" : load < 70 ? "#f59e0b" : "#f43f5e";
    return QStringLiteral("<span style=\"color:%1;\">●</span>&nbsp;").arg(QLatin1String(colour));
}

QString citySubtitle(const CliRow &r)
{
    QStringList parts;
    if (r.load >= 0)
        parts << QObject::tr("Charge %1 %").arg(r.load);
    bool isCount = false;
    const int servers = r.instance.toInt(&isCount);
    if (isCount)
        parts << QObject::tr("%n serveur(s)", nullptr, servers);
    const QString text = parts.join(QStringLiteral(" · "));
    return r.load < 0 ? text : loadDot(r.load) + text;
}

} // namespace

LocationList::LocationList(CgCatalog *catalog, QWidget *parent)
    : QWidget(parent)
    , m_catalog(catalog)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(10);

    // Header: back (cities view) + title + All / Favourites
    auto *header = new QHBoxLayout;
    header->setSpacing(6);
    m_back = new QToolButton(this);
    m_back->setObjectName(QStringLiteral("iconButton"));
    m_back->setText(QStringLiteral("‹"));
    m_back->setToolTip(tr("Retour aux pays"));
    m_back->hide();
    connect(m_back, &QToolButton::clicked, this, &LocationList::showCountries);
    m_title = makeLabel(tr("Pays"), "section", this);
    m_title->setTextFormat(Qt::RichText);
    m_segAll = new QPushButton(tr("Tous"), this);
    m_segFav = new QPushButton(tr("★ Favoris"), this);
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
    header->addWidget(m_back);
    header->addWidget(m_title);
    header->addStretch();
    header->addWidget(m_segAll);
    header->addWidget(m_segFav);
    root->addLayout(header);

    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(tr("Rechercher un pays"));
    m_search->setClearButtonEnabled(true);
    connect(m_search, &QLineEdit::textChanged, this, &LocationList::applyFilter);
    root->addWidget(m_search);

    m_info = makeLabel(QString(), "muted", this);
    m_info->setAlignment(Qt::AlignCenter);
    m_info->setWordWrap(true);
    m_info->hide();
    root->addWidget(m_info);

    m_stack = new QStackedWidget(this);
    m_list = new QListWidget(m_stack);
    m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_list->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *it) {
        emit connectRequested(Target::fromKey(it->data(kKeyRole).toString()));
    });
    connect(m_list, &QListWidget::currentItemChanged, this, &LocationList::selectionChanged);
    connect(m_list, &QListWidget::customContextMenuRequested, this, &LocationList::showRowMenu);

    // Shown until a CyberGhost profile exists
    auto *empty = new QWidget(m_stack);
    auto *emptyLay = new QVBoxLayout(empty);
    emptyLay->addStretch();
    auto *emptyText = makeLabel(tr("Aucun profil CyberGhost.\n\nTéléchargez un profil OpenVPN "
                                   "(configuration manuelle) dans votre espace CyberGhost, "
                                   "puis importez le fichier .zip. Un seul profil suffit : "
                                   "tous les pays et villes deviennent accessibles."),
                                "muted", empty);
    emptyText->setWordWrap(true);
    emptyText->setAlignment(Qt::AlignCenter);
    auto *importBtn = new QPushButton(tr("Importer un profil"), empty);
    importBtn->setObjectName(QStringLiteral("primary"));
    connect(importBtn, &QPushButton::clicked, this, &LocationList::importRequested);
    emptyLay->addWidget(emptyText);
    emptyLay->addSpacing(10);
    emptyLay->addWidget(importBtn, 0, Qt::AlignHCenter);
    emptyLay->addStretch();

    m_stack->addWidget(m_list);
    m_stack->addWidget(empty);
    m_stack->setCurrentIndex(1);
    root->addWidget(m_stack, 1);

    connect(m_catalog, &CgCatalog::countryChecked, this, [this] {
        if (m_viewCountry.isEmpty())
            applyFilter();
    });
    fillCountries();
}

// ---------------------------------------------------------------- public API

void LocationList::setFavorites(const QStringList &keys)
{
    m_favorites = keys;
    if (m_viewCountry.isEmpty())
        fillCountries();
    else
        fillCities(m_viewCountry, m_catalog->cachedCities(m_viewCountry));
}

void LocationList::setHasProfile(bool has)
{
    m_stack->setCurrentIndex(has ? 0 : 1);
}

void LocationList::setActive(const Target &target, ConnectionManager::State state)
{
    m_active = target;
    m_state = state;
    refreshBadges();
}

Target LocationList::selectedTarget() const
{
    QListWidgetItem *it = m_list->currentItem();
    return it ? Target::fromKey(it->data(kKeyRole).toString()) : Target{};
}

void LocationList::showCountries()
{
    m_viewCountry.clear();
    ++m_cityRequest;
    m_back->hide();
    m_title->setText(tr("Pays"));
    m_search->clear();
    m_search->setPlaceholderText(tr("Rechercher un pays"));
    m_info->hide();
    fillCountries();
}

void LocationList::showCities(const QString &countryCode)
{
    const QString cc = countryCode.toUpper();
    m_viewCountry = cc;
    m_back->show();
    m_title->setText(QStringLiteral("%1 %2").arg(ui::flagHtml(cc), countryName(cc).toHtmlEscaped()));
    m_search->clear();
    m_search->setPlaceholderText(tr("Rechercher une ville"));

    const QList<CliRow> cached = m_catalog->cachedCities(cc);
    fillCities(cc, cached);
    if (!cached.isEmpty())
        return;

    m_info->setText(tr("Chargement des villes…"));
    m_info->show();
    const int request = ++m_cityRequest;
    m_catalog->cities(cc, [this, request, cc](const QList<CliRow> &rows, const QString &err) {
        if (request != m_cityRequest)
            return; // the user left this country meanwhile
        if (!err.isEmpty()) {
            m_info->setText(err);
            return;
        }
        m_info->hide();
        fillCities(cc, rows);
    });
}

// ---------------------------------------------------------------- filling

void LocationList::addRow(LocationRow *row, const QString &searchText)
{
    auto *item = new QListWidgetItem(m_list);
    item->setData(kKeyRole, row->target().key());
    item->setData(kSearchRole, searchText.toLower());
    item->setSizeHint(row->sizeHint());
    m_list->setItemWidget(item, row);
    connect(row, &LocationRow::favoriteClicked, this, &LocationList::toggleFavorite);
    connect(row, &LocationRow::citiesClicked, this, &LocationList::showCities);
}

void LocationList::fillCountries()
{
    const QString selected = selectedTarget().key();
    m_list->clear();

    // Favourite cities first, above the countries.
    for (const QString &key : m_favorites) {
        const Target t = Target::fromKey(key);
        if (t.isCountry())
            continue;
        const QString country = countryName(t.countryCode);
        addRow(new LocationRow(t, t.city, country, true, false),
               QStringLiteral("%1 %2 %3").arg(t.city, country, t.countryCode));
    }

    QStringList codes = knownCountryCodes();
    std::sort(codes.begin(), codes.end(), [this](const QString &a, const QString &b) {
        const bool fa = m_favorites.contains(a), fb = m_favorites.contains(b);
        if (fa != fb)
            return fa;
        return QString::localeAwareCompare(countryName(a), countryName(b)) < 0;
    });
    const bool cities = m_catalog->citiesAvailable();
    for (const QString &cc : codes) {
        const Target t{cc, QString()};
        addRow(new LocationRow(t, countryName(cc), QString(), m_favorites.contains(cc), cities),
               QStringLiteral("%1 %2").arg(countryName(cc), cc));
    }

    for (int i = 0; i < m_list->count(); ++i)
        if (m_list->item(i)->data(kKeyRole).toString() == selected)
            m_list->setCurrentRow(i);
    applyFilter();
    refreshBadges();
}

void LocationList::fillCities(const QString &cc, const QList<CliRow> &rows)
{
    m_list->clear();
    addRow(new LocationRow(Target{cc, QString()}, tr("Meilleur serveur du pays"),
                           tr("Choix automatique"), m_favorites.contains(cc), false),
           QString());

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
        addRow(new LocationRow(t, r.city, citySubtitle(r), m_favorites.contains(t.key()), false),
               r.city);
    }
    applyFilter();
    refreshBadges();
}

// ---------------------------------------------------------------- state

void LocationList::refreshBadges()
{
    using State = ConnectionManager::State;
    for (int i = 0; i < m_list->count(); ++i) {
        auto *row = qobject_cast<LocationRow *>(m_list->itemWidget(m_list->item(i)));
        if (!row)
            continue;
        const Target &t = row->target();
        // A country row also lights up when one of its cities is in use.
        const bool match = t == m_active
            || (t.isCountry() && m_viewCountry.isEmpty() && t.countryCode == m_active.countryCode);
        if (match && m_state == State::Connected)
            row->setBadge(tr("Connecté"));
        else if (match && m_state == State::Connecting)
            row->setBadge(tr("Connexion…"));
        else
            row->setBadge(QString());
    }
}

void LocationList::applyFilter()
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

void LocationList::toggleFavorite(const Target &t)
{
    const QString key = t.key();
    if (m_favorites.contains(key))
        m_favorites.removeAll(key);
    else
        m_favorites << key;
    emit favoritesChanged(m_favorites);
    // Rebuild after the click handler has returned (the row is deleted).
    QTimer::singleShot(0, this, [this] { setFavorites(m_favorites); });
}

void LocationList::showRowMenu(const QPoint &pos)
{
    QListWidgetItem *it = m_list->itemAt(pos);
    if (!it)
        return;
    const Target t = Target::fromKey(it->data(kKeyRole).toString());
    if (!t.isValid())
        return;
    QMenu menu(this);
    if (t == m_active && m_state != ConnectionManager::State::Disconnected)
        menu.addAction(tr("Se déconnecter"), this, &LocationList::disconnectRequested);
    else
        menu.addAction(tr("Se connecter"), this, [this, t] { emit connectRequested(t); });
    if (t.isCountry() && m_viewCountry.isEmpty() && m_catalog->citiesAvailable())
        menu.addAction(tr("Choisir une ville…"), this, [this, t] { showCities(t.countryCode); });
    menu.addAction(m_favorites.contains(t.key()) ? tr("Retirer des favoris") : tr("Ajouter aux favoris"),
                   this, [this, t] { toggleFavorite(t); });
    menu.exec(m_list->viewport()->mapToGlobal(pos));
}

} // namespace ghostlink
