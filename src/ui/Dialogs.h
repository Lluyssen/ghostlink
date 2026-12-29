#pragma once

#include <QDialog>

class QLineEdit;
class QCheckBox;

namespace ghostlink {

// Asks for the per-device VPN user name and password shown on the
// CyberGhost "manual configuration" page.
class CredentialsDialog : public QDialog
{
    Q_OBJECT
public:
    explicit CredentialsDialog(const QString &user, QWidget *parent = nullptr);
    QString user() const;
    QString password() const;

private:
    QLineEdit *m_user;
    QLineEdit *m_password;
};

struct AppSettings {
    bool ipv6Protection = true;
    bool connectOnStart = false;
    bool closeToTray = true;
    bool notifications = true;
};

class SettingsDialog : public QDialog
{
    Q_OBJECT
public:
    explicit SettingsDialog(const AppSettings &s, bool trayAvailable, QWidget *parent = nullptr);
    AppSettings settings() const;

private:
    QCheckBox *m_ipv6;
    QCheckBox *m_start;
    QCheckBox *m_tray;
    QCheckBox *m_notify;
};

} // namespace ghostlink
