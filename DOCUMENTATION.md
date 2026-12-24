# MeshCore for M5Stack Unit C6L: documentation

*[Version française](DOCUMENTATION.fr.md)*

Everything about the community MeshCore firmware for the [M5Stack Unit C6L](https://docs.m5stack.com/en/unit/Unit_C6L): installation, OLED menus, radio settings, USB, Wi-Fi and Grove connections, backup, architecture and building from source.

Out-of-tree **overlay** and **prebuilt hybrid companion firmware** for the Unit C6L (ESP32-C6 + SX1262) on [MeshCore](https://github.com/meshcore-dev/MeshCore). One image does **BLE + USB + Wi-Fi + Grove** (pick the Mode on the OLED). This repository does **not** vendor MeshCore's source tree.

> [!NOTE]
> Community project, **not** an official MeshCore or M5Stack release. Pinned MeshCore tag: **`companion-v1.19.0`** (see [`COMPAT.json`](COMPAT.json)). A newer MeshCore may break the patches.

> [!TIP]
> **Easiest install / update:** open **<https://pierre747.github.io/meshcore-m5stack-unit-c6l/>** in Chrome or Edge (Windows, macOS, Linux, ChromeOS), plug the C6L over USB and click **Update firmware**. Nothing to install on your computer.

## Install and update

### Web flasher

**<https://pierre747.github.io/meshcore-m5stack-unit-c6l/>**

1. Connect the C6L with a USB **data** cable (many cables are charge-only).
2. The latest stable version is shown (switch on **Older versions** to go back to a previous one), then click **Update** or **Fresh install**.
3. Select the serial port in the browser prompt.
4. Wait for the success message. Do not unplug while it writes.

No button to press: the flasher puts the C6L in flash mode by itself over USB, then restarts it at the end.

Works in Chromium browsers on a computer (Chrome, Edge, Opera…), because it needs [Web Serial](https://developer.mozilla.org/docs/Web/API/Web_Serial_API). Firefox, Safari and phones are not supported. The ESP32-C6 uses its native USB port, so no driver is needed on Windows or macOS.

**Rescue (flash mode):** if the port does not show up or the C6L does not answer (for example after a crashed firmware), hold the **Reset** button on the left side for **3 seconds**, until the LED (the small slot right of the Grove port) turns from green to red, then try again. The flasher offers it by itself when the connection fails. In that mode the C6L stays in flash mode after writing: briefly press **Reset** to start it. On Linux your user may need to be in the `dialout` group.

### Update vs fresh install

| | **Update firmware** | **Fresh install / Recovery** |
|---|---|---|
| Image | app only (`…-vX.Y.Z.bin`) | merged (`…-vX.Y.Z-merged.bin`) |
| Offset | `0x10000` | `0x0` |
| Erases | only the app region it rewrites | the **whole flash** first |
| Keeps identity, contacts, channels, settings | **yes** | **no** |
| When | normal upgrades / downgrades with the same partition layout | first install, other firmware on the device, broken device, layout change |

Safety checks done by the web flasher before anything is written:

- the downloaded file matches the SHA-256 and size published in `releases.json`;
- the file is an ESP image built for ESP32-C6;
- the connected chip is an ESP32-C6 with at least 4 MB flash (the C6L has 16 MB);
- **update only:** the partition table read from the device is identical to the firmware's one and the app fits in `app0`, otherwise the update is refused and Fresh install is suggested;
- **fresh install only:** an explicit confirmation is required.

After writing, the flasher asks the chip for the MD5 of the written region and compares it with the expected MD5.

> [!WARNING]
> Fresh install erases your node's **private key** (its identity). Export it first from the MeshCore app if you want to keep the same identity (see [Backup & recovery](#backup--recovery)).

### Downloads / Releases

Every [GitHub Release](https://github.com/Pierre747/meshcore-m5stack-unit-c6l/releases) ships:

| File | Use |
|------|-----|
| `m5stack_unit_c6l_companion-vX.Y.Z.bin` | App update @ `0x10000` |
| `m5stack_unit_c6l_companion-vX.Y.Z-merged.bin` | Full flash @ `0x0` (bootloader + partition table + app) |
| `firmware-metadata.json` | Version, commit, build date, MeshCore tag, SHA-256 of both images |

The current release images are also checked into [`firmware/`](firmware/) for the flash script. Releases marked as *pre-release* on GitHub are test builds: they are hidden from the web flasher. Testers can see them in a **Beta** channel by adding `?beta` to the address: <https://pierre747.github.io/meshcore-m5stack-unit-c6l/?beta>.

### Prerequisites (command line)

Only needed if you do not use the web flasher:

- `git`
- [`esptool`](https://docs.espressif.com/projects/esptool/) (if missing, `./scripts/flash.sh` prints `brew` / `apt` / `pipx` install hints; it never runs `sudo` itself)
- a USB **data** cable
- rebuild only: `python3` + PlatformIO (`pio`)

### Flash with the script

<!-- os-tabs -->
**Windows** (PowerShell)

```powershell
# flash.sh is a bash script: it does not run in PowerShell.
# Get the firmware files, then use the web flasher (Chrome / Edge)
# or the esptool commands below (Windows tab).
# If git is missing: winget install --id Git.Git -e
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

Menu:

- **[1] Update**: app only at `0x10000`
- **[2] Full flash**: erase, then merged image at `0x0`
- **[3] Erase only**

The script flashes the images found in `firmware/`. It runs on Linux and macOS (bash). On Windows, use the web flasher or the esptool commands below.

### Manual flashing with esptool

Always pass `--chip esp32c6 --flash-mode dio --flash-freq 80m --flash-size 4MB`. Replace the port of the examples (`COM5`, `/dev/cu.usbmodem1101`, `/dev/ttyACM0`) with yours and `vX.Y.Z` with the version. Run the commands from the cloned repository folder.

<!-- os-tabs -->
**Windows** (PowerShell)

```powershell
# Install esptool once (needs Python from python.org)
py -m pip install --user esptool

# List the serial ports (e.g. COM5)
[System.IO.Ports.SerialPort]::GetPortNames()

# Erase everything
py -m esptool --chip esp32c6 -p COM5 erase-flash

# Full install (merged image)
py -m esptool --chip esp32c6 -p COM5 write-flash `
  --flash-mode dio --flash-freq 80m --flash-size 4MB `
  0x0 firmware\m5stack_unit_c6l_companion-vX.Y.Z-merged.bin

# App-only update (keeps data)
py -m esptool --chip esp32c6 -p COM5 write-flash `
  --flash-mode dio --flash-freq 80m --flash-size 4MB `
  0x10000 firmware\m5stack_unit_c6l_companion-vX.Y.Z.bin
```

**macOS** (Terminal, zsh)

```zsh
# Install esptool once (Homebrew)
brew install esptool

# List the serial ports (e.g. /dev/cu.usbmodem1101)
ls /dev/cu.usbmodem* /dev/cu.usbserial*

# Erase everything
esptool --chip esp32c6 -p /dev/cu.usbmodem1101 erase-flash

# Full install (merged image)
esptool --chip esp32c6 -p /dev/cu.usbmodem1101 write-flash \
  --flash-mode dio --flash-freq 80m --flash-size 4MB \
  0x0 firmware/m5stack_unit_c6l_companion-vX.Y.Z-merged.bin

# App-only update (keeps data)
esptool --chip esp32c6 -p /dev/cu.usbmodem1101 write-flash \
  --flash-mode dio --flash-freq 80m --flash-size 4MB \
  0x10000 firmware/m5stack_unit_c6l_companion-vX.Y.Z.bin
```

**Linux** (bash)

```bash
# Install esptool once (Debian / Ubuntu: sudo apt install pipx first)
pipx install esptool
# Allow your user to open serial ports (once, then log out and back in)
sudo usermod -aG dialout "$USER"

# List the serial ports (e.g. /dev/ttyACM0)
ls /dev/ttyACM* /dev/ttyUSB*

# Erase everything
esptool --chip esp32c6 -p /dev/ttyACM0 erase-flash

# Full install (merged image)
esptool --chip esp32c6 -p /dev/ttyACM0 write-flash \
  --flash-mode dio --flash-freq 80m --flash-size 4MB \
  0x0 firmware/m5stack_unit_c6l_companion-vX.Y.Z-merged.bin

# App-only update (keeps data)
esptool --chip esp32c6 -p /dev/ttyACM0 write-flash \
  --flash-mode dio --flash-freq 80m --flash-size 4MB \
  0x10000 firmware/m5stack_unit_c6l_companion-vX.Y.Z.bin
```
<!-- /os-tabs -->

If the device boot-loops after an app-only update, flash the **merged** image at `0x0`.

## What this is

A **hybrid companion** firmware for the Unit C6L: one image with **BLE + USB + Wi-Fi** (choose the Mode on the OLED), built on [MeshCore](https://github.com/meshcore-dev/MeshCore) (MIT), plus a full OLED user interface for the 64×48 screen and its single button.

Only the companion role is built and released. The variant also contains repeater, room server and sensor PlatformIO environments, but they are not shipped or tested here.

As far as we know, this was the first companion OLED UX for the Unit C6L on MeshCore.

## Hardware specifications

| Part | Details |
|------|---------|
| MCU | ESP32-C6 (RISC-V, Wi-Fi 6, BLE 5), native USB-Serial/JTAG |
| Flash | 16 MB on the module (flash ID `0x184020`); the firmware uses a 4 MB layout. DIO mode (QIO crash-loops on this module) |
| LoRa | SX1262, SPI SCLK 20 / MISO 22 / MOSI 21 / NSS 23, DIO1 7, BUSY 19, DIO2 as RF switch, TCXO 3.0 V, 22 dBm max, RX boosted gain |
| I/O expander | PI4IO at I²C `0x43` (SDA 10 / SCL 8): P0 button (active low), P5 LNA enable, P6 antenna switch, P7 LoRa reset |
| Display | SSD1306 64×48 monochrome over SPI (CS 6, DC 18, RST 15), rotated 180° |
| Other | NeoPixel on GPIO 2 (TX / USB traffic indication), buzzer on GPIO 11 |
| Grove PORT.A | HY2.0-4P: GND, 5 V, GPIO 5 (yellow, UART TX), GPIO 4 (white, UART RX); 3.3 V logic |

Pins come from [`overlay/variants/m5stack_unit_c6l/platformio.ini`](overlay/variants/m5stack_unit_c6l/platformio.ini) and [`M5StackUnitC6LBoard.h`](overlay/variants/m5stack_unit_c6l/M5StackUnitC6LBoard.h). Upstream MeshCore 1.19 has its own `m5stack_unit_c6l` variant with different pins; this overlay replaces it.

Official hardware docs: [M5Stack Unit C6L](https://docs.m5stack.com/en/unit/Unit_C6L).

## OLED UX

The panel is a monochrome SPI SSD1306 (64×48). The interface uses proportional fonts (Helvetica 8 regular and bold, Spleen digits, Tom Thumb for small labels), 16×16 icons and short animations: the selection pill glides between rows, the home screen is an icon carousel, and a banner drops from the top when a message arrives.

### First boot

Gesture help → radio preset → Mode (default **USB**) → quiet local advert → reboot → home carousel.

The first-boot preset also sets a 2-byte path hash. Everything can be changed later in Settings.

### Button gestures

| Gesture | Action |
|---------|--------|
| Short press | next item |
| Double-click | select / enter |
| Long hold | go back (the screen slides away over ~1 s; releasing early cancels) |
| Triple-click | silent mode (mutes buzzer and LED) |

### Screens and menus

Home (icon carousel): **Messages · Contacts · Nearby · Settings**. The status bar shows the link (BLE / USB / WiFi / Grove; the glyph blinks while BLE or Wi-Fi waits for the app) and an envelope with the number of unread conversations.

- **Messages**: newest first, with the age of each conversation. A message opens in a bubble: a click scrolls it, a double-click opens the quick replies (e.g. *On my way*, *Please find me*; direct messages only).
- **Contacts**: favourites (★), then **Others** (with *Erase list*). A contact shows Favorite on/off, key, route and GPS.
- **Nearby**:
  - **Discover**: sends a zero-hop request; repeaters in direct range answer within 5 s and are listed with the SNR of their reply (double-click one for SNR in/out).
  - **Advert**: announce your node, **Local** (direct range only) or **Flood** (relayed by repeaters).
  - **Heard**: companions heard recently, new ones first; double-click adds one to your contacts.
- **Settings**:
  - **Radio**: Preset · Repeat · Path hash
  - **Connection**: Mode (BLE / USB / WiFi / Grove) · Bluetooth (Pair now: discoverable + PIN · Unpair all · BLE info) · WiFi status · USB debug
  - **Device**: About (node ID, contacts, frequency, PIN or IP, free RAM) · Saver (screensaver on/off; off = the screen blanks after 30 s) · Reset all (factory reset)
  - **Sound**: On · Messages · Off (see below)

The Bluetooth pairing screen shows the PIN in large digits and stays on (no screen sleep) until the phone is paired.

| Messages | Message | Settings | About |
|:---:|:---:|:---:|:---:|
| <img src="docs/assets/ux/messages.png" alt="Messages" width="128" /> | <img src="docs/assets/ux/message.png" alt="Message" width="128" /> | <img src="docs/assets/ux/settings.png" alt="Settings" width="128" /> | <img src="docs/assets/ux/about.png" alt="About" width="128" /> |

| First-boot Mode | Nearby | Advert: Local / Flood | Discover |
|:---:|:---:|:---:|:---:|
| <img src="docs/assets/ux/mode.png" alt="Mode" width="128" /> | <img src="docs/assets/ux/nearby.png" alt="Nearby" width="128" /> | <img src="docs/assets/ux/advert-pick.png" alt="Advert pick" width="128" /> | <img src="docs/assets/ux/discover.png" alt="Discover" width="128" /> |

All screens and animations on this page are drawn by the firmware's own code (host build of the theme with Adafruit GFX), 1-bit, scaled without smoothing. Cyan is only for readability here; the hardware is white on black. Regenerate them with [`scripts/ux-captures/render.sh`](scripts/ux-captures/render.sh).

### Animations

When the app (MeshCore app, or a Grove host such as the Tab5) sends an advert or a node discover, the C6L wakes up and plays a short animation: rings spreading out for an advert, a radar sweep with one blip per reply for a discover. Each ends with a tick (or a cross when no repeater replied) and the previous screen comes back by itself. When the app sends a message, an envelope takes off and the screen shows **Sent** with the contact or channel, once per message (app retries do not replay it). A click closes these animations. A **Discover** or **Advert** started from the C6L itself ends the same way.

| Boot | Home carousel | Selection pill | New message |
|:---:|:---:|:---:|:---:|
| <img src="docs/assets/ux/anim-boot.gif" alt="Boot" width="128" /> | <img src="docs/assets/ux/anim-menu.gif" alt="Menu" width="128" /> | <img src="docs/assets/ux/anim-list.gif" alt="List" width="128" /> | <img src="docs/assets/ux/anim-toast.gif" alt="Toast" width="128" /> |

| Advert (Local) | Advert (Flood) | Discover | Discover, no reply |
|:---:|:---:|:---:|:---:|
| <img src="docs/assets/ux/anim-advert-local.gif" alt="Advert local" width="128" /> | <img src="docs/assets/ux/anim-advert-flood.gif" alt="Advert flood" width="128" /> | <img src="docs/assets/ux/anim-discover.gif" alt="Discover" width="128" /> | <img src="docs/assets/ux/anim-discover-none.gif" alt="Discover no reply" width="128" /> |

| Message sent | Bluetooth pairing |
|:---:|:---:|
| <img src="docs/assets/ux/anim-sent.gif" alt="Sent" width="128" /> | <img src="docs/assets/ux/anim-pairing.gif" alt="Pairing" width="128" /> |

### Screensaver and sounds

After ~30 s idle a screensaver takes over: **Constellation**, a small mesh of drifting nodes linked by dotted lines, with a packet hopping from one to the next. Everything moves, so no pixel burns in. After 10 minutes of screensaver the screen turns fully off. A click on the screensaver or the blank screen only wakes it. To turn it off: **Settings → Device → Saver** (the screen then blanks after 30 s).

<img src="docs/assets/ux/anim-screensaver.gif" alt="Constellation" width="192" />

**Settings → Sound** chooses what the buzzer plays: **On** (everything: startup, message alerts, button clicks), **Messages** (message alerts only) or **Off**.

## Radio configuration

The build default is the **US/Canada recommended** preset (910.525 MHz, SF7, BW 62.5 kHz, CR 5). Pick your region at first boot, or later in **Settings → Radio → Preset**, or from the MeshCore app. Your mesh must use the same settings.

<details>
<summary>Built-in presets (from <code>RadioPresets.h</code>)</summary>

| Label | Freq (MHz) | SF | BW (kHz) | CR | Path hash |
|-------|-----------:|---:|---------:|---:|:---------:|
| US/CA Rec | 910.525 | 7 | 62.5 | 5 | unchanged |
| EU/UK Narr | 869.618 | 8 | 62.5 | 8 | unchanged |
| EU/UK Old | 869.525 | 11 | 250 | 5 | unchanged |
| NL Narr | 869.618 | 7 | 62.5 | 5 | unchanged |
| HU 2B | 869.618 | 7 | 62.5 | 5 | 2 bytes |
| CZ Narr | 869.432 | 7 | 62.5 | 5 | unchanged |
| CH | 869.618 | 8 | 62.5 | 8 | unchanged |
| AU | 915.800 | 10 | 250 | 5 | unchanged |
| AU Narr | 916.575 | 7 | 62.5 | 8 | unchanged |
| NZ Narr | 917.375 | 7 | 62.5 | 5 | 2 bytes |
| EU433 LR | 433.650 | 11 | 250 | 5 | unchanged |
| EU433 Narr | 433.650 | 8 | 62.5 | 8 | unchanged |
| VN Narr | 920.250 | 8 | 62.5 | 5 | unchanged |

</details>

Other build-time radio settings: TX power 22 dBm, current limit 140 mA, up to 350 contacts and 40 group channels, offline queue 256.

## USB connection

Mode **USB** carries the MeshCore companion link over the USB-C cable: no Bluetooth pairing, no Wi-Fi network, and the C6L is powered by the same cable. It is the **default Mode** at first boot.

1. On the device: **Settings → Connection → Mode → USB** (the device reboots).
2. Plug the C6L into the computer, phone or tablet with a USB **data** cable (many cables are charge-only).
3. Connect a MeshCore companion app over USB / serial and pick the C6L's port:

    - the **MeshCore web app** in Chrome or Edge on a computer (choose the USB / serial connection, then the port);
    - the **MeshCore app on Android** with a USB-C (OTG) cable or adapter;
    - or **meshcore-cli** from a terminal (commands below).

No special serial settings are needed (USB CDC, the baud rate is ignored). Only one program can open the port at a time: close the web flasher, a serial monitor or the Arduino IDE first.

<!-- os-tabs -->
**Windows** (PowerShell)

```powershell
# Install meshcore-cli once (needs Python from python.org)
py -m pip install --user meshcore-cli

# List the serial ports (e.g. COM5)
[System.IO.Ports.SerialPort]::GetPortNames()

# Show the node info, then open the interactive console
py -m meshcore_cli -s COM5 infos
py -m meshcore_cli -s COM5
```

**macOS** (Terminal, zsh)

```zsh
# Install meshcore-cli once (Homebrew)
brew install pipx && pipx ensurepath
pipx install meshcore-cli

# List the serial ports (e.g. /dev/cu.usbmodem1101)
ls /dev/cu.usbmodem*

# Show the node info, then open the interactive console
meshcli -s /dev/cu.usbmodem1101 infos
meshcli -s /dev/cu.usbmodem1101
```

**Linux** (bash)

```bash
# Install meshcore-cli once (Debian / Ubuntu: sudo apt install pipx first)
pipx install meshcore-cli
# Allow your user to open serial ports (once, then log out and back in)
sudo usermod -aG dialout "$USER"

# List the serial ports (e.g. /dev/ttyACM0)
ls /dev/ttyACM*

# Show the node info, then open the interactive console
meshcli -s /dev/ttyACM0 infos
meshcli -s /dev/ttyACM0
```
<!-- /os-tabs -->

> [!TIP]
> Want USB **and** another link? Keep the Mode on BLE, Wi-Fi or Grove and turn on **Settings → Connection → USB debug**: the USB companion link then stays active alongside it.

## Wi-Fi configuration

Since MeshCore 1.19 the Wi-Fi credentials are stored in the node prefs, so **no rebuild is needed** (older 1.17.1 builds required compiling them in).

1. Connect with the MeshCore app (BLE or USB), open the companion **CLI** (needs app protocol v14+) and run:

   ```
   set wifi.ssid YourNetwork
   set wifi.pwd YourPassword
   ```

2. On the device: **Settings → Connection → Mode → WiFi** (the device reboots; the Mode also sets `wifi.enabled`).
3. Open **Settings → Connection → WiFi** to read `IP:port` (default TCP port **5000**).
4. Connect a MeshCore companion app over TCP to that address.
5. Optional: **USB Debug** keeps USB/CDC active while the Mode is BLE or Wi-Fi.

Without any stored SSID, Wi-Fi Mode shows `no SSID`.

<details>
<summary>Optional: compile-time defaults</summary>

Used only when no SSID is stored. Add to the companion env in `overlay/variants/m5stack_unit_c6l/platformio.ini`, then [rebuild](#rebuild-from-source):

```ini
-D WIFI_SSID='"YourNetwork"'
-D WIFI_PWD='"YourPassword"'
; optional: -D TCP_PORT=5000
```

> [!CAUTION]
> Never commit real Wi-Fi credentials, private keys or personal backups to this repository or a fork.

</details>

## Grove port (UART companion)

Mode **Grove** carries the MeshCore companion link over the Grove HY2.0-4P port (PORT.A) instead of BLE, USB or Wi-Fi. It is meant for a host such as an M5Stack Tab5, another ESP32, or a Raspberry Pi running software that speaks the MeshCore companion protocol (the same frames as over USB). The phone app still connects over BLE or Wi-Fi.

| Grove wire | C6L | Host side |
|------------|-----|-----------|
| Black | GND | GND |
| Red | 5 V | 5 V |
| Yellow | GPIO 5 = **TX** | host **RX** |
| White | GPIO 4 = **RX** | host **TX** |

> [!CAUTION]
> **⚠ IMPORTANT — ELECTRICAL SAFETY**
>
> 🔌 **UART signals use 3.3 V logic and are not 5 V tolerant.**
> A 5 V microcontroller (e.g. Arduino Uno) needs a level shifter.
>
> 🚫 **Do not connect USB-C simultaneously when the Unit C6L is powered through the Grove port.**

> [!CAUTION]
> **⚠ IMPORTANT — SÉCURITÉ ÉLECTRIQUE**
>
> 🔌 **Les signaux UART sont en logique 3,3 V et ne tolèrent pas le 5 V.**
> Un microcontrôleur 5 V (par ex. Arduino Uno) nécessite un adaptateur de niveau.
>
> 🚫 **Ne branchez pas l'USB-C en même temps lorsque l'Unit C6L est alimentée par le port Grove.**

- Serial settings: **115200 baud, 8N1**, no flow control.
- With an M5Stack Tab5, a standard Grove cable links C6L G5 ↔ Tab5 G53 and C6L G4 ↔ Tab5 G54, so the Tab5 opens a UART with RX = G53, TX = G54 (instead of the default I²C on that port).
- Enable it with **Settings → Connection → Mode → Grove** (the device reboots). **USB Debug** still keeps USB/CDC active alongside it.

## Backup & recovery

**Where your data lives** (partition table `huge_app.csv`, identical in every release so far):

| Partition | Offset | Size | Content | Touched by Update | Touched by Fresh install |
|-----------|--------|------|---------|:---:|:---:|
| bootloader / partition table | `0x0` / `0x8000` | | boot code, layout | no | rewritten |
| `nvs` | `0x9000` | 20 KB | system settings (Wi-Fi/BLE stack) | no | erased |
| `otadata` | `0xE000` | 8 KB | boot selection | no | erased |
| `app0` | `0x10000` | 3 MB | the firmware | **rewritten** | rewritten |
| `spiffs` | `0x310000` | 896 KB | identity key, contacts, channels, prefs | no | erased |
| `coredump` | `0x3F0000` | 64 KB | crash dumps | no | erased |

**Back up your identity:** this build enables private key export / import (`ENABLE_PRIVATE_KEY_EXPORT`, `ENABLE_PRIVATE_KEY_IMPORT`). Use the MeshCore app to export the private key and keep it somewhere safe. Contacts and channels can be re-shared or re-added from the app.

**Recover a device that no longer boots:** put it in flash mode (hold **Reset**, left side, 3 s, LED turns red) and run **Fresh install / Recovery** in the web flasher, or the script's **[2] Full flash**. Then import your private key from the app.

**Factory reset without reflashing:** **Settings → Device → Reset all** on the device.

**Bluetooth: the app stays on "Connecting…"** (no contacts, no battery shown). A likely cause is an old pairing that the phone still remembers but the C6L no longer has: pairings live in `nvs`, which a fresh install or **Unpair all** erases. Pair again from scratch:

1. Close the MeshCore app completely.
2. In the phone's Bluetooth settings, choose **Forget** (or **Unpair**) for the `MeshCore-…` device.
3. On the C6L: **Settings → Connection → Bluetooth → Unpair all**. Contacts and messages are kept.
4. **Settings → Connection → Bluetooth → Pair now**, then connect from the app and type the PIN shown on the screen.

Then check that **Settings → Connection → Mode** is **BLE**. **Pair now** only turns Bluetooth on until the next reboot, so in another Mode the C6L stops showing up after a restart or an update. **Bluetooth → BLE info** should read `BT:ok on`.

## Firmware architecture

```
COMPAT.json            pinned MeshCore tag + flash parameters
overlay/
  src/helpers/ui/      SSD1306SPIDisplay driver (SPI SSD1306)
  variants/m5stack_unit_c6l/
    platformio.ini     envs (companion BLE+USB+WiFi is the shipped one)
    M5StackUnitC6LBoard.h   PI4IO expander, button, LNA / RF switch, buzzer
    target.cpp/.h      radio + board objects
    companion/         UITask + ui/ (ScreenNav, theme, fonts, icons, gestures, presets, message ring, LED)
patches/               small hooks applied to MeshCore with git apply
scripts/               setup-and-build.sh, flash.sh, build_site_data.py, build_docs_page.py, bdf2gfx.py, bdf_icons.py, ux-captures/
docs/                  the web flasher site and this documentation (GitHub Pages)
firmware/              current release images for flash.sh
```

**Build pipeline:** `setup-and-build.sh` clones MeshCore at the pinned tag into `.build/MeshCore`, replaces the upstream `m5stack_unit_c6l` variant with the overlay (`rsync --delete`), applies `patches/`, and builds `m5stack_unit_c6l_companion_radio_ble` with `huge_app.csv` (a single 3 MB app slot inside a 4 MB layout; the BLE + Wi-Fi image is ~2.1 MB. The module actually has 16 MB, so a future layout with two OTA slots would fit, but it would need a one-time fresh install and firmware changes). The embedded version string is `vX.Y.Z-<overlay commit>`.

**Release pipeline (GitHub Actions):** `release.yml` builds on every push and PR. On a `v*` tag it publishes the Release with both images and `firmware-metadata.json`, then triggers `pages.yml`.

**Web flasher:** `pages.yml` runs `scripts/build_site_data.py`, which downloads the last 10 Releases, validates them (ESP32-C6 image, merged image contains the app, partition table fits 4 MB, app fits `app0`, embedded version matches the tag, SHA-256 matches `firmware-metadata.json` when present), and writes `docs/firmware/releases.json`. The static site (`docs/index.html`, `docs/css/`, `docs/js/`) reads that file; no version number is written by hand. Flashing uses a vendored copy of [esptool-js](https://github.com/espressif/esptool-js) (Apache-2.0) in `docs/vendor/`. `pages.yml` also renders this documentation with `scripts/build_docs_page.py`, from `DOCUMENTATION.md` and its French version `DOCUMENTATION.fr.md` (keep both in step).

Preview the site locally:

<!-- os-tabs -->
**Windows** (PowerShell)

```powershell
# Once: Python packages, and the GitHub CLI signed in (gh auth login)
py -m pip install --user markdown==3.7 pymdown-extensions==10.12
py scripts\build_site_data.py --repo Pierre747/meshcore-m5stack-unit-c6l --out docs\firmware
py scripts\build_docs_page.py
py -m http.server -d docs 8000   # open http://localhost:8000 in Chrome
```

**macOS** (Terminal, zsh)

```zsh
# Once: a virtual environment, and the GitHub CLI signed in (gh auth login)
python3 -m venv .venv && source .venv/bin/activate
pip install markdown==3.7 pymdown-extensions==10.12
python3 scripts/build_site_data.py --repo Pierre747/meshcore-m5stack-unit-c6l --out docs/firmware
python3 scripts/build_docs_page.py
python3 -m http.server -d docs 8000   # open http://localhost:8000 in Chrome
```

**Linux** (bash)

```bash
# Once: a virtual environment, and the GitHub CLI signed in (gh auth login)
python3 -m venv .venv && source .venv/bin/activate
pip install markdown==3.7 pymdown-extensions==10.12
python3 scripts/build_site_data.py --repo Pierre747/meshcore-m5stack-unit-c6l --out docs/firmware
python3 scripts/build_docs_page.py
python3 -m http.server -d docs 8000   # open http://localhost:8000 in Chrome
```
<!-- /os-tabs -->

## How it was done / what was used

- PlatformIO + MeshCore's ESP32-C6 base
- Variant under `overlay/variants/m5stack_unit_c6l/` (PI4IO expander, OLED UI modules)
- SPI `SSD1306SPIDisplay` (Adafruit SSD1306 + GFX)
- Small `patches/` for companion hooks: MyMesh UI helpers (favourites, factory reset), NeoPixel RX/TX and USB traffic, `esp_mac.h` include for BLE
- 1.19 port: new `MeshEventListener` UI API, `ui_task` in the variant, Wi-Fi credentials in NodePrefs
- **Not** used: M5Unified, Meshtastic graphics stacks

## Why MeshCore is not in this git history

This keeps board-specific (and AI-assisted) overlay work separate from MeshCore's upstream tree. You clone MeshCore at the pinned tag; the setup script overlays files and applies patches. That avoids vendoring a full fork and makes it obvious when a new MeshCore release needs patch updates.

## Rebuild from source

<!-- os-tabs -->
**Windows** (PowerShell)

```powershell
# setup-and-build.sh needs bash, rsync and PlatformIO: build inside WSL (Ubuntu).
wsl --install -d Ubuntu   # once, as administrator, then restart Windows
wsl                       # opens the Ubuntu shell: then follow the Linux tab
# The images land in firmware/, reachable from Windows under \\wsl$\Ubuntu\home\
```

**macOS** (Terminal, zsh)

```zsh
# Once: tools (Homebrew) and the repository
brew install git python platformio
git clone https://github.com/Pierre747/meshcore-m5stack-unit-c6l.git
cd meshcore-m5stack-unit-c6l

./scripts/setup-and-build.sh
```

**Linux** (bash, also inside WSL)

```bash
# Once: tools (Debian / Ubuntu) and the repository
sudo apt install -y git python3 rsync pipx
pipx install platformio && pipx ensurepath   # then open a new terminal
git clone https://github.com/Pierre747/meshcore-m5stack-unit-c6l.git
cd meshcore-m5stack-unit-c6l

./scripts/setup-and-build.sh
```
<!-- /os-tabs -->

Needs `git`, `python3` and PlatformIO (`pio`); missing tools print install hints. The result goes to `firmware/` (and `out/`). Set `FIRMWARE_VERSION=vX.Y.Z` to control the public file names.

To move to a new MeshCore version: change `meshcore_tag` in `COMPAT.json`, rebuild, and fix any patch that no longer applies.

## Contributing

- Open an [issue](https://github.com/Pierre747/meshcore-m5stack-unit-c6l/issues) for bugs (include the version from the web flasher or `ver` in the CLI, and what you did).
- Pull requests are welcome. CI builds every PR; please keep changes to MeshCore as small patches in `patches/`.
- To publish a release: push a `vX.Y.Z` tag (or create it in the GitHub UI). Mark it as *pre-release* to keep it as a test build: it then only shows in the web flasher's hidden Beta channel (`?beta` at the end of the address).

## Maintenance & community

Original author Gilles Bolland did not commit to heavy ongoing maintenance and welcomed forks. This fork ([Pierre747/meshcore-m5stack-unit-c6l](https://github.com/Pierre747/meshcore-m5stack-unit-c6l)) carries the MeshCore 1.19 port and the web flasher. There is no guaranteed roadmap or response time.

## Credits & licence

- Board port, OLED UX and original tooling: **Gilles Bolland** ([gillesbolland/meshcore-m5stack-unit-c6l](https://github.com/gillesbolland/meshcore-m5stack-unit-c6l))
- This overlay: **MIT** ([LICENSE](LICENSE))
- MeshCore: **MIT**, © MeshCore contributors, [meshcore-dev/MeshCore](https://github.com/meshcore-dev/MeshCore)
- esptool-js: **Apache-2.0**, © Espressif Systems ([docs/vendor/esptool-js/LICENSE](docs/vendor/esptool-js/LICENSE))
- Icons: [Lucide](https://lucide.dev) (ISC)
- Hardware: [M5Stack Unit C6L](https://docs.m5stack.com/en/unit/Unit_C6L)

Not affiliated with MeshCore, M5Stack or Espressif.
