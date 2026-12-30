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

Ensuite, ouvrez le menu des applications et tapez les premières lettres de **GhostLink**, **CyberGhost**, **cyber** ou **VPN** (les fautes courantes comme *gostlink* ou *cybergost* marchent aussi) : GhostLink apparaît et se lance sans terminal.

Pour le garder dans le dock : clic droit sur son icône, puis **Épingler au dock**.

### Icône dans la barre du haut

L'installation lance GhostLink à chaque ouverture de session, réduit dans la barre du haut :

- icône **grise** : VPN coupé ;
- icône **turquoise** : VPN actif ;
- clic : ouvre ou cache la fenêtre ;
- clic droit : **Se connecter** / **Se déconnecter**, **Quitter**.

Fermer la fenêtre ne quitte pas l'application : elle reste dans la barre. Pour quitter, menu **⋮** puis **Quitter**.

Pour ne pas démarrer à l'ouverture de session : décochez l'option dans les paramètres, ou

```bash
AUTOSTART=0 ./install.sh          # à l'installation
ghostlink --disable-autostart     # après coup
ghostlink --enable-autostart      # pour le remettre
```

Sous GNOME, l'icône demande l'extension AppIndicator (active par défaut sur Ubuntu).

Pour désinstaller :

```bash
./uninstall.sh          # garde vos réglages (retire aussi le démarrage automatique)
./uninstall.sh --purge  # supprime aussi réglages et profils
```

### Premier lancement

1. Sur le site CyberGhost, ouvrez votre compte, puis la configuration manuelle d'un appareil (**Configure device**).
2. Choisissez **OpenVPN**, protocole **UDP**, n'importe quel pays, et téléchargez le `.zip`.
3. Notez le **Username** et le **Password** affichés sur cette page. Ce ne sont pas l'e-mail et le mot de passe du compte.
4. Dans GhostLink, cliquez sur **Importer un profil**, puis choisissez le `.zip`.
5. Entrez le Username et le Password de l'appareil.

Un seul profil suffit : tous les pays et toutes les villes deviennent accessibles.

### Enregistrer les identifiants une fois pour toutes

Les identifiants à utiliser sont toujours ceux de l'appareil (**Username** et **Password** de la page CyberGhost *Configure device*), jamais l'e-mail et le mot de passe du compte.

Si GhostLink affiche `vpn.secret.password not given in passwd-file and nmcli cannot ask without '--ask' option`, le mot de passe n'est pas enregistré dans le profil. Enregistrez-le une fois, de l'une de ces deux façons :

**Dans GhostLink** (le plus simple) : menu **⋮**, puis **Identifiants VPN…**, entrez le Username et le Password de l'appareil, puis **Enregistrer**. GhostLink ouvre aussi cette fenêtre tout seul quand le mot de passe manque.

**Dans les paramètres d'Ubuntu** :

1. Ouvrez **Paramètres**, puis **Réseau**.
2. Dans la section **VPN**, cliquez sur la roue dentée du profil CyberGhost.
3. Dans l'onglet **Identité**, mettez le Username de l'appareil.
4. Cliquez sur l'icône dans le champ mot de passe et choisissez **Enregistrer le mot de passe pour tous les utilisateurs**.
5. Tapez le Password de l'appareil, puis **Appliquer**.

Le mot de passe est alors gardé dans le profil NetworkManager, un fichier lisible seulement par root, et n'est plus demandé.

### Connexion automatique au démarrage

Dans GhostLink, menu **⋮**, puis **Paramètres**, cochez :

- **Se connecter au dernier serveur au lancement** ;
- **Afficher l'icône dans la barre système dès l'ouverture de session**.

À chaque démarrage du PC, GhostLink se lance dans la barre du haut et se connecte tout seul au dernier lieu utilisé.

### Au quotidien

| Action | Comment |
|---|---|
| Se connecter / se déconnecter | Gros bouton rond |
| Choisir un pays | Double-clic sur le pays |
| Choisir une ville | Flèche **›** à droite du pays, puis double-clic sur la ville |
| Favoris | Étoile **★**, puis filtre **★ Favoris** |
| Identifiants, paramètres | Menu **⋮** en haut à droite |

La carte du haut affiche l'état, l'adresse IP publique vue sur Internet, sa localisation et la durée de connexion. L'adresse est mise à jour 2 à 3 secondes après chaque connexion ou déconnexion.

Paramètres disponibles :

- **Protection IPv6** : bloque l'IPv6 pendant la connexion, pour éviter qu'il sorte hors du VPN.
- **Connexion au démarrage** : se connecte au dernier lieu utilisé.
- **Icône à l'ouverture de session** : démarre GhostLink dans la barre du haut.
- **Rester dans la barre système** à la fermeture de la fenêtre.
- **Notifications** de connexion et de déconnexion.

### Limites

- Pas de « kill switch » : si le tunnel tombe, le trafic IPv4 repasse par la connexion normale.
- La liste des villes vient de l'outil officiel `cyberghostvpn`. Sans lui, seul le choix par pays est disponible.
- L'adresse IP vient de `ipinfo.io`, ou de `api.ipify.org` en secours (sans la ville).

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
│   └── PublicIpService    IP publique et localisation (ipinfo.io, secours ipify)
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
- **IP publique** : demandée 1,5 s après chaque changement d'état, sur une connexion neuve (la route change avec le tunnel), avec 4 essais au plus.
- **Démarrage automatique** : fichier `~/.config/autostart/io.github.lluyssen.GhostLink.desktop`, qui lance `ghostlink --hidden`.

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
