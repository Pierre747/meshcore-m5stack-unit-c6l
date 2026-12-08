# MeshCore for M5Stack Unit C6L

<p align="center">
  <img src="docs/assets/unit-c6l-hero.png" alt="M5Stack Unit C6L" width="360" />
</p>

Out-of-tree **overlay** + **prebuilt hybrid companion** for the [M5Stack Unit C6L](https://docs.m5stack.com/en/unit/Unit_C6L) (ESP32-C6 + SX1262) on [MeshCore](https://github.com/meshcore-dev/MeshCore).

One firmware image: **BLE + USB + WiFi** (switch Mode on the OLED). This repository does **not** vendor MeshCore’s source tree.

**Pinned MeshCore tag:** `companion-v1.19.0` (see [`COMPAT.json`](COMPAT.json)). “Latest MeshCore” may break patches.

> Branch `meshcore-1.19`: overlay ported to MeshCore 1.19 (new `MeshEventListener` UI API, `ui_task` in the variant, WiFi credentials in NodePrefs). Prebuilt files in `firmware/` are still the 1.17.1 build until CI / `setup-and-build.sh` regenerates them.

## Install from your browser (easiest)

Open **https://pierre747.github.io/meshcore-m5stack-unit-c6l/** in Chrome or Edge (Windows, macOS, Linux, ChromeOS), plug the Unit C6L over USB and click **Install**. Nothing to install on the computer. The page always offers the latest Release.

## Quick flash (command line)

```bash
git clone https://github.com/gillesbolland/meshcore-m5stack-unit-c6l.git
cd meshcore-m5stack-unit-c6l
./scripts/flash.sh
```

- **[1] Update** — app only at `0x10000`
- **[2] Full flash** — erase, then merged image at `0x0`
- **[3] Erase only**

Needs [`esptool`](https://docs.espressif.com/projects/esptool/). If missing, the script prints `brew` / `apt` / `pipx` install commands (it does not auto-sudo install).

Download mode: hold Unit C6L **Reset** ~3s. Use a USB data cable.

## WiFi

Since MeshCore 1.19 the WiFi credentials live in the node prefs, so **no rebuild is needed**:

1. Connect with the MeshCore app (BLE or USB) and open the companion **CLI** (needs app protocol v14+), then run:

   ```
   set wifi.ssid YourNetwork
   set wifi.pwd YourPassword
   ```

2. On the device: **Settings → Interfaces → Mode → WiFi** (device reboots; the Mode also sets `wifi.enabled`).
3. Open **Settings → Interfaces → WiFi** for `IP:port` (default TCP port **5000**).
4. Connect a MeshCore companion app over TCP to that address.
5. Optional: **USB Debug** keeps USB/CDC while Mode is BLE or WiFi.

You can still bake defaults at build time with `-D WIFI_SSID='"..."' -D WIFI_PWD='"..."'` (used only when no SSID is stored). Without any SSID, WiFi Mode shows `no SSID`.

More detail: [`docs/index.html`](docs/index.html).

## What’s in the box

| Path | Purpose |
|------|---------|
| `firmware/` | Prebuilt hybrid companion `.bin` + `-merged.bin` |
| `scripts/flash.sh` | Flash / erase from `firmware/` |
| `scripts/setup-and-build.sh` | Clone pin → overlay → patches → rebuild companion |
| `overlay/` | Variant + SPI OLED driver |
| `patches/` | Small MeshCore hooks (MyMesh UI helpers, NeoPixel RX/TX, esp_mac include) |

## Why no MeshCore sources here

Keeps this board port separate from upstream MeshCore history. Users always pull MeshCore themselves at the pinned tag; the setup script overlays files and `git apply`s patches.

## Maintenance

I am **not** committing to heavy ongoing maintenance. **Forks are welcome**; PRs and people who want to continue or take over development are welcome.

## License & credits

- This overlay: **MIT**
- MeshCore: **MIT** — [meshcore-dev/MeshCore](https://github.com/meshcore-dev/MeshCore)
- Hardware: [M5Stack Unit C6L](https://docs.m5stack.com/en/unit/Unit_C6L)
