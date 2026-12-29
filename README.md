# GhostLink

Interface graphique pour se connecter à CyberGhost VPN sous Linux, avec choix du pays et de la ville.

GhostLink pilote NetworkManager : la connexion passe par OpenVPN, comme une connexion VPN normale d'Ubuntu.

> Client non officiel, non affilié à CyberGhost. Il faut un abonnement CyberGhost actif.

---

## Utilisation et installation

### Prérequis

- Ubuntu 22.04 / 24.04 (ou une distribution avec NetworkManager)
- Les paquets : `qt6-base-dev`, `cmake`, `build-essential`, `unzip`, `network-manager-openvpn`

`install.sh` propose de les installer s'ils manquent.

### Installation

```bash
git clone https://github.com/Lluyssen/ghostlink.git
cd ghostlink
./install.sh
```

L'application est installée dans `~/.local`, sans droits root.

Ensuite, ouvrez le menu des applications et tapez **GhostLink**, **CyberGhost**, **cyber** ou **VPN** : GhostLink apparaît et se lance sans terminal.

L'installation ajoute aussi l'icône dans la barre du haut à chaque ouverture de session : grise quand le VPN est coupé, turquoise quand il est actif. Un clic ouvre la fenêtre, le clic droit donne « Se connecter ». Pour ne pas l'ajouter : `AUTOSTART=0 ./install.sh`, ou décochez l'option dans les paramètres.

Pour désinstaller :

```bash
./uninstall.sh          # garde vos réglages
./uninstall.sh --purge  # supprime aussi réglages et profils
```

### Premier lancement

1. Sur le site CyberGhost, ouvrez votre compte, puis la configuration manuelle d'un appareil (**Configure device**).
2. Choisissez **OpenVPN**, protocole **UDP**, n'importe quel pays, et téléchargez le `.zip`.
3. Notez le **Username** et le **Password** affichés sur cette page. Ce ne sont pas l'e-mail et le mot de passe du compte.
4. Dans GhostLink, cliquez sur **Importer un profil**, puis choisissez le `.zip`.
5. Entrez le Username et le Password de l'appareil.

Un seul profil suffit : tous les pays et toutes les villes deviennent accessibles.

### Au quotidien

| Action | Comment |
|---|---|
| Se connecter / se déconnecter | Gros bouton rond |
| Choisir un pays | Double-clic sur le pays |
| Choisir une ville | Flèche **›** à droite du pays, puis double-clic sur la ville |
| Favoris | Étoile **★**, puis filtre **★ Favoris** |
| Identifiants, paramètres | Menu **⋮** en haut à droite |

La carte du haut affiche l'état, l'adresse IP publique, la localisation et la durée de connexion.

Paramètres disponibles :

- **Protection IPv6** : bloque l'IPv6 pendant la connexion, pour éviter qu'il sorte hors du VPN.
- **Connexion au démarrage**.
- **Rester dans la barre système** à la fermeture de la fenêtre.
- **Notifications**.

### Limites

- Pas de « kill switch » : si le tunnel tombe, le trafic IPv4 repasse par la connexion normale.
- La liste des villes vient de l'outil officiel `cyberghostvpn`. Sans lui, seul le choix par pays est disponible.
- Sous GNOME, l'icône de barre système demande l'extension AppIndicator.

---

## Le code

C++17, Qt 6 (Widgets, Network), CMake.

### Organisation

```
src/
├── main.cpp               lancement, instance unique, thème
├── core/                  logique pure, sans interface, testée
│   ├── Countries          codes pays, noms, drapeaux
│   ├── Locations          pays / ville, noms des serveurs CyberGhost
│   ├── NmParse            lecture de la sortie de nmcli
│   └── Ovpn               vérification des profils OpenVPN importés
├── services/              accès au système
│   ├── NmController       commandes nmcli (import, connexion, réglages)
│   ├── CgCatalog          liste des villes et serveurs via cyberghostvpn
│   └── PublicIpService    IP publique et localisation
├── app/                   état de l'application
│   ├── Settings           préférences et favoris enregistrés
│   ├── Autostart          démarrage dans la barre système à la connexion
│   └── ConnectionManager  état du VPN, choix du serveur, connexion
└── ui/                    interface
    ├── MainWindow         assemble les éléments
    ├── StatusCard         bouton, état, IP, durée
    ├── LocationList       liste pays / villes, recherche, favoris
    ├── LocationRow        une ligne de la liste
    ├── PowerButton        bouton rond animé
    ├── TrayController     barre système et notifications
    ├── CredentialsDialog, SettingsDialog, DialogParts
    └── Theme, AppIcon, Html   couleurs, icône, petits utilitaires
tests/test_core.cpp        tests unitaires de core/
data/                      lanceur (.desktop) et icône
```

Les dépendances vont dans un seul sens : `ui` → `app` → `services` → `core`.

### Fonctionnement

- **Import** : le `.zip` est vérifié (fichiers attendus, aucun script ni plugin OpenVPN), copié dans `~/.local/share/ghostlink/profiles/` en droits 600, puis importé dans NetworkManager.
- **Changement de lieu** : les certificats sont les mêmes pour tous les serveurs. GhostLink change seulement l'adresse du serveur dans le profil, puis active la connexion.
  - pays : `87-1-<code>.cg-dialup.net`
  - ville : serveur le moins chargé, donné par `cyberghostvpn --country-code <code> --city <ville>`
- **Suivi** : l'état de la connexion est relu toutes les 2 secondes avec `nmcli`.

### Compiler et tester

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure
./build/ghostlink
```

Capture de la fenêtre sans interaction :

```bash
GHOSTLINK_SCREENSHOT=capture.png ./build/ghostlink
```
