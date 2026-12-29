#include "CredentialsDialog.h"

#include "DialogParts.h"

#include <QAction>
#include <QLabel>
#include <QLineEdit>
#include <QVBoxLayout>

namespace ghostlink {

CredentialsDialog::CredentialsDialog(const QString &user, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Identifiants VPN"));
    setMinimumWidth(400);
    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(22, 22, 22, 18);
    lay->setSpacing(10);

    auto *title = new QLabel(tr("Identifiants de l'appareil"), this);
    title->setObjectName(QStringLiteral("title"));
    lay->addWidget(title);
    lay->addWidget(ui::makeHint(
        tr("Ce ne sont <b>pas</b> l'e-mail et le mot de passe de votre compte. "
           "Utilisez le nom d'utilisateur et le mot de passe générés sur la page "
           "de configuration manuelle (OpenVPN) de votre espace CyberGhost."), this));

    m_user = new QLineEdit(user, this);
    m_user->setPlaceholderText(tr("Nom d'utilisateur VPN"));
    m_password = new QLineEdit(this);
    m_password->setPlaceholderText(tr("Mot de passe VPN (laisser vide pour ne pas changer)"));
    m_password->setEchoMode(QLineEdit::Password);
    auto *eye = m_password->addAction(QIcon::fromTheme(QStringLiteral("view-reveal-symbolic")),
                                      QLineEdit::TrailingPosition);
    eye->setToolTip(tr("Afficher / masquer"));
    connect(eye, &QAction::triggered, this, [this] {
        m_password->setEchoMode(m_password->echoMode() == QLineEdit::Password
                                    ? QLineEdit::Normal : QLineEdit::Password);
    });
    lay->addWidget(m_user);
    lay->addWidget(m_password);
    lay->addWidget(ui::makeHint(tr("Le mot de passe est confié à NetworkManager "
                               "(fichier lisible uniquement par root)."), this));
    lay->addSpacing(6);
    lay->addLayout(ui::dialogButtons(this, tr("Enregistrer")));
}

QString CredentialsDialog::user() const { return m_user->text().trimmed(); }
QString CredentialsDialog::password() const { return m_password->text(); }

} // namespace ghostlink
