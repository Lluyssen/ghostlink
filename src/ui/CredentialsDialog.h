#pragma once

#include <QDialog>

class QLineEdit;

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

} // namespace ghostlink
