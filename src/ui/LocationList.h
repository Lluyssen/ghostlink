#pragma once

#include "app/ConnectionManager.h"
#include "core/Locations.h"

#include <QWidget>

class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QStackedWidget;
class QToolButton;

namespace ghostlink {

class CgCatalog;
class LocationRow;

// Countries list, with a drill-down into the cities of one country,
// a search box and an All / Favourites filter.
class LocationList : public QWidget
{
    Q_OBJECT
public:
    explicit LocationList(CgCatalog *catalog, QWidget *parent = nullptr);

    void setFavorites(const QStringList &keys);
    QStringList favorites() const { return m_favorites; }

    void setHasProfile(bool has);  // false shows the "import a profile" screen
    void setActive(const Target &target, ConnectionManager::State state);
    Target selectedTarget() const; // invalid when nothing is selected

    void showCountries();
    void showCities(const QString &countryCode);

signals:
    void connectRequested(const ghostlink::Target &target);
    void disconnectRequested();
    void favoritesChanged(const QStringList &keys);
    void importRequested();
    void selectionChanged();

private:
    void fillCountries();
    void fillCities(const QString &cc, const QList<CliRow> &rows);
    void addRow(LocationRow *row, const QString &searchText);
    void refreshBadges();
    void applyFilter();
    void toggleFavorite(const Target &t);
    void showRowMenu(const QPoint &pos);

    CgCatalog *m_catalog;
    QToolButton *m_back;
    QLabel *m_title;
    QPushButton *m_segAll;
    QPushButton *m_segFav;
    QLineEdit *m_search;
    QLabel *m_info;
    QListWidget *m_list;
    QStackedWidget *m_stack;

    QStringList m_favorites;
    QString m_viewCountry; // empty = countries view
    Target m_active;
    ConnectionManager::State m_state = ConnectionManager::State::Disconnected;
    bool m_favOnly = false;
    int m_cityRequest = 0;
};

} // namespace ghostlink
