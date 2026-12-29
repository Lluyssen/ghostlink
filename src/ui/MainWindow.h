#pragma once

#include "Dialogs.h"
#include "PowerButton.h"
#include "core/NmParse.h"

#include <QElapsedTimer>
#include <QMainWindow>
#include <QNetworkAccessManager>
#include <QSettings>
#include <QSystemTrayIcon>
#include <QTimer>

class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QStackedWidget;

namespace ghostlink {

class NmController;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    enum class UiState { Disconnected, Connecting, Connected };

    void buildUi();
    void buildTray();
    QWidget *buildRow(const VpnProfile &p);

    void onProfiles(const QList<VpnProfile> &profiles);
    void onActive(const QList<ActiveConnection> &active);
    void setUiState(UiState s);
    void rebuildList();
    void refreshRowBadges();
    void applyFilter();

    void togglePower();
    void connectTo(const QString &uuid);
    void disconnectActive(std::function<void()> then = {});
    QString defaultTarget() const;
    const VpnProfile *profile(const QString &uuid) const;

    void importProfile();
    void editCredentials(const QStringList &uuids);
    void openSettings();
    void showAbout();
    void deleteProfile(const QString &uuid);
    void toggleFavorite(const QString &uuid);
    void showRowMenu(const QPoint &pos);

    void fetchPublicIp();
    void showError(const QString &msg);
    void notify(const QString &title, const QString &body);
    void tick();
    void quitApp();

    NmController *m_nm = nullptr;
    PowerButton *m_power = nullptr;
    QLabel *m_status = nullptr;
    QLabel *m_server = nullptr;
    QLabel *m_ip = nullptr;
    QLabel *m_timer = nullptr;
    QLabel *m_error = nullptr;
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
    QStringList m_favorites;
    QString m_activeUuid;      // CyberGhost profile currently up (or going up)
    QString m_pendingUuid;     // profile we asked NetworkManager to start
    UiState m_state = UiState::Disconnected;
    bool m_profilesLoaded = false;
    bool m_autoConnectDone = false;
    bool m_trayHintShown = false;
    bool m_quitting = false;
};

} // namespace ghostlink
