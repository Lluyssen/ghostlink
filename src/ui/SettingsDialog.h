#pragma once

#include "app/Settings.h"

#include <QDialog>

class QCheckBox;

namespace ghostlink {

class SettingsDialog : public QDialog
{
    Q_OBJECT
public:
    SettingsDialog(const Preferences &prefs, bool trayAvailable, QWidget *parent = nullptr);
    Preferences settings() const;

private:
    QCheckBox *m_ipv6;
    QCheckBox *m_start;
    QCheckBox *m_tray;
    QCheckBox *m_notify;
    QCheckBox *m_login;
};

} // namespace ghostlink
