#include "Dialogs.h"

#include <QAction>
#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace ghostlink {

namespace {

QLabel *makeHint(const QString &text, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    l->setObjectName(QStringLiteral("hint"));
    l->setWordWrap(true);
    return l;
}

QHBoxLayout *buttonRow(QDialog *dlg, const QString &okText)
{
    auto *row = new QHBoxLayout;
    row->addStretch();
    auto *cancel = new QPushButton(QObject::tr("Annuler"), dlg);
    auto *ok = new QPushButton(okText, dlg);
    ok->setObjectName(QStringLiteral("primary"));
    ok->setDefault(true);
    QObject::connect(cancel, &QPushButton::clicked, dlg, &QDialog::reject);
    QObject::connect(ok, &QPushButton::clicked, dlg, &QDialog::accept);
    row->addWidget(cancel);
    row->addWidget(ok);
    return row;
}

} // namespace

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
    lay->addWidget(makeHint(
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
    lay->addWidget(makeHint(tr("Le mot de passe est confié à NetworkManager "
                               "(fichier lisible uniquement par root)."), this));
    lay->addSpacing(6);
    lay->addLayout(buttonRow(this, tr("Enregistrer")));
}

QString CredentialsDialog::user() const { return m_user->text().trimmed(); }
QString CredentialsDialog::password() const { return m_password->text(); }

SettingsDialog::SettingsDialog(const AppSettings &s, bool trayAvailable, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Paramètres"));
    setMinimumWidth(420);
    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(22, 22, 22, 18);
    lay->setSpacing(8);

    auto *title = new QLabel(tr("Paramètres"), this);
    title->setObjectName(QStringLiteral("title"));
    lay->addWidget(title);

    m_ipv6 = new QCheckBox(tr("Bloquer l'IPv6 pendant la connexion (anti-fuite)"), this);
    m_ipv6->setChecked(s.ipv6Protection);
    lay->addWidget(m_ipv6);
    lay->addWidget(makeHint(tr("Empêche votre vraie adresse IPv6 de sortir hors du tunnel. "
                               "S'applique à la prochaine connexion."), this));

    m_start = new QCheckBox(tr("Se connecter au dernier serveur au lancement"), this);
    m_start->setChecked(s.connectOnStart);
    lay->addWidget(m_start);

    m_tray = new QCheckBox(tr("Fermer la fenêtre réduit dans la barre système"), this);
    m_tray->setChecked(s.closeToTray && trayAvailable);
    m_tray->setEnabled(trayAvailable);
    lay->addWidget(m_tray);
    if (!trayAvailable)
        lay->addWidget(makeHint(tr("Aucune barre système détectée (sous GNOME, activez "
                                   "l'extension AppIndicator)."), this));

    m_notify = new QCheckBox(tr("Notifications de connexion / déconnexion"), this);
    m_notify->setChecked(s.notifications);
    lay->addWidget(m_notify);

    lay->addSpacing(10);
    lay->addLayout(buttonRow(this, tr("Appliquer")));
}

AppSettings SettingsDialog::settings() const
{
    AppSettings s;
    s.ipv6Protection = m_ipv6->isChecked();
    s.connectOnStart = m_start->isChecked();
    s.closeToTray = m_tray->isChecked();
    s.notifications = m_notify->isChecked();
    return s;
}

} // namespace ghostlink
