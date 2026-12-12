# Prebuilt firmware

Hybrid **companion** only (BLE + USB + Wi-Fi Mode in one image). Same files as the [GitHub Release](https://github.com/Pierre747/meshcore-m5stack-unit-c6l/releases/tag/v1.19.0).

- **MeshCore pin:** `companion-v1.19.0`
- **Version:** `v1.19.0` (build stamp `v1.19.0-bbd208f`)

| File | Use | SHA-256 |
|------|-----|---------|
| `m5stack_unit_c6l_companion-v1.19.0.bin` | App update @ `0x10000` | `1a89663b8d39f186da1ad54f7c72c55e434c19c92804edc51c10ce3da315b03c` |
| `m5stack_unit_c6l_companion-v1.19.0-merged.bin` | Full flash @ `0x0` | `85d8e6c54f9eddbadaed9e341ed0a8fcd5335edd47ee8cf394701c16bc5b32e4` |

Easiest: the [web flasher](https://pierre747.github.io/meshcore-m5stack-unit-c6l/). Command line: [`../scripts/flash.sh`](../scripts/flash.sh). Always use `--chip esp32c6 --flash-mode dio --flash-freq 80m --flash-size 4MB`.

**Wi-Fi:** no SSID is baked in. Since MeshCore 1.19, set it at runtime from the companion CLI (`set wifi.ssid …`, `set wifi.pwd …`), no rebuild needed. See the main [README](../DOCUMENTATION.md#wi-fi-configuration).
