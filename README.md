<p align="center">
  <img src="docs/readme/hero.svg" alt="MeshCore for M5Stack Unit C6L" width="900">
</p>

<p align="center">
  <a href="https://github.com/Pierre747/meshcore-m5stack-unit-c6l/releases/latest"><img alt="Release" src="https://img.shields.io/github/v/release/Pierre747/meshcore-m5stack-unit-c6l?style=for-the-badge&color=22d3ee&label=firmware"></a>
  <img alt="MeshCore" src="https://img.shields.io/badge/MeshCore-1.19-a78bfa?style=for-the-badge">
  <a href="LICENSE"><img alt="License MIT" src="https://img.shields.io/badge/license-MIT-f472b6?style=for-the-badge"></a>
</p>

<p align="center"><b>English</b> · <a href="#-français">Français</a></p>

## 🇬🇧 English

<img src="docs/assets/unit-c6l-hero.png" alt="M5Stack Unit C6L" width="150" align="right">

**MeshCore for the M5Stack Unit C6L**: a tiny LoRa radio (ESP32-C6 + SX1262) that becomes an off-grid messenger for your phone or your Tab5.

- 📡 **One firmware, every link**: BLE, USB, Wi-Fi or Grove, chosen on the little screen.
- 🖥️ **A modern OLED interface**: icon carousel, smooth animations, messages, quick replies, Nearby (Discover / Advert / Heard), Constellation screensaver, sound settings.
- ⚡ **Installed from your browser** in one minute, nothing to install.

<br clear="right">

### ⚡ Install in 3 steps

<p align="center">
  <a href="https://pierre747.github.io/meshcore-m5stack-unit-c6l/"><img src="docs/readme/button-en.svg" alt="Open the Web Flasher" width="440"></a>
</p>

| | |
|:---:|---|
| **1** | Plug the C6L into your computer with a USB **data** cable. |
| **2** | Open the [Web Flasher](https://pierre747.github.io/meshcore-m5stack-unit-c6l/) (Chrome or Edge) and click **Update firmware**. |
| **3** | Pick the port. Done! |

<details>
<summary>🆘 C6L not detected?</summary>
<p>Hold the <b>Reset</b> button (left side) for <b>3 seconds</b>, until the LED turns from green to red, then try again. At the end, briefly press <b>Reset</b> to start it.</p>
<p align="center"><img src="docs/readme/dfu.svg" alt="Hold the left Reset button for 3 seconds" width="520"></p>
</details>

<details>
<summary>🖼️ What the Web Flasher looks like</summary>
<p align="center"><img src="docs/readme/flasher-en.png" alt="Web Flasher" width="700"></p>
</details>

> [!TIP]
> **Update firmware** keeps your contacts and keys. **Fresh install** erases everything: use it only for a first install or a rescue.

### 🔌 Plug it into a Tab5 (Grove)

<p align="center"><img src="docs/readme/grove.svg" alt="Grove cable between the C6L and the M5Stack Tab5" width="760"></p>

On the C6L: **Settings → Connection → Mode → Grove**. The link runs at 115200 baud.

> [!CAUTION]
> Grove signals are **3.3 V only**. Do not plug USB-C while the C6L is powered by the Grove cable.

### 📚 Want all the details?

Menus, radio settings, Wi-Fi, backup, building from source: everything is in the **[Documentation](https://pierre747.github.io/meshcore-m5stack-unit-c6l/documentation/)** (also readable [on GitHub](DOCUMENTATION.md)).

---

## 🇫🇷 Français

<img src="docs/assets/unit-c6l-hero.png" alt="M5Stack Unit C6L" width="150" align="right">

**MeshCore pour le M5Stack Unit C6L** : une petite radio LoRa (ESP32-C6 + SX1262) qui devient une messagerie hors réseau pour ton téléphone ou ta Tab5.

- 📡 **Un seul firmware, toutes les liaisons** : BLE, USB, Wi-Fi ou Grove, au choix sur le petit écran.
- 🖥️ **Une interface OLED moderne** : carrousel d'icônes, animations fluides, messages, réponses rapides, Nearby (Discover / Advert / Heard), économiseur Constellation, réglage des sons.
- ⚡ **Installé depuis le navigateur** en une minute, rien à installer.

<br clear="right">

### ⚡ Installer en 3 étapes

<p align="center">
  <a href="https://pierre747.github.io/meshcore-m5stack-unit-c6l/"><img src="docs/readme/button-fr.svg" alt="Ouvrir le Web Flasher" width="440"></a>
</p>

| | |
|:---:|---|
| **1** | Branche le C6L à l'ordinateur avec un câble USB **de données**. |
| **2** | Ouvre le [Web Flasher](https://pierre747.github.io/meshcore-m5stack-unit-c6l/) (Chrome ou Edge) et clique sur **Mettre à jour**. |
| **3** | Choisis le port. C'est fini ! |

<details>
<summary>🆘 C6L non détecté ?</summary>
<p>Reste appuyé <b>3 secondes</b> sur le bouton <b>Reset</b> (côté gauche), jusqu'à ce que la LED passe du vert au rouge, puis réessaie. À la fin, appuie brièvement sur <b>Reset</b> pour la démarrer.</p>
<p align="center"><img src="docs/readme/dfu.svg" alt="Rester appuyé 3 secondes sur le bouton Reset à gauche" width="520"></p>
</details>

<details>
<summary>🖼️ À quoi ressemble le Web Flasher</summary>
<p align="center"><img src="docs/readme/flasher-fr.png" alt="Web Flasher" width="700"></p>
</details>

> [!TIP]
> **Mettre à jour** garde tes contacts et tes clés. **Installation complète** efface tout : seulement pour une première installation ou un dépannage.

### 🔌 Le brancher sur une Tab5 (Grove)

<p align="center"><img src="docs/readme/grove.svg" alt="Câble Grove entre le C6L et la M5Stack Tab5" width="760"></p>

Sur le C6L : **Settings → Connection → Mode → Grove**. La liaison tourne à 115200 bauds.

> [!CAUTION]
> Les signaux Grove sont en **3,3 V uniquement**. Ne branche pas l'USB-C quand le C6L est alimenté par le câble Grove.

### 📚 Envie de tous les détails ?

Menus, réglages radio, Wi-Fi, sauvegarde, compilation : tout est dans la **[Documentation en français](https://pierre747.github.io/meshcore-m5stack-unit-c6l/documentation/fr/)** (aussi lisible [sur GitHub](DOCUMENTATION.fr.md)).

---

## ❤️ Credits · Crédits

- 🙏 Huge thanks to **[Gilles Bolland](https://github.com/gillesbolland)**, who created the original port and OLED interface: [gillesbolland/meshcore-m5stack-unit-c6l](https://github.com/gillesbolland/meshcore-m5stack-unit-c6l). Un grand merci à lui !
- 📡 [MeshCore](https://github.com/meshcore-dev/MeshCore) by the MeshCore contributors (MIT).
- 🔧 [esptool-js](https://github.com/espressif/esptool-js) by Espressif (Apache-2.0), icons by [Lucide](https://lucide.dev) (ISC).
- 📄 This project: [MIT licence](LICENSE).

<sub>Community project, not affiliated with MeshCore, M5Stack or Espressif. · Projet communautaire, non affilié à MeshCore, M5Stack ou Espressif.</sub>
