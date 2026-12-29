#include "SettingsDialog.h"

#include "DialogParts.h"

#include <QCheckBox>
#include <QLabel>
#include <QVBoxLayout>

namespace ghostlink {

SettingsDialog::SettingsDialog(const Preferences &s, bool trayAvailable, QWidget *parent)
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
    lay->addWidget(ui::makeHint(tr("Empêche votre vraie adresse IPv6 de sortir hors du tunnel. "
                               "S'applique à la prochaine connexion."), this));

    m_start = new QCheckBox(tr("Se connecter au dernier serveur au lancement"), this);
    m_start->setChecked(s.connectOnStart);
    lay->addWidget(m_start);

    m_login = new QCheckBox(tr("Afficher l'icône dans la barre système dès l'ouverture de session"), this);
    m_login->setChecked(s.startAtLogin);
    lay->addWidget(m_login);
    lay->addWidget(ui::makeHint(tr("L'icône reste grise tant que le VPN est coupé."), this));

    m_tray = new QCheckBox(tr("Fermer la fenêtre réduit dans la barre système"), this);
    m_tray->setChecked(s.closeToTray && trayAvailable);
    m_tray->setEnabled(trayAvailable);
    lay->addWidget(m_tray);
    if (!trayAvailable)
        lay->addWidget(ui::makeHint(tr("Aucune barre système détectée (sous GNOME, activez "
                                   "l'extension AppIndicator)."), this));

    m_notify = new QCheckBox(tr("Notifications de connexion / déconnexion"), this);
    m_notify->setChecked(s.notifications);
    lay->addWidget(m_notify);

    lay->addSpacing(10);
    lay->addLayout(ui::dialogButtons(this, tr("Appliquer")));
}

Preferences SettingsDialog::settings() const
{
    Preferences s;
    s.ipv6Protection = m_ipv6->isChecked();
    s.connectOnStart = m_start->isChecked();
    s.closeToTray = m_tray->isChecked();
    s.notifications = m_notify->isChecked();
    s.startAtLogin = m_login->isChecked();
    return s;
}

} // namespace ghostlink
