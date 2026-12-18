#pragma once

#include <Arduino.h>
#include <SPIFFS.h>
#include <string.h>

/** Highest Mode index: 3 = Grove only when the build has the Grove UART (SERIAL_RX). */
#if defined(SERIAL_RX)
  #define C6L_SERIAL_MODE_MAX 3
#else
  #define C6L_SERIAL_MODE_MAX 2
#endif
#define C6L_SERIAL_MODE_COUNT (C6L_SERIAL_MODE_MAX + 1)

/** Variant-local UI prefs (SPIFFS /c6l_ui.bin) — not MeshCore NodePrefs. */
struct UiPrefs {
  uint8_t magic = 0xC6;
  uint8_t version = 1;
  uint8_t radio_setup_done = 0;
  uint8_t reserved0 = 0;         // was hash_setup_done; keep SPIFFS layout
  uint8_t serial_mode = 1;       // 0=BLE, 1=USB, 2=WiFi, 3=Grove UART (USB default)
  int8_t  last_preset = -1;
  // Stash for client-repeater restore
  uint8_t has_radio_stash = 0;
  float   stash_freq = 0;
  float   stash_bw = 0;
  uint8_t stash_sf = 0;
  uint8_t stash_cr = 0;
  int8_t  stash_preset = -1;
  // Keep USB companion/CDC active for debug when Interface is BLE or WiFi
  uint8_t usb_debug = 0;
  // Screensaver clock zone (C6lTheme::CLOCK_ZONE_ITEMS): 0=Off 1=UTC 2=London 3=Paris 4=Athens.
  // Appended field: an older, shorter file keeps this default.
  uint8_t clock_zone = 3;
  // Buzzer: 0 = all sounds, 1 = message alerts only (no button clicks), 2 = off.
  uint8_t sound = 0;
  // Idle screensaver (floating clock): 1 = on, 0 = screen turns off directly.
  uint8_t saver = 1;

  static constexpr const char* PATH = "/c6l_ui.bin";

  bool load() {
    if (!SPIFFS.exists(PATH)) return false;
    File f = SPIFFS.open(PATH, "r");
    if (!f) return false;
    UiPrefs tmp;
    size_t n = f.read((uint8_t*)&tmp, sizeof(tmp));
    f.close();
    if (n < 4 || tmp.magic != 0xC6) return false;
    *this = tmp;
    if (serial_mode > C6L_SERIAL_MODE_MAX) serial_mode = 0;
    if (clock_zone > 4) clock_zone = 3;
    if (sound > 2) sound = 0;
    if (saver > 1) saver = 1;
    return true;
  }

  bool save() const {
    File f = SPIFFS.open(PATH, "w");
    if (!f) return false;
    size_t n = f.write((const uint8_t*)this, sizeof(*this));
    f.close();
    return n == sizeof(*this);
  }
};
