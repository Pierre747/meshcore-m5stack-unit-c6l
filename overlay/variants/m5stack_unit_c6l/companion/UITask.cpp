#include "UITask.h"
#include <target.h>
#include <string.h>
#include "../../../examples/companion_radio/MyMesh.h"
#include "ui/ScreenNav.h"
#include "ui/Theme.h"
#include "ui/RadioPresets.h"
#include "ui/TinyListDraw.h"

#if defined(ENABLE_WIFI_INTERFACE)
  #include <WiFi.h>
  #include <helpers/wifi/SerialWifiInterface.h>
  // Defined in examples/companion_radio/main.cpp (MeshCore 1.19). main.cpp only
  // starts WiFi at boot when NodePrefs.wifi_enabled is set and an SSID exists.
  extern SerialWifiInterface wifi_interface;
  extern bool wifi_enabled;     // NodePrefs.wifi_enabled as read at boot
  extern char wifi_ssid[33];    // effective SSID (prefs, else -D WIFI_SSID)
#endif

#if defined(ENABLE_USB_INTERFACE)
  #include <helpers/ArduinoSerialInterface.h>
  extern ArduinoSerialInterface usb_serial_interface;
#endif

#if defined(SERIAL_RX)
  #include <helpers/ArduinoSerialInterface.h>
  // Grove PORT.A UART companion link, defined in examples/companion_radio/main.cpp
  extern ArduinoSerialInterface hardware_serial_interface;
#endif

static ScreenNav s_nav;

UITask::UITask(M5StackUnitC6LBoard* board)
  : AbstractUITask((mesh::MainBoard*)board), _display(NULL), _c6l_board(board), _node_prefs(NULL), _nav(&s_nav) {}

void UITask::begin(DisplayDriver* display, SensorManager* sensors, NodePrefs* node_prefs,
                   MultiSerialInterface* serial, BaseChatMesh* mesh, uint32_t ble_pin,
                   const char* ver, const char* build_date) {
  (void)sensors;
  (void)mesh;      // always the_mesh (MyMesh) — C6L UI uses companion-specific helpers
  (void)ble_pin;   // read live via the_mesh.getBLEPin()
  (void)build_date;
  _version = ver;
  _interfaceManager = serial;
  _display = display;
  _node_prefs = node_prefs;
  _asleep = false;
  _need_refresh = true;
  _booted = false;
  _reboot_at = 0;
  _last_activity = millis();
  _gestures.reset();
  _msgs.clear();
  *_nav = ScreenNav();

  _ui_prefs.load();
  _nav->initFromPrefs(_ui_prefs);

#ifdef PIN_BUZZER
  _buzzer.begin();
  if (_node_prefs) {
    _buzzer.quiet(_node_prefs->buzzer_quiet != 0);
    _led.setStealth(_node_prefs->buzzer_quiet != 0);
  }
#endif

#ifdef P_LORA_TX_NEOPIXEL_LED
  _led.begin(P_LORA_TX_NEOPIXEL_LED);
#else
  _led.begin(2);
#endif

  applySerialMode();

  if (_display) {
    _display->turnOn();
    // Skip logo on first-boot setup gates — it plays after Mode select reboot.
    if (_ui_prefs.radio_setup_done) {
      playBoot();
      playStartup();
    }
    _booted = true;
    renderNow();
  }
}

void UITask::applySerialMode() {
  const uint8_t mode = _ui_prefs.serial_mode;

#if defined(BLE_PIN_CODE)
  if (mode == 0) enableBluetooth();
  else disableBluetooth();
#endif

#if defined(ENABLE_USB_INTERFACE)
  if (mode == 1 || _ui_prefs.usb_debug) usb_serial_interface.enable();
  else usb_serial_interface.disable();
#endif

#if defined(SERIAL_RX)
  if (mode == 3) hardware_serial_interface.enable();
  else hardware_serial_interface.disable();
#endif

#if defined(ENABLE_WIFI_INTERFACE)
  // MeshCore 1.19 starts WiFi in main.cpp from NodePrefs (wifi_enabled + SSID, settable
  // at runtime with the CLI "set wifi.ssid/pwd"). The OLED Mode stays authoritative:
  // keep the pref in sync (applies next boot) and shut WiFi down now if Mode != WiFi.
  const bool wifi_started = wifi_enabled && wifi_ssid[0];  // same test as main.cpp
  syncWifiPref();
  if (mode == 2) {
    if (wifi_started) {
      if (_c6l_board) _c6l_board->setInhibitSleep(true);
    } else if (!wifi_enabled && wifi_ssid[0]) {
      // Pref was off (e.g. "set wifi.enabled 0" from the app): now synced on, reboot to start WiFi
      _reboot_at = millis() + 1500;
    }
  } else if (wifi_started) {
    wifi_interface.disable();
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    wifi_enabled = false;   // stop main loop reconnect attempts
  }
#else
  (void)mode;
#endif
}

void UITask::syncWifiPref() {
#if defined(ENABLE_WIFI_INTERFACE)
  if (!_node_prefs) return;
  const uint8_t want = (_ui_prefs.serial_mode == 2) ? 1 : 0;
  if (_node_prefs->wifi_enabled != want) {
    _node_prefs->wifi_enabled = want;
    the_mesh.savePrefs();
  }
#endif
}

/** Boot wordmark: "MeshCore" fades in, underline grows, then the version (about 1.5 s). */
void UITask::playBoot() {
  SSD1306SPIDisplay* d = oled();
  if (!d || !d->ready()) return;
  d->turnOn();
  const uint32_t ANIM_MS = 900, HOLD_MS = 600;
  uint32_t t0 = millis();
  while (true) {
    uint32_t el = millis() - t0;
    if (el >= ANIM_MS + HOLD_MS) break;
    float t = el >= ANIM_MS ? 1.f : (float)el / (float)ANIM_MS;
    d->startFrame();
    C6lTheme::bootFrame(d->gfx(), t, _version);
    d->endFrame();
    delay(16);
  }
}

void UITask::playStartup() {
#ifdef PIN_BUZZER
  if (!_led.stealth() && _ui_prefs.sound != 2) _buzzer.startup();
#endif
}

void UITask::playMsgNotify() {
#ifdef PIN_BUZZER
  if (!_led.stealth() && _ui_prefs.sound != 2) _buzzer.play("MsgRcv3:d=4,o=6,b=200:32e,32g,32b,16c7");
#endif
}

void UITask::navBeep() {
  if (_led.stealth() || _ui_prefs.sound != 0) return;   // Settings → Sound: clicks only when "On"
#ifdef PIN_BUZZER
  if (_c6l_board) _c6l_board->playTone(2000, 15);
#endif
}

void UITask::msgRead(int msgcount) {
  if (msgcount <= 0) {
    _msgs.markAllRead();
  }
  _need_refresh = true;
}

void UITask::onQueueSizeChanged(int msgcount) {
  msgRead(msgcount);
}

void UITask::onMessageRecv(mesh::Packet* pkt, const ContactInfo& from, uint8_t txt_type,
                           uint32_t sender_timestamp, const char* text) {
  (void)pkt;
  (void)sender_timestamp;
  // only show text messages on display, not CLI data (same filter as MeshCore <= 1.17)
  if (txt_type != TXT_TYPE_PLAIN && txt_type != TXT_TYPE_SIGNED_PLAIN) return;
  newMsg(from.name, text, true);
  _msgs.setPubPrefix(0, from.id.pub_key, 7);
}

/** Called by MyMesh (patch 0001) when the app sends an advert (kind 0) or a node discover (kind 1). */
void c6lOnAppRadioAction(uint8_t kind, bool flood) {
  ui_task.onAppRadioAction(kind, flood);
}

/** Called by MyMesh (patch 0001) after the app sent a text to a contact or a channel
 *  (first attempt only for DMs). */
void c6lOnAppMessageSent(const char* to, bool is_channel, uint32_t msg_timestamp) {
  ui_task.onAppMessageSent(to, is_channel, msg_timestamp);
}

void UITask::onAppMessageSent(const char* to, bool is_channel, uint32_t msg_timestamp) {
  // One animation per message: app retries (DM resend, flood fallback) reuse
  // the same timestamp, so they are ignored here.
  if (msg_timestamp != 0 && msg_timestamp == _last_sent_ts) return;
  _last_sent_ts = msg_timestamp;
  uint32_t now = millis();
  wake(now);
  _nav->startSentAnim(to, is_channel, now);
  _need_refresh = true;
}

void UITask::onAppRadioAction(uint8_t kind, bool flood) {
  uint32_t now = millis();
  wake(now);
  _nav->startRadioAnim(kind, flood, now);
  _need_refresh = true;
}

void UITask::onControlDataRecv(const mesh::Packet* pkt) {
  // Nearby → Discover replies (repeaters answering our zero-hop request)
  _nav->onDiscoverResponse(pkt, the_mesh, radio_driver.getLastSNR());
  _need_refresh = true;
}

void UITask::onChannelMessageRecv(mesh::Packet* pkt, ChannelDetails& channel_details, const char* text) {
  (void)pkt;
  newMsg(channel_details.name, text, false);
}

void UITask::newMsg(const char* from_name, const char* text, bool is_dm) {
  _msgs.setPendingKind(is_dm);
  _msgs.onNewMsg(from_name, text);

  if (is_dm) {
    playMsgNotify();
    wake(millis());
  }
  // Banner drops from the top of the screen (only when the screen is on)
  if (!_asleep && !_saver) _nav->showToast(from_name, is_dm, millis());

  _need_refresh = true;
}

void UITask::notify(UIEventType t) {
  (void)t;
  _need_refresh = true;
}

void UITask::wake(uint32_t now) {
  _last_activity = now;
  if (_saver) {
    _saver = false;
    _need_refresh = true;
  }
  if (_asleep) {
    _asleep = false;
    if (_display) _display->turnOn();
    _need_refresh = true;
  }
}

void UITask::sleepScreen() {
  _saver = false;
  _asleep = true;
  if (_display) _display->turnOff();
  _led.off();
}

void UITask::toggleStealth(uint32_t now) {
  bool next = !_led.stealth();
  _led.setStealth(next);
#ifdef PIN_BUZZER
  _buzzer.quiet(next);
#endif
  if (_node_prefs) {
    _node_prefs->buzzer_quiet = next ? 1 : 0;
    the_mesh.savePrefs();
  }
  if (!next) navBeep();
  _nav->showFlash(next ? "silent" : "audible", 1000, now);
  _need_refresh = true;
}

void UITask::doLocalAdvert(uint32_t now) {
  // Nearby → Advert: Local = zero hop (direct range), Flood = relayed by repeaters
  bool flood = _nav->advert_flood;
  if (the_mesh.advert(flood)) _nav->startRadioAnim(0, flood, now);
  else _nav->showFlash("advert failed", 1200, now);
  _need_refresh = true;
}

SSD1306SPIDisplay* UITask::oled() {
  return static_cast<SSD1306SPIDisplay*>(_display);
}

void UITask::captureCurrentFrame() {
  SSD1306SPIDisplay* d = oled();
  if (!d) return;
  _nav->paintFrame(d, _msgs, the_mesh, hasConnection(), _node_prefs, _ui_prefs, true);
  _slide.captureFrom(d);
}

void UITask::captureParentFrame() {
  SSD1306SPIDisplay* d = oled();
  if (!d) return;
  _nav->paintParentPreview(d, _msgs, the_mesh, hasConnection(), _node_prefs, _ui_prefs);
  _slide.captureTo(d);
}

void UITask::prepareHoldBackPair() {
  captureCurrentFrame();
  captureParentFrame();
}

void UITask::playForwardSlideIfNeeded(C6lScreen before) {
  if (!_display || before == _nav->screen) return;
  SSD1306SPIDisplay* d = oled();
  if (!d) return;
  _nav->paintFrame(d, _msgs, the_mesh, hasConnection(), _node_prefs, _ui_prefs, true);
  _slide.captureTo(d);
  _slide.playForward(d, FORWARD_SLIDE_MS);
}

void UITask::startHoldBack(uint32_t now) {
  if (!_nav->canGoBack()) return;
  // Interactive modal: long-hold cancels immediately (no slide).
  if (_nav->modalActive()) {
    _nav->goBack();
    _need_refresh = true;
    return;
  }
  _nav->dismissPopup();
  prepareHoldBackPair();
  _hold_back_active = true;
  _hold_back_start = now;
  _hold_back_duration = HOLD_BACK_FIRST_MS;
  if (SSD1306SPIDisplay* d = oled()) _slide.blit(d, 0.f, true);
  _need_refresh = true;
}

void UITask::cancelHoldBack() {
  if (!_hold_back_active) return;
  _hold_back_active = false;
  _need_refresh = true;
}

void UITask::tickHoldBack(bool pressed, uint32_t now) {
  if (!_hold_back_active) return;
  if (!pressed) {
    cancelHoldBack();
    renderNow();
    return;
  }
  _last_activity = now;
  uint32_t elapsed = now - _hold_back_start;
  float progress = 0.f;
  if (_hold_back_duration > 0) {
    progress = (float)elapsed / (float)_hold_back_duration;
    if (progress > 1.f) progress = 1.f;
  }
  SSD1306SPIDisplay* d = oled();
  if (d) _slide.blit(d, progress, true);

  if (elapsed >= _hold_back_duration) {
    if (_nav->goBack()) navBeep();
    if (!_nav->canGoBack()) {
      cancelHoldBack();
      renderNow();
    } else {
      // Chain next back while still held — twice as fast
      _hold_back_duration = _hold_back_duration / 2;
      if (_hold_back_duration < HOLD_BACK_MIN_MS) _hold_back_duration = HOLD_BACK_MIN_MS;
      _hold_back_start = now;
      prepareHoldBackPair();
      if (d) _slide.blit(d, 0.f, true);
    }
  }
}

void UITask::runPendingSelect(uint32_t now) {
  _select_pending = false;
  C6lScreen before = _nav->screen;
  // Snapshot outgoing screen (post-blink highlight) before mutate
  captureCurrentFrame();

  int preset_cur = _nav->preset_cursor;
  bool need_reboot = false;
  bool applied_preset = false;
  bool want_advert = false;
  bool want_factory = false;
  bool want_repeat = false;
  bool applied_mode = false;
  if (_nav->handle(BtnEvent::Double, _msgs, the_mesh, hasConnection(), now,
                  _node_prefs, _ui_prefs, &need_reboot, &applied_preset, &want_advert,
                  &want_factory, &want_repeat, &applied_mode)) {
    // beep already played when blink started
  }
  if (want_advert) {
    doLocalAdvert(now);
  } else if (applied_preset) {
    applyRadioPreset(preset_cur, before == C6lScreen::PresetSetup, now);
  } else if (applied_mode && before == C6lScreen::ModeSetup) {
    completeFirstBootMode(now);
  } else if (want_repeat) {
    toggleClientRepeat(now);
  } else if (want_factory) {
    // Farewell on blank bg, then play the tune while it stays visible
    if (_display) {
      _display->startFrame();
      C6lTheme::messageBox(oled()->gfx(), "Andy Kirby is a thief");
      _display->endFrame();
    }
    playFactoryTune();
#ifdef PIN_BUZZER
    {
      uint32_t cap = millis() + 5000;
      while (_buzzer.isPlaying() && millis() < cap) {
        _buzzer.loop();
        delay(5);
      }
    }
#else
    delay(1400);
#endif
    factoryReset();
  } else if (need_reboot) {
    _reboot_at = now + 1000;
  }

  playForwardSlideIfNeeded(before);
  _need_refresh = true;
}

void UITask::doQuietLocalAdvert() {
  the_mesh.advert();
}

void UITask::applyRadioPreset(int idx, bool from_setup, uint32_t now) {
  if (!_node_prefs || idx < 0 || idx >= C6L_PRESET_N) return;
  const RadioPreset& p = C6L_PRESETS[idx];
  _node_prefs->freq = p.freq;
  _node_prefs->sf = p.sf;
  _node_prefs->bw = p.bw;
  _node_prefs->cr = p.cr;
  // On first-boot, path hash is chosen next — don't apply preset's hash bytes yet
  if (!from_setup && p.path_hash_bytes >= 1 && p.path_hash_bytes <= 3) {
    _node_prefs->path_hash_mode = (uint8_t)(p.path_hash_bytes - 1);
  }
  radio_driver.setParams(_node_prefs->freq, _node_prefs->bw, _node_prefs->sf, _node_prefs->cr);
  the_mesh.savePrefs();

  _ui_prefs.last_preset = (int8_t)idx;
  _ui_prefs.save();

  _nav->showFlash("preset OK", 900, now);
  if (from_setup) {
    // First-boot: default 2B path hash (no hash picker); next is Mode
    if (_node_prefs) {
      _node_prefs->path_hash_mode = 1;
      the_mesh.savePrefs();
    }
    _nav->mode_cursor = 1;  // USB default
    _nav->screen = C6lScreen::ModeSetup;
  } else {
    _nav->screen = C6lScreen::LoRaSettings;
  }
  _need_refresh = true;
}

void UITask::completeFirstBootMode(uint32_t now) {
  uint8_t mode = (uint8_t)_nav->mode_cursor;
  if (mode > C6L_SERIAL_MODE_MAX) mode = 1;
  _ui_prefs.serial_mode = mode;
  _ui_prefs.radio_setup_done = 1;
  _ui_prefs.save();
  applySerialMode();
  doQuietLocalAdvert();
  // Stay on ModeSetup (no Menu) — reboot lands on Menu after prefs load
  char line[16];
  snprintf(line, sizeof(line), "%s mode", c6lSerialModeLabel(mode));
  _nav->showFlash(line, 900, now);
  _reboot_at = now + 1200;
  _need_refresh = true;
}

void UITask::toggleClientRepeat(uint32_t now) {
  if (!_node_prefs) return;

  if (_node_prefs->isRepeatEn()) {
    // Restore prior regular preset / modem from stash
    if (_ui_prefs.has_radio_stash) {
      _node_prefs->freq = _ui_prefs.stash_freq;
      _node_prefs->bw = _ui_prefs.stash_bw;
      _node_prefs->sf = _ui_prefs.stash_sf;
      _node_prefs->cr = _ui_prefs.stash_cr;
      radio_driver.setParams(_node_prefs->freq, _node_prefs->bw, _node_prefs->sf, _node_prefs->cr);
      if (_ui_prefs.stash_preset >= 0) _ui_prefs.last_preset = _ui_prefs.stash_preset;
      _ui_prefs.has_radio_stash = 0;
    }
    _node_prefs->setRepeatEn(false);
    the_mesh.savePrefs();
    _ui_prefs.save();
    _nav->showFlash("Repeat OFF", 900, now);
  } else {
    // Stash current radio, enable MeshCore client-repeat, switch to CR channel
    _ui_prefs.stash_freq = _node_prefs->freq;
    _ui_prefs.stash_bw = _node_prefs->bw;
    _ui_prefs.stash_sf = _node_prefs->sf;
    _ui_prefs.stash_cr = _node_prefs->cr;
    _ui_prefs.stash_preset = _ui_prefs.last_preset;
    _ui_prefs.has_radio_stash = 1;

    float cr_freq = c6lClientRepeatFreqFor(_node_prefs->freq);
    _node_prefs->freq = cr_freq;
    _node_prefs->sf = C6L_CR_SF;
    _node_prefs->bw = C6L_CR_BW;
    _node_prefs->cr = C6L_CR_CR;
    _node_prefs->setRepeatEn(true);
    radio_driver.setParams(_node_prefs->freq, _node_prefs->bw, _node_prefs->sf, _node_prefs->cr);
    the_mesh.savePrefs();
    _ui_prefs.save();

    char line[16];
    snprintf(line, sizeof(line), "CR %.3f", (double)cr_freq);
    _nav->showFlash(line, 900, now);
  }
  _need_refresh = true;
}

void UITask::factoryReset() {
  // Same wipe as app CMD_FACTORY_RESET: FS + NVS. Boot then mints a new pubkey
  // and UiPrefs is gone → first-boot preset/hash gate.
  if (!the_mesh.factoryReset()) {
    _nav->showFlash("reset fail", 1200, millis());
    _need_refresh = true;
    return;
  }
  delay(200);
  ESP.restart();
}

void UITask::playFactoryTune() {
#ifdef PIN_BUZZER
  // Force play even in stealth: unmute briefly so play() accepts the melody.
  const bool was_quiet = _buzzer.isQuiet();
  _buzzer.quiet(false);
  // Trailing rest so the driver releases the pin cleanly before wipe.
  _buzzer.play("r:d=4,o=5,b=380:8g,8a,8c6,8a,e6,8p,e6,8p,d6.,p,8p,8g,8a,8c6,8a,d6,8p,d6,8p,c6,8b,a.,32p");
  _buzzer.quiet(was_quiet);  // restore stealth mute; current RTTTL keeps running
#endif
}

void UITask::renderNow() {
  if (!_display || _asleep) return;
  if (_saver) {
    _nav->renderSaver(_display, _msgs, the_mesh, _node_prefs, _ui_prefs, millis() - _saver_t0);
    _need_refresh = false;
    return;
  }
  if (_hold_back_active) {
    // Hold-back draws via tickHoldBack slide blit; avoid clobbering mid-slide.
    return;
  }
  _nav->render(_display, _msgs, the_mesh, hasConnection(), _node_prefs, _ui_prefs);
  _need_refresh = false;
}

void UITask::loop() {
  if (!_display) return;

  uint32_t now = millis();

  if (_reboot_at != 0 && now >= _reboot_at) {
    syncWifiPref();   // Mode change → NodePrefs.wifi_enabled before reboot
    ESP.restart();
  }

#ifdef PIN_BUZZER
  if (_buzzer.isPlaying()) _buzzer.loop();
#endif

  if (_nav->consumeFlash(now)) {
    _need_refresh = true;
  }

#if defined(C6L_HAS_BLE)
  // BLE link came up (PIN accepted) or dropped: leave the pairing screen with a
  // confirmation once the phone/tablet is paired and connected.
  const bool ble_conn = c6lBleConnected();
  if (ble_conn != _was_connected) {
    _was_connected = ble_conn;
    if (ble_conn && _nav->modal == ModalKind::BlePin) {
      _nav->closeModal();
      _nav->showFlash("connected", 1500, now);
      wake(now);
    }
    _need_refresh = true;
  }
#endif

  // Animations (gliding pill, carousel, toast, pairing rings): ~60 fps while something moves
  if (_saver && (now - _last_anim_frame) >= SAVER_FRAME_MS) {
    _last_anim_frame = now;
    _need_refresh = true;
  } else if (!_saver && !_asleep && !_hold_back_active && _nav->animating(now) &&
             (now - _last_anim_frame) >= 16) {
    _last_anim_frame = now;
    _need_refresh = true;
  }

  // Finish deferred select after highlight blink
  if (_select_pending) {
    if (_nav->tickSelectBlink(now)) {
      runPendingSelect(now);
      renderNow();
    } else if (_nav->selectBlinkActive()) {
      _need_refresh = true;
    }
  }

  bool pressed = board.isButtonPressed();
  BtnEvent ev = _gestures.update(pressed, now);

  tickHoldBack(pressed, now);

  if (ev != BtnEvent::None) {
    bool was_asleep = _asleep || _saver;   // a press on the screensaver only wakes the menus
    wake(now);

    if (ev == BtnEvent::Long) {
      if (!was_asleep && !_select_pending) startHoldBack(now);
      renderNow();
    } else if (ev == BtnEvent::Triple) {
      cancelHoldBack();
      _nav->cancelSelectBlink();
      _select_pending = false;
      toggleStealth(now);
      renderNow();
    } else if (ev == BtnEvent::Double) {
      // Blink highlighted row, then select
      if (!was_asleep && !_hold_back_active && !_select_pending) {
        _nav->startSelectBlink(now);
        _select_pending = true;
        navBeep();
        _need_refresh = true;
        renderNow();
      } else {
        renderNow();
      }
    } else if (ev == BtnEvent::Click) {
      if (!was_asleep && !_hold_back_active && !_select_pending) {
        bool need_reboot = false;
        bool applied_preset = false;
        // A single click while the factory-reset modal is up cancels it (handled in nav).
        _nav->handle(BtnEvent::Click, _msgs, the_mesh, hasConnection(), now,
                    _node_prefs, _ui_prefs, &need_reboot, &applied_preset);
        navBeep();  // short tick for next-item / modal dismiss
        _need_refresh = true;
        renderNow();
      } else {
        renderNow();
      }
    }
  } else if (!_asleep && !_hold_back_active && !_select_pending &&
             _nav->modal != ModalKind::BlePin &&   // keep the PIN visible while pairing
             (now - _last_activity) >= SLEEP_MS) {
    if (!_saver && !_ui_prefs.saver) {
      sleepScreen();   // Settings → Device → Screensaver off: blank right away
    } else if (!_saver) {
      // Idle: floating clock first, then the panel goes fully off.
      _saver = true;
      _saver_t0 = now;
      _need_refresh = true;
    } else if ((now - _saver_t0) >= SAVER_MS) {
      sleepScreen();
    }
  }

  _led.tick(now, _msgs.unreadDmCount());

  if (!_asleep && (_need_refresh || _nav->flash_active || _hold_back_active ||
                   _nav->selectBlinkActive())) {
    renderNow();
  }
}
