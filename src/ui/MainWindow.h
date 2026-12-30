#pragma once

#include "app/ConnectionManager.h"
#include "app/Settings.h"

#include <QMainWindow>

#include <functional>

namespace ghostlink {

class CgCatalog;
class LocationList;
class NmController;
class PublicIpService;
class StatusCard;
class TrayController;

// Assembles the widgets and routes events between them and the services.
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

    // Opens the city list of a country (also used by the screenshot aid).
    void openCities(const QString &countryCode);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    QWidget *buildHeader();
    void wire();

    void onStateChanged(ConnectionManager::State state);
    void refreshStatus();
    void togglePower();
    void connectTo(const Target &t);
    Target defaultTarget() const;

    void importProfile();
    // `onSaved` runs once the credentials are stored in the profile.
    void editCredentials(const QStringList &uuids, std::function<void()> onSaved = {});
    void openSettings();
    void showAbout();
    void showError(const QString &message);
    void quitApp();

    Settings m_settings;
    Preferences m_prefs;

    NmController *m_nm;
    CgCatalog *m_catalog;
    PublicIpService *m_ip;
    ConnectionManager *m_conn;

    StatusCard *m_card = nullptr;
    LocationList *m_list = nullptr;
    TrayController *m_tray = nullptr;

    bool m_autoConnectDone = false;
    bool m_trayHintShown = false;
    bool m_quitting = false;
};

} // namespace ghostlink
