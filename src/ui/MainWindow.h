#pragma once

#include "Dialogs.h"
#include "PowerButton.h"
#include "core/Locations.h"
#include "core/NmParse.h"

#include <QElapsedTimer>
#include <QMainWindow>
#include <QNetworkAccessManager>
#include <QSettings>
#include <QSystemTrayIcon>
#include <QTimer>
#include <functional>

class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QStackedWidget;
class QToolButton;

namespace ghostlink {

class CgCatalog;
class NmController;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

    // Opens the city list of a country (also used by the screenshot aid).
    void openCities(const QString &cc) { showCities(cc); }

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    enum class UiState { Disconnected, Connecting, Connected };

    void buildUi();
    void buildTray();
    QWidget *buildRow(const Target &t, const QString &title, const QString &subtitle,
                      bool withCitiesButton);

    // Lists
    void showCountries();
    void showCities(const QString &cc);
    void fillCountries();
    void fillCities(const QString &cc, const QList<CliRow> &rows);
    void refreshRowBadges();
    void applyFilter();

    // NetworkManager state
    void onProfiles(const QList<VpnProfile> &profiles);
    void onActive(const QList<ActiveConnection> &active);
    void setUiState(UiState s);
    const VpnProfile *profile(const QString &uuid) const;
    const VpnProfile *baseProfile() const;

    // Actions
    void togglePower();
    void connectTo(const Target &t);
    void disconnectActive(std::function<void()> then = {});
    void resolveHost(const Target &t, std::function<void(const QString &host, const QString &err)> done);
    Target defaultTarget() const;
    QString describe(const Target &t, bool withFlag = true) const;

    void importProfile();
    void editCredentials(const QStringList &uuids);
    void openSettings();
    void showAbout();
    void toggleFavorite(const Target &t);
    void showRowMenu(const QPoint &pos);

    void fetchPublicIp();
    void showError(const QString &msg);
    void notify(const QString &title, const QString &body);
    void tick();
    void quitApp();

    NmController *m_nm = nullptr;
    CgCatalog *m_catalog = nullptr;

    PowerButton *m_power = nullptr;
    QLabel *m_status = nullptr;
    QLabel *m_server = nullptr;
    QLabel *m_ip = nullptr;
    QLabel *m_place = nullptr;
    QLabel *m_timer = nullptr;
    QPushButton *m_segAll = nullptr;
    QPushButton *m_segFav = nullptr;
    bool m_favOnly = false;
    QLabel *m_error = nullptr;
    QToolButton *m_back = nullptr;
    QLabel *m_listTitle = nullptr;
    QLabel *m_listInfo = nullptr;
    QLineEdit *m_search = nullptr;
    QListWidget *m_list = nullptr;
    QStackedWidget *m_listStack = nullptr;

    QSystemTrayIcon *m_tray = nullptr;
    QAction *m_trayToggle = nullptr;

    QNetworkAccessManager m_net;
    QTimer m_poll;
    QTimer m_tick;
    QElapsedTimer m_since;
    QSettings m_store;
    AppSettings m_settings;

    QList<VpnProfile> m_profiles;
    QStringList m_favorites;   // Target keys
    QString m_prefix;          // "87-1" part of country host names
    QString m_viewCountry;     // country whose cities are listed, empty = countries
    QString m_activeUuid;      // CyberGhost profile currently up (or going up)
    QString m_pendingUuid;     // profile we asked NetworkManager to start
    Target m_currentTarget;    // where the base profile points to
    UiState m_state = UiState::Disconnected;
    int m_cityRequest = 0;     // ignores stale city answers
    bool m_profilesLoaded = false;
    bool m_autoConnectDone = false;
    bool m_trayHintShown = false;
    bool m_quitting = false;
};

} // namespace ghostlink
