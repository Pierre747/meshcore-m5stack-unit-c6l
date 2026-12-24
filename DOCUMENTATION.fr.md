# MeshCore pour M5Stack Unit C6L : documentation

*[English version](DOCUMENTATION.md)*

Tout sur le firmware communautaire MeshCore pour le [M5Stack Unit C6L](https://docs.m5stack.com/en/unit/Unit_C6L) : installation, menus de l'écran OLED, réglages radio, connexions USB, Wi-Fi et Grove, sauvegarde, architecture et compilation.

Un **overlay** (fichiers ajoutés par-dessus MeshCore) et un **firmware compagnon hybride précompilé** pour l'Unit C6L (ESP32-C6 + SX1262), basés sur [MeshCore](https://github.com/meshcore-dev/MeshCore). Une seule image gère **BLE + USB + Wi-Fi + Grove** (choix du Mode sur l'écran OLED). Ce dépôt ne contient **pas** le code source de MeshCore.

> [!NOTE]
> Projet communautaire, **pas** une version officielle de MeshCore ni de M5Stack. Version de MeshCore utilisée : **`companion-v1.19.0`** (voir [`COMPAT.json`](COMPAT.json)). Une version plus récente de MeshCore peut casser les patchs.

> [!TIP]
> **Le plus simple pour installer ou mettre à jour :** ouvre **<https://pierre747.github.io/meshcore-m5stack-unit-c6l/>** dans Chrome ou Edge (Windows, macOS, Linux, ChromeOS), branche le C6L en USB et clique sur **Mettre à jour**. Rien à installer sur l'ordinateur.

## Installation et mise à jour

### Web Flasher

**<https://pierre747.github.io/meshcore-m5stack-unit-c6l/>**

1. Branche le C6L avec un câble USB **de données** (beaucoup de câbles ne font que la charge).
2. La dernière version stable est affichée (active **Anciennes versions** pour revenir à une version précédente), puis clique sur **Mettre à jour** ou **Installation complète**.
3. Sélectionne le port série dans la fenêtre du navigateur.
4. Attends le message de réussite. Ne débranche pas pendant l'écriture.

Aucun bouton à presser : le flasher passe lui-même le C6L en mode flash par l'USB, puis le redémarre à la fin.

Fonctionne dans les navigateurs Chromium sur ordinateur (Chrome, Edge, Opera…), car il faut [Web Serial](https://developer.mozilla.org/docs/Web/API/Web_Serial_API). Firefox, Safari et les téléphones ne sont pas pris en charge. L'ESP32-C6 utilise son port USB natif : aucun pilote n'est nécessaire sous Windows ou macOS.

**Dépannage (mode flash) :** si le port n'apparaît pas ou si le C6L ne répond pas (par exemple après un firmware planté), reste appuyé **3 secondes** sur le bouton **Reset**, à gauche, jusqu'à ce que la LED (la petite fente à droite du port Grove) passe du vert au rouge, puis réessaie. Le flasher te le propose tout seul si la connexion échoue. Dans ce mode, le C6L reste en mode flash après l'écriture : appuie brièvement sur **Reset** pour le démarrer. Sous Linux, ton utilisateur doit peut-être faire partie du groupe `dialout`.

### Mise à jour ou installation complète

| | **Mettre à jour** | **Installation complète / Récupération** |
|---|---|---|
| Image | application seule (`…-vX.Y.Z.bin`) | image complète (`…-vX.Y.Z-merged.bin`) |
| Adresse | `0x10000` | `0x0` |
| Efface | seulement la zone de l'application réécrite | **toute la mémoire flash** d'abord |
| Garde l'identité, les contacts, les canaux, les réglages | **oui** | **non** |
| Quand | mises à jour normales, retour à une version précédente avec la même table de partitions | première installation, autre firmware sur l'appareil, appareil bloqué, changement de table de partitions |

Vérifications faites par le Web Flasher avant d'écrire quoi que ce soit :

- le fichier téléchargé correspond au SHA-256 et à la taille publiés dans `releases.json` ;
- le fichier est une image ESP compilée pour l'ESP32-C6 ;
- la puce branchée est un ESP32-C6 avec au moins 4 Mo de flash (le C6L en a 16) ;
- **mise à jour uniquement :** la table de partitions lue sur l'appareil est identique à celle du firmware et l'application tient dans `app0`, sinon la mise à jour est refusée et l'installation complète est proposée ;
- **installation complète uniquement :** une confirmation explicite est demandée.

Après l'écriture, le flasher demande à la puce le MD5 de la zone écrite et le compare au MD5 attendu.

> [!WARNING]
> L'installation complète efface la **clé privée** de ton nœud (son identité). Exporte-la d'abord depuis l'application MeshCore si tu veux garder la même identité (voir [Sauvegarde et récupération](#sauvegarde-et-récupération)).

### Téléchargements / Releases

Chaque [Release GitHub](https://github.com/Pierre747/meshcore-m5stack-unit-c6l/releases) contient :

| Fichier | Utilisation |
|------|-----|
| `m5stack_unit_c6l_companion-vX.Y.Z.bin` | Mise à jour de l'application à `0x10000` |
| `m5stack_unit_c6l_companion-vX.Y.Z-merged.bin` | Flash complet à `0x0` (bootloader + table de partitions + application) |
| `firmware-metadata.json` | Version, commit, date de compilation, version de MeshCore, SHA-256 des deux images |

Les images de la version actuelle sont aussi enregistrées dans [`firmware/`](firmware/) pour le script de flash. Les versions marquées *pre-release* sur GitHub sont des versions de test : elles sont masquées dans le Web Flasher. Les testeurs peuvent les voir dans un canal **Bêta** en ajoutant `?beta` à l'adresse : <https://pierre747.github.io/meshcore-m5stack-unit-c6l/?beta>.

### Prérequis (ligne de commande)

Seulement si tu n'utilises pas le Web Flasher :

- `git`
- [`esptool`](https://docs.espressif.com/projects/esptool/) (s'il manque, `./scripts/flash.sh` affiche comment l'installer avec `brew` / `apt` / `pipx` ; il ne lance jamais `sudo` lui-même)
- un câble USB **de données**
- pour recompiler seulement : `python3` + PlatformIO (`pio`)

### Flasher avec le script

<!-- os-tabs -->
**Windows** (PowerShell)

```powershell
# flash.sh est un script bash : il ne fonctionne pas dans PowerShell.
# Récupère les fichiers du firmware, puis utilise le Web Flasher (Chrome / Edge)
# ou les commandes esptool ci-dessous (onglet Windows).
# Si git manque : winget install --id Git.Git -e
git clone https://github.com/Pierre747/meshcore-m5stack-unit-c6l.git
cd meshcore-m5stack-unit-c6l
```

**macOS** (Terminal, zsh)

```zsh
git clone https://github.com/Pierre747/meshcore-m5stack-unit-c6l.git
cd meshcore-m5stack-unit-c6l
./scripts/flash.sh
```

**Linux** (bash)

```bash
git clone https://github.com/Pierre747/meshcore-m5stack-unit-c6l.git
cd meshcore-m5stack-unit-c6l
./scripts/flash.sh
```
<!-- /os-tabs -->

Menu :

- **[1] Update** : application seule à `0x10000`
- **[2] Full flash** : effacement, puis image complète à `0x0`
- **[3] Erase only** : effacement seul

Le script flashe les images présentes dans `firmware/`. Il fonctionne sous Linux et macOS (bash). Sous Windows, utilise le Web Flasher ou les commandes esptool ci-dessous.

### Flasher à la main avec esptool

Ajoute toujours `--chip esp32c6 --flash-mode dio --flash-freq 80m --flash-size 4MB`. Remplace le port des exemples (`COM5`, `/dev/cu.usbmodem1101`, `/dev/ttyACM0`) par le tien et `vX.Y.Z` par la version. Lance les commandes depuis le dossier du dépôt cloné.

<!-- os-tabs -->
**Windows** (PowerShell)

```powershell
# Installer esptool une fois (nécessite Python de python.org)
py -m pip install --user esptool

# Lister les ports série (ex. COM5)
[System.IO.Ports.SerialPort]::GetPortNames()

# Tout effacer
py -m esptool --chip esp32c6 -p COM5 erase-flash

# Installation complète (image complète)
py -m esptool --chip esp32c6 -p COM5 write-flash `
  --flash-mode dio --flash-freq 80m --flash-size 4MB `
  0x0 firmware\m5stack_unit_c6l_companion-vX.Y.Z-merged.bin

# Mise à jour de l'application seule (garde les données)
py -m esptool --chip esp32c6 -p COM5 write-flash `
  --flash-mode dio --flash-freq 80m --flash-size 4MB `
  0x10000 firmware\m5stack_unit_c6l_companion-vX.Y.Z.bin
```

**macOS** (Terminal, zsh)

```zsh
# Installer esptool une fois (Homebrew)
brew install esptool

# Lister les ports série (ex. /dev/cu.usbmodem1101)
ls /dev/cu.usbmodem* /dev/cu.usbserial*

# Tout effacer
esptool --chip esp32c6 -p /dev/cu.usbmodem1101 erase-flash

# Installation complète (image complète)
esptool --chip esp32c6 -p /dev/cu.usbmodem1101 write-flash \
  --flash-mode dio --flash-freq 80m --flash-size 4MB \
  0x0 firmware/m5stack_unit_c6l_companion-vX.Y.Z-merged.bin

# Mise à jour de l'application seule (garde les données)
esptool --chip esp32c6 -p /dev/cu.usbmodem1101 write-flash \
  --flash-mode dio --flash-freq 80m --flash-size 4MB \
  0x10000 firmware/m5stack_unit_c6l_companion-vX.Y.Z.bin
```

**Linux** (bash)

```bash
# Installer esptool une fois (Debian / Ubuntu : d'abord sudo apt install pipx)
pipx install esptool
# Autoriser ton utilisateur à ouvrir les ports série (une fois, puis se déconnecter et se reconnecter)
sudo usermod -aG dialout "$USER"

# Lister les ports série (ex. /dev/ttyACM0)
ls /dev/ttyACM* /dev/ttyUSB*

# Tout effacer
esptool --chip esp32c6 -p /dev/ttyACM0 erase-flash

# Installation complète (image complète)
esptool --chip esp32c6 -p /dev/ttyACM0 write-flash \
  --flash-mode dio --flash-freq 80m --flash-size 4MB \
  0x0 firmware/m5stack_unit_c6l_companion-vX.Y.Z-merged.bin

# Mise à jour de l'application seule (garde les données)
esptool --chip esp32c6 -p /dev/ttyACM0 write-flash \
  --flash-mode dio --flash-freq 80m --flash-size 4MB \
  0x10000 firmware/m5stack_unit_c6l_companion-vX.Y.Z.bin
```
<!-- /os-tabs -->

Si l'appareil redémarre en boucle après une mise à jour de l'application seule, flashe l'image **complète** à `0x0`.

## Présentation

Un firmware **compagnon hybride** pour l'Unit C6L : une seule image avec **BLE + USB + Wi-Fi** (choix du Mode sur l'écran OLED), basée sur [MeshCore](https://github.com/meshcore-dev/MeshCore) (MIT), avec une interface complète pour l'écran OLED de 64×48 et son unique bouton.

Seul le rôle compagnon est compilé et publié. La variante contient aussi des environnements PlatformIO répéteur, serveur de salon (room server) et capteur, mais ils ne sont ni publiés ni testés ici.

À notre connaissance, c'était la première interface OLED compagnon pour l'Unit C6L sous MeshCore.

## Caractéristiques matérielles

| Élément | Détails |
|------|---------|
| Microcontrôleur | ESP32-C6 (RISC-V, Wi-Fi 6, BLE 5), USB-Serial/JTAG natif |
| Flash | 16 Mo sur le module (ID flash `0x184020`) ; le firmware utilise une table de 4 Mo. Mode DIO (le mode QIO redémarre en boucle sur ce module) |
| LoRa | SX1262, SPI SCLK 20 / MISO 22 / MOSI 21 / NSS 23, DIO1 7, BUSY 19, DIO2 comme commutateur RF, TCXO 3,0 V, 22 dBm max, gain RX renforcé |
| Extenseur d'E/S | PI4IO en I²C `0x43` (SDA 10 / SCL 8) : P0 bouton (actif à l'état bas), P5 activation du LNA, P6 commutateur d'antenne, P7 reset LoRa |
| Écran | SSD1306 64×48 monochrome en SPI (CS 6, DC 18, RST 15), tourné de 180° |
| Autres | NeoPixel sur GPIO 2 (indique l'émission et le trafic USB), buzzer sur GPIO 11 |
| Grove PORT.A | HY2.0-4P : GND, 5 V, GPIO 5 (jaune, UART TX), GPIO 4 (blanc, UART RX) ; logique 3,3 V |

Les broches viennent de [`overlay/variants/m5stack_unit_c6l/platformio.ini`](overlay/variants/m5stack_unit_c6l/platformio.ini) et de [`M5StackUnitC6LBoard.h`](overlay/variants/m5stack_unit_c6l/M5StackUnitC6LBoard.h). MeshCore 1.19 a sa propre variante `m5stack_unit_c6l` avec d'autres broches ; cet overlay la remplace.

Documentation officielle du matériel : [M5Stack Unit C6L](https://docs.m5stack.com/en/unit/Unit_C6L).

## Interface OLED

L'écran est un SSD1306 monochrome en SPI (64×48). L'interface utilise des polices proportionnelles (Helvetica 8 normale et grasse, chiffres Spleen, Tom Thumb pour les petites étiquettes), des icônes 16×16 et de petites animations : la pastille de sélection glisse d'une ligne à l'autre, l'accueil est un carrousel d'icônes, et un bandeau descend du haut de l'écran quand un message arrive.

### Premier démarrage

Aide sur les gestes → préréglage radio → Mode (par défaut **USB**) → annonce locale discrète → redémarrage → carrousel d'accueil.

Le préréglage choisi au premier démarrage règle aussi un hash de chemin sur 2 octets. Tout peut être changé ensuite dans Settings.

### Gestes du bouton

| Geste | Action |
|---------|--------|
| Appui court | élément suivant |
| Double clic | sélectionner / entrer |
| Appui long | retour (l'écran glisse en environ 1 s ; relâcher avant annule) |
| Triple clic | mode discret (coupe le buzzer et la LED) |

### Écrans et menus

Accueil (carrousel d'icônes) : **Messages · Contacts · Nearby · Settings**. La barre d'état montre la liaison (BLE / USB / WiFi / Grove ; l'icône clignote tant que le BLE ou le Wi-Fi attend l'application) et une enveloppe avec le nombre de conversations non lues.

- **Messages** : les plus récents en premier, avec l'âge de chaque conversation. Un message s'ouvre dans une bulle : un clic le fait défiler, un double clic ouvre les réponses rapides (par ex. *On my way*, *Please find me* ; messages directs seulement).
- **Contacts** : les favoris (★), puis **Others** (avec *Erase list*). Un contact affiche Favorite on/off, la clé, la route et le GPS.
- **Nearby** :
  - **Discover** : envoie une demande en direct (sans relais) ; les répéteurs à portée répondent en 5 s et s'affichent avec le SNR de leur réponse (double clic pour le SNR aller/retour).
  - **Advert** : annonce ton nœud, en **Local** (portée directe seulement) ou en **Flood** (relayé par les répéteurs).
  - **Heard** : les compagnons entendus récemment, les nouveaux en premier ; un double clic en ajoute un à tes contacts.
- **Settings** :
  - **Radio** : Preset · Repeat · Path hash
  - **Connection** : Mode (BLE / USB / WiFi / Grove) · Bluetooth (Pair now : visible + PIN · Unpair all : oublier les appairages · BLE info : diagnostic) · état WiFi · USB debug
  - **Device** : About (identifiant du nœud, contacts, fréquence, PIN ou IP, RAM libre) · Saver (économiseur on/off ; sur off, l'écran s'éteint après 30 s) · Reset all (remise à zéro)
  - **Sound** : On · Messages · Off (voir plus bas)

L'écran d'appairage Bluetooth affiche le PIN en gros chiffres et reste allumé (pas de mise en veille) jusqu'à ce que le téléphone soit appairé.

Les menus de l'appareil sont en anglais.

| Messages | Message | Settings | About |
|:---:|:---:|:---:|:---:|
| <img src="docs/assets/ux/messages.png" alt="Messages" width="128" /> | <img src="docs/assets/ux/message.png" alt="Message" width="128" /> | <img src="docs/assets/ux/settings.png" alt="Settings" width="128" /> | <img src="docs/assets/ux/about.png" alt="About" width="128" /> |

| Mode au premier démarrage | Nearby | Advert : Local / Flood | Discover |
|:---:|:---:|:---:|:---:|
| <img src="docs/assets/ux/mode.png" alt="Mode" width="128" /> | <img src="docs/assets/ux/nearby.png" alt="Nearby" width="128" /> | <img src="docs/assets/ux/advert-pick.png" alt="Advert pick" width="128" /> | <img src="docs/assets/ux/discover.png" alt="Discover" width="128" /> |

Tous les écrans et animations de cette page sont dessinés par le code du firmware lui-même (thème compilé sur PC avec Adafruit GFX), en 1 bit, agrandis sans lissage. Le cyan sert seulement à la lisibilité ici ; sur l'appareil, c'est blanc sur noir. Pour les régénérer : [`scripts/ux-captures/render.sh`](scripts/ux-captures/render.sh).

### Animations

Quand l'application (appli MeshCore, ou un hôte Grove comme la Tab5) envoie un advert ou un discover, le C6L se réveille et joue une petite animation : des ondes qui s'éloignent pour un advert, un radar avec un point par réponse pour un discover. Chacune se termine par une coche (ou une croix si aucun répéteur n'a répondu), puis l'écran précédent revient tout seul. Quand l'application envoie un message, une enveloppe s'envole et l'écran affiche **Sent** avec le contact ou le canal, une seule fois par message (les renvois de l'appli ne la rejouent pas). Un clic ferme ces animations. Un **Discover** ou un **Advert** lancé depuis le C6L lui-même se termine de la même façon.

| Démarrage | Carrousel d'accueil | Pastille de sélection | Nouveau message |
|:---:|:---:|:---:|:---:|
| <img src="docs/assets/ux/anim-boot.gif" alt="Boot" width="128" /> | <img src="docs/assets/ux/anim-menu.gif" alt="Menu" width="128" /> | <img src="docs/assets/ux/anim-list.gif" alt="List" width="128" /> | <img src="docs/assets/ux/anim-toast.gif" alt="Toast" width="128" /> |

| Advert (Local) | Advert (Flood) | Discover | Discover sans réponse |
|:---:|:---:|:---:|:---:|
| <img src="docs/assets/ux/anim-advert-local.gif" alt="Advert local" width="128" /> | <img src="docs/assets/ux/anim-advert-flood.gif" alt="Advert flood" width="128" /> | <img src="docs/assets/ux/anim-discover.gif" alt="Discover" width="128" /> | <img src="docs/assets/ux/anim-discover-none.gif" alt="Discover no reply" width="128" /> |

| Message envoyé | Appairage Bluetooth |
|:---:|:---:|
| <img src="docs/assets/ux/anim-sent.gif" alt="Sent" width="128" /> | <img src="docs/assets/ux/anim-pairing.gif" alt="Pairing" width="128" /> |

### Économiseur d'écran et sons

Après environ 30 s sans action, un économiseur d'écran prend le relais : **Constellation**, un petit réseau de nœuds qui dérivent, reliés en pointillés, avec un paquet qui saute de l'un à l'autre. Tout bouge, donc aucun pixel ne marque. Après 10 minutes d'économiseur, l'écran s'éteint complètement. Un clic sur l'économiseur ou sur l'écran éteint ne fait que le réveiller. Pour le couper : **Settings → Device → Saver** (l'écran s'éteint alors directement après 30 s).

<img src="docs/assets/ux/anim-screensaver.gif" alt="Constellation" width="192" />

**Settings → Sound** choisit ce que joue le buzzer : **On** (tout : démarrage, alertes de message, clics du bouton), **Messages** (seulement les alertes de message) ou **Off**.

## Configuration radio

Le préréglage par défaut est **US/Canada recommandé** (910,525 MHz, SF7, BW 62,5 kHz, CR 5). Choisis ta région au premier démarrage, ou plus tard dans **Settings → Radio → Preset**, ou depuis l'application MeshCore. Tout ton réseau maillé doit utiliser les mêmes réglages.

<details>
<summary>Préréglages intégrés (depuis <code>RadioPresets.h</code>)</summary>

| Nom | Fréq. (MHz) | SF | BW (kHz) | CR | Path hash |
|-------|-----------:|---:|---------:|---:|:---------:|
| US/CA Rec | 910.525 | 7 | 62.5 | 5 | inchangé |
| EU/UK Narr | 869.618 | 8 | 62.5 | 8 | inchangé |
| EU/UK Old | 869.525 | 11 | 250 | 5 | inchangé |
| NL Narr | 869.618 | 7 | 62.5 | 5 | inchangé |
| HU 2B | 869.618 | 7 | 62.5 | 5 | 2 octets |
| CZ Narr | 869.432 | 7 | 62.5 | 5 | inchangé |
| CH | 869.618 | 8 | 62.5 | 8 | inchangé |
| AU | 915.800 | 10 | 250 | 5 | inchangé |
| AU Narr | 916.575 | 7 | 62.5 | 8 | inchangé |
| NZ Narr | 917.375 | 7 | 62.5 | 5 | 2 octets |
| EU433 LR | 433.650 | 11 | 250 | 5 | inchangé |
| EU433 Narr | 433.650 | 8 | 62.5 | 8 | inchangé |
| VN Narr | 920.250 | 8 | 62.5 | 5 | inchangé |

</details>

Autres réglages radio fixés à la compilation : puissance d'émission 22 dBm, limite de courant 140 mA, jusqu'à 350 contacts et 40 canaux de groupe, file d'attente hors ligne de 256 messages.

## Connexion USB

Le Mode **USB** fait passer la liaison compagnon MeshCore par le câble USB-C : pas d'appairage Bluetooth, pas de réseau Wi-Fi, et le C6L est alimenté par le même câble. C'est le **Mode par défaut** au premier démarrage.

1. Sur l'appareil : **Settings → Connection → Mode → USB** (l'appareil redémarre).
2. Branche le C6L à l'ordinateur, au téléphone ou à la tablette avec un câble USB **de données** (beaucoup de câbles ne font que la charge).
3. Connecte une application compagnon MeshCore en USB / série et choisis le port du C6L :

    - l'**application web MeshCore** dans Chrome ou Edge sur un ordinateur (choisis la connexion USB / série, puis le port) ;
    - l'**application MeshCore sur Android** avec un câble ou un adaptateur USB-C (OTG) ;
    - ou **meshcore-cli** depuis un terminal (commandes ci-dessous).

Aucun réglage série particulier n'est nécessaire (USB CDC, la vitesse est ignorée). Un seul programme peut ouvrir le port à la fois : ferme d'abord le Web Flasher, un moniteur série ou l'IDE Arduino.

<!-- os-tabs -->
**Windows** (PowerShell)

```powershell
# Installer meshcore-cli une fois (nécessite Python depuis python.org)
py -m pip install --user meshcore-cli

# Lister les ports série (par ex. COM5)
[System.IO.Ports.SerialPort]::GetPortNames()

# Afficher les infos du nœud, puis ouvrir la console interactive
py -m meshcore_cli -s COM5 infos
py -m meshcore_cli -s COM5
```

**macOS** (Terminal, zsh)

```zsh
# Installer meshcore-cli une fois (Homebrew)
brew install pipx && pipx ensurepath
pipx install meshcore-cli

# Lister les ports série (par ex. /dev/cu.usbmodem1101)
ls /dev/cu.usbmodem*

# Afficher les infos du nœud, puis ouvrir la console interactive
meshcli -s /dev/cu.usbmodem1101 infos
meshcli -s /dev/cu.usbmodem1101
```

**Linux** (bash)

```bash
# Installer meshcore-cli une fois (Debian / Ubuntu : sudo apt install pipx avant)
pipx install meshcore-cli
# Autoriser l'accès aux ports série (une fois, puis se reconnecter)
sudo usermod -aG dialout "$USER"

# Lister les ports série (par ex. /dev/ttyACM0)
ls /dev/ttyACM*

# Afficher les infos du nœud, puis ouvrir la console interactive
meshcli -s /dev/ttyACM0 infos
meshcli -s /dev/ttyACM0
```
<!-- /os-tabs -->

> [!TIP]
> Envie de l'USB **et** d'une autre liaison ? Laisse le Mode sur BLE, Wi-Fi ou Grove et active **Settings → Connection → USB debug** : la liaison compagnon USB reste alors active en parallèle.

## Configuration Wi-Fi

Depuis MeshCore 1.19, les identifiants Wi-Fi sont enregistrés dans les préférences du nœud : **pas besoin de recompiler** (les anciennes versions 1.17.1 demandaient de les intégrer à la compilation).

1. Connecte-toi avec l'application MeshCore (BLE ou USB), ouvre la **CLI** du compagnon (protocole d'application v14 ou plus) et tape :

   ```
   set wifi.ssid VotreReseau
   set wifi.pwd VotreMotDePasse
   ```

2. Sur l'appareil : **Settings → Connection → Mode → WiFi** (l'appareil redémarre ; le Mode active aussi `wifi.enabled`).
3. Ouvre **Settings → Connection → WiFi** pour lire `IP:port` (port TCP par défaut **5000**).
4. Connecte une application compagnon MeshCore en TCP à cette adresse.
5. Facultatif : **USB Debug** garde l'USB/CDC actif quand le Mode est BLE ou Wi-Fi.

Sans SSID enregistré, le Mode Wi-Fi affiche `no SSID`.

<details>
<summary>Facultatif : valeurs par défaut à la compilation</summary>

Utilisées seulement quand aucun SSID n'est enregistré. Ajoute-les à l'environnement compagnon dans `overlay/variants/m5stack_unit_c6l/platformio.ini`, puis [recompile](#recompiler-depuis-les-sources) :

```ini
-D WIFI_SSID='"VotreReseau"'
-D WIFI_PWD='"VotreMotDePasse"'
; facultatif : -D TCP_PORT=5000
```

> [!CAUTION]
> Ne publie jamais de vrais identifiants Wi-Fi, de clés privées ou de sauvegardes personnelles dans ce dépôt ou dans un fork.

</details>

## Port Grove (compagnon UART)

Le Mode **Grove** fait passer la liaison compagnon MeshCore par le port Grove HY2.0-4P (PORT.A) au lieu du BLE, de l'USB ou du Wi-Fi. Il est prévu pour un hôte comme une M5Stack Tab5, un autre ESP32 ou un Raspberry Pi, avec un logiciel qui parle le protocole compagnon MeshCore (les mêmes trames qu'en USB). L'application du téléphone se connecte toujours en BLE ou en Wi-Fi.

| Fil Grove | C6L | Côté hôte |
|------------|-----|-----------|
| Noir | GND | GND |
| Rouge | 5 V | 5 V |
| Jaune | GPIO 5 = **TX** | **RX** de l'hôte |
| Blanc | GPIO 4 = **RX** | **TX** de l'hôte |

> [!CAUTION]
> **⚠ IMPORTANT — SÉCURITÉ ÉLECTRIQUE**
>
> 🔌 **Les signaux UART sont en logique 3,3 V et ne tolèrent pas le 5 V.**
> Un microcontrôleur 5 V (par ex. Arduino Uno) nécessite un adaptateur de niveau.
>
> 🚫 **Ne branche pas l'USB-C en même temps lorsque l'Unit C6L est alimentée par le port Grove.**

- Réglages série : **115200 bauds, 8N1**, sans contrôle de flux.
- Avec une M5Stack Tab5, un câble Grove standard relie C6L G5 ↔ Tab5 G53 et C6L G4 ↔ Tab5 G54 : la Tab5 ouvre donc un UART avec RX = G53 et TX = G54 (au lieu de l'I²C prévu par défaut sur ce port).
- Pour l'activer : **Settings → Connection → Mode → Grove** (l'appareil redémarre). **USB Debug** garde quand même l'USB/CDC actif en parallèle.

## Sauvegarde et récupération

**Où sont tes données** (table de partitions `huge_app.csv`, identique dans toutes les versions jusqu'ici) :

| Partition | Adresse | Taille | Contenu | Touchée par la mise à jour | Touchée par l'installation complète |
|-----------|--------|------|---------|:---:|:---:|
| bootloader / table de partitions | `0x0` / `0x8000` | | code de démarrage, organisation | non | réécrite |
| `nvs` | `0x9000` | 20 Ko | réglages système (pile Wi-Fi/BLE) | non | effacée |
| `otadata` | `0xE000` | 8 Ko | choix de démarrage | non | effacée |
| `app0` | `0x10000` | 3 Mo | le firmware | **réécrite** | réécrite |
| `spiffs` | `0x310000` | 896 Ko | clé d'identité, contacts, canaux, préférences | non | effacée |
| `coredump` | `0x3F0000` | 64 Ko | rapports de plantage | non | effacée |

**Sauvegarder ton identité :** ce firmware active l'export et l'import de la clé privée (`ENABLE_PRIVATE_KEY_EXPORT`, `ENABLE_PRIVATE_KEY_IMPORT`). Utilise l'application MeshCore pour exporter la clé privée et garde-la en lieu sûr. Les contacts et les canaux peuvent être repartagés ou rajoutés depuis l'application.

**Récupérer un appareil qui ne démarre plus :** passe-le en mode flash (appui de 3 s sur **Reset**, côté gauche, la LED passe au rouge) et lance **Installation complète / Récupération** dans le Web Flasher, ou **[2] Full flash** dans le script. Importe ensuite ta clé privée depuis l'application.

**Réinitialiser sans reflasher :** **Settings → Device → Reset all** sur l'appareil.

**Bluetooth : l'application reste sur « Connexion en cours… »** (ni contacts, ni batterie affichés). Cause probable : le téléphone garde un ancien appairage que le C6L n'a plus. Les appairages sont dans `nvs`, que l'installation complète ou **Unpair all** efface. Refais l'appairage à zéro :

1. Ferme complètement l'application MeshCore.
2. Dans les réglages Bluetooth du téléphone, choisis **Oublier** (ou **Dissocier**) pour l'appareil `MeshCore-…`.
3. Sur le C6L : **Settings → Connection → Bluetooth → Unpair all**. Tes contacts et tes messages sont conservés.
4. **Settings → Connection → Bluetooth → Pair now**, puis connecte-toi depuis l'application et tape le PIN affiché à l'écran.

Vérifie ensuite que **Settings → Connection → Mode** est sur **BLE**. **Pair now** n'allume le Bluetooth que jusqu'au prochain redémarrage : dans un autre Mode, le C6L disparaît après un redémarrage ou une mise à jour. **Bluetooth → BLE info** doit afficher `BT:ok on`.

## Architecture du firmware

```
COMPAT.json            version de MeshCore utilisée + paramètres de flash
overlay/
  src/helpers/ui/      pilote SSD1306SPIDisplay (SSD1306 en SPI)
  variants/m5stack_unit_c6l/
    platformio.ini     environnements (le compagnon BLE+USB+WiFi est celui publié)
    M5StackUnitC6LBoard.h   extenseur PI4IO, bouton, LNA / commutateur RF, buzzer
    target.cpp/.h      objets radio et carte
    companion/         UITask + ui/ (navigation, thème, polices, icônes, gestes, préréglages, messages, LED)
patches/               petites modifications appliquées à MeshCore avec git apply
scripts/               setup-and-build.sh, flash.sh, build_site_data.py, build_docs_page.py, bdf2gfx.py, bdf_icons.py, ux-captures/
docs/                  le site du Web Flasher et cette documentation (GitHub Pages)
firmware/              images de la version actuelle pour flash.sh
```

**Compilation :** `setup-and-build.sh` clone MeshCore à la version indiquée dans `.build/MeshCore`, remplace la variante `m5stack_unit_c6l` d'origine par l'overlay (`rsync --delete`), applique `patches/` et compile `m5stack_unit_c6l_companion_radio_ble` avec `huge_app.csv` (un seul emplacement d'application de 3 Mo dans une table de 4 Mo ; l'image BLE + Wi-Fi fait environ 2,1 Mo. Le module a en réalité 16 Mo, donc une future table avec deux emplacements OTA tiendrait, mais il faudrait une installation complète une fois et des changements dans le firmware). La version intégrée s'écrit `vX.Y.Z-<commit de l'overlay>`.

**Publication (GitHub Actions) :** `release.yml` compile à chaque push et à chaque pull request. Sur un tag `v*`, il publie la Release avec les deux images et `firmware-metadata.json`, puis lance `pages.yml`.

**Web Flasher :** `pages.yml` lance `scripts/build_site_data.py`, qui télécharge les 10 dernières Releases, les vérifie (image ESP32-C6, l'image complète contient l'application, la table de partitions tient dans 4 Mo, l'application tient dans `app0`, la version intégrée correspond au tag, le SHA-256 correspond à `firmware-metadata.json` s'il existe) et écrit `docs/firmware/releases.json`. Le site statique (`docs/index.html`, `docs/css/`, `docs/js/`) lit ce fichier ; aucun numéro de version n'est écrit à la main. Le flash utilise une copie d'[esptool-js](https://github.com/espressif/esptool-js) (Apache-2.0) dans `docs/vendor/`. `pages.yml` génère aussi cette documentation avec `scripts/build_docs_page.py` à partir de `DOCUMENTATION.md` et `DOCUMENTATION.fr.md`.

Voir le site en local :

<!-- os-tabs -->
**Windows** (PowerShell)

```powershell
# Une fois : les paquets Python, et GitHub CLI connecté (gh auth login)
py -m pip install --user markdown==3.7 pymdown-extensions==10.12
py scripts\build_site_data.py --repo Pierre747/meshcore-m5stack-unit-c6l --out docs\firmware
py scripts\build_docs_page.py
py -m http.server -d docs 8000   # ouvrir http://localhost:8000 dans Chrome
```

**macOS** (Terminal, zsh)

```zsh
# Une fois : un environnement virtuel, et GitHub CLI connecté (gh auth login)
python3 -m venv .venv && source .venv/bin/activate
pip install markdown==3.7 pymdown-extensions==10.12
python3 scripts/build_site_data.py --repo Pierre747/meshcore-m5stack-unit-c6l --out docs/firmware
python3 scripts/build_docs_page.py
python3 -m http.server -d docs 8000   # ouvrir http://localhost:8000 dans Chrome
```

**Linux** (bash)

```bash
# Une fois : un environnement virtuel, et GitHub CLI connecté (gh auth login)
python3 -m venv .venv && source .venv/bin/activate
pip install markdown==3.7 pymdown-extensions==10.12
python3 scripts/build_site_data.py --repo Pierre747/meshcore-m5stack-unit-c6l --out docs/firmware
python3 scripts/build_docs_page.py
python3 -m http.server -d docs 8000   # ouvrir http://localhost:8000 dans Chrome
```
<!-- /os-tabs -->

## Comment il a été fait / ce qui a été utilisé

- PlatformIO + la base ESP32-C6 de MeshCore
- Variante dans `overlay/variants/m5stack_unit_c6l/` (extenseur PI4IO, modules de l'interface OLED)
- `SSD1306SPIDisplay` en SPI (Adafruit SSD1306 + GFX)
- Petits `patches/` pour les points d'accroche du compagnon : fonctions d'interface de MyMesh (favoris, réinitialisation), NeoPixel pour RX/TX et le trafic USB, include `esp_mac.h` pour le BLE
- Portage 1.19 : nouvelle API d'interface `MeshEventListener`, `ui_task` dans la variante, identifiants Wi-Fi dans NodePrefs
- **Non** utilisés : M5Unified, les bibliothèques graphiques de Meshtastic

## Pourquoi MeshCore n'est pas dans cet historique git

Cela garde le travail propre à la carte (et assisté par IA) séparé du code de MeshCore. On clone MeshCore à la version indiquée ; le script ajoute les fichiers de l'overlay et applique les patchs. On évite ainsi de maintenir un fork complet, et on voit tout de suite quand une nouvelle version de MeshCore demande d'adapter les patchs.

## Recompiler depuis les sources

<!-- os-tabs -->
**Windows** (PowerShell)

```powershell
# setup-and-build.sh a besoin de bash, rsync et PlatformIO : compile dans WSL (Ubuntu).
wsl --install -d Ubuntu   # une fois, en administrateur, puis redémarrer Windows
wsl                       # ouvre le terminal Ubuntu : suis ensuite l'onglet Linux
# Les images arrivent dans firmware/, accessible depuis Windows dans \\wsl$\Ubuntu\home\
```

**macOS** (Terminal, zsh)

```zsh
# Une fois : les outils (Homebrew) et le dépôt
brew install git python platformio
git clone https://github.com/Pierre747/meshcore-m5stack-unit-c6l.git
cd meshcore-m5stack-unit-c6l

./scripts/setup-and-build.sh
```

**Linux** (bash, aussi dans WSL)

```bash
# Une fois : les outils (Debian / Ubuntu) et le dépôt
sudo apt install -y git python3 rsync pipx
pipx install platformio && pipx ensurepath   # puis ouvrir un nouveau terminal
git clone https://github.com/Pierre747/meshcore-m5stack-unit-c6l.git
cd meshcore-m5stack-unit-c6l

./scripts/setup-and-build.sh
```
<!-- /os-tabs -->

Il faut `git`, `python3` et PlatformIO (`pio`) ; s'il manque un outil, le script explique comment l'installer. Le résultat va dans `firmware/` (et `out/`). Définis `FIRMWARE_VERSION=vX.Y.Z` pour choisir le nom des fichiers publiés.

Pour passer à une nouvelle version de MeshCore : change `meshcore_tag` dans `COMPAT.json`, recompile et corrige les patchs qui ne s'appliquent plus.

## Contribuer

- Ouvre une [issue](https://github.com/Pierre747/meshcore-m5stack-unit-c6l/issues) pour signaler un bug (indique la version affichée par le Web Flasher ou par `ver` dans la CLI, et ce que tu as fait).
- Les pull requests sont les bienvenues. Chaque PR est compilée automatiquement ; garde les modifications de MeshCore sous forme de petits patchs dans `patches/`.
- Pour publier une version : pousse un tag `vX.Y.Z` (ou crée-le dans l'interface GitHub). Marque-la *pre-release* pour en faire une version de test : elle n'apparaît alors que dans le canal Bêta caché du Web Flasher (`?beta` à la fin de l'adresse).

## Maintenance et communauté

L'auteur d'origine, Gilles Bolland, ne s'est pas engagé à une maintenance suivie et encourage les forks. Ce fork ([Pierre747/meshcore-m5stack-unit-c6l](https://github.com/Pierre747/meshcore-m5stack-unit-c6l)) porte le passage à MeshCore 1.19 et le Web Flasher. Il n'y a pas de feuille de route ni de délai de réponse garantis.

## Crédits et licence

- Portage de la carte, interface OLED et outils d'origine : **Gilles Bolland** ([gillesbolland/meshcore-m5stack-unit-c6l](https://github.com/gillesbolland/meshcore-m5stack-unit-c6l))
- Cet overlay : **MIT** ([LICENSE](LICENSE))
- MeshCore : **MIT**, © contributeurs de MeshCore, [meshcore-dev/MeshCore](https://github.com/meshcore-dev/MeshCore)
- esptool-js : **Apache-2.0**, © Espressif Systems ([docs/vendor/esptool-js/LICENSE](docs/vendor/esptool-js/LICENSE))
- Icônes : [Lucide](https://lucide.dev) (ISC)
- Matériel : [M5Stack Unit C6L](https://docs.m5stack.com/en/unit/Unit_C6L)

Projet non affilié à MeshCore, M5Stack ou Espressif.
