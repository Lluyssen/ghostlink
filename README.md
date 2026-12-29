# GhostLink

Interface graphique Linux (C++ / Qt 6) pour se connecter à **CyberGhost VPN** avec les profils
OpenVPN de configuration manuelle, via NetworkManager.

> **Client non officiel.** GhostLink n'est ni affilié à CyberGhost S.A., ni approuvé par elle.
> « CyberGhost » est une marque de son propriétaire. Le projet utilise uniquement les profils
> OpenVPN que vous téléchargez vous-même dans votre espace client.

## Pourquoi

L'outil en ligne de commande officiel (`cyberghostvpn` 1.4.1) n'est validé que pour
Ubuntu 20.04 et 22.04. Sur Ubuntu 24.04, il s'arrête sans message après
« Downloading configuration ... ». GhostLink contourne le problème : il confie la connexion à
NetworkManager, qui gère déjà OpenVPN très bien, et ajoute une interface simple par-dessus.

## Fonctions

- Gros bouton de connexion avec état animé (non protégé / connexion / protégé) et chronomètre.
- IP publique et localisation affichées (via ipinfo.io).
- **Tous les pays CyberGhost** à partir d'un seul profil importé (pays vérifiés par DNS).
- **Choix de la ville** (flèche « › ») avec charge et nombre de serveurs ; GhostLink prend le
  serveur le moins chargé. Nécessite l'outil officiel `cyberghostvpn` installé et configuré
  (il liste les villes sans droits root).
- Recherche, favoris (pays et villes) et menu clic droit.
- Import en un clic du `.zip` (ou `.ovpn`) téléchargé sur CyberGhost.
- **Protection anti-fuite IPv6** : l'IPv6 est routé vers un trou noir tant que le VPN est actif.
- Icône dans la barre système, notifications, connexion automatique au lancement, instance unique.

## Installation (Ubuntu 22.04 / 24.04, Debian, Mint…)

```bash
git clone https://github.com/Lluyssen/ghostlink.git
cd ghostlink
./install.sh
```

Le script vérifie les dépendances (`qt6-base-dev`, `cmake`, `build-essential`, `unzip`,
`network-manager-openvpn`) et propose de les installer avec `apt`. Il compile, lance les tests,
puis installe GhostLink dans `~/.local` (aucun droit root nécessaire). Pour une installation
système : `PREFIX=/usr/local ./install.sh`.

Sur d'autres distributions, installez Qt 6 (Widgets, Network), CMake, un compilateur C++17, unzip
et le plugin OpenVPN de NetworkManager, puis lancez `./install.sh`.

## Utilisation

1. Dans votre espace CyberGhost, créez un appareil en **configuration manuelle**, choisissez
   **OpenVPN**, un pays et le protocole UDP, puis téléchargez le `.zip`.
2. Dans GhostLink : **+ Importer**, puis choisissez le `.zip`.
3. Saisissez le **nom d'utilisateur et le mot de passe affichés sur cette même page**.
   Attention : ce ne sont **pas** l'e-mail et le mot de passe de votre compte.
4. Cliquez sur le gros bouton.

Un seul profil suffit : double-cliquez sur un pays pour vous y connecter, ou ouvrez ses villes
avec « › ». Les certificats et identifiants restent les mêmes, GhostLink change seulement le
serveur du profil. Les profils déjà présents dans NetworkManager vers un serveur
`*.cg-dialup.net` sont détectés automatiquement.

## Sécurité

- Avant import, chaque profil est contrôlé : toute directive capable d'exécuter un programme
  (`up`, `down`, `plugin`, `tls-verify`…) entraîne un refus, les lignes `script-security` sont
  retirées, et les chemins de certificats doivent être de simples noms de fichiers. Les archives
  contenant des chemins (`../`, dossiers) ou des fichiers inattendus sont refusées.
- Les copies des certificats sont rangées dans `~/.local/share/ghostlink/profiles/`, lisibles par
  vous seul (droits 600).
- Le mot de passe VPN est stocké par NetworkManager (`/etc/NetworkManager/system-connections`,
  lisible par root uniquement). Au moment de l'enregistrement, il est passé brièvement en argument
  à `nmcli`.
- GhostLink ne fournit pas de « kill switch » complet : si le tunnel tombe, le trafic IPv4
  repasse par votre connexion normale.

## Développement

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/ghostlink
```

Capture de la fenêtre pour vérifier le rendu (se lance à côté d'une instance ouverte) :

```bash
GHOSTLINK_SCREENSHOT=/tmp/shot.png ./build/ghostlink
GHOSTLINK_SCREENSHOT=/tmp/villes.png GHOSTLINK_SCREENSHOT_CITIES=FR ./build/ghostlink
```

Organisation :

| Dossier | Contenu |
|---|---|
| `src/core/` | Logique sans interface : analyse `nmcli`, validation des profils, pays (testée) |
| `src/ui/` | Fenêtre Qt, bouton animé, dialogues, pilotage asynchrone de `nmcli` |
| `tests/` | Tests unitaires Qt Test |
| `data/` | Icône et lanceur `.desktop` |

## Désinstallation

```bash
./uninstall.sh          # retire le programme
./uninstall.sh --purge  # retire aussi les réglages et les copies des profils
```

## Licence

MIT — voir [LICENSE](LICENSE).
