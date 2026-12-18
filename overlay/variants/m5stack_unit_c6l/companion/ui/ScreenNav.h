#pragma once

#include "TinyListDraw.h"
#include "Theme.h"
#include <helpers/ui/SSD1306SPIDisplay.h>
#include "MessageRing.h"
#include "RelativeTime.h"
#include "ButtonGestures.h"
#include "RadioPresets.h"
#include "UiPrefs.h"
#include <helpers/AdvertDataHelpers.h>
#include <helpers/ContactInfo.h>
#include "../../../../examples/companion_radio/MyMesh.h"
#if defined(ENABLE_WIFI_INTERFACE)
  #include <WiFi.h>
#endif
#if defined(BLE_PIN_CODE) && defined(ESP32)
  #include <BLEDevice.h>
  #include <esp_bt.h>
  #include <esp_bt_main.h>
  #include <esp_gap_ble_api.h>
  #include <helpers/MultiSerialInterface.h>
  #include <helpers/esp32/SerialBLEInterface.h>
  // Companion link manager + BLE link, defined in examples/companion_radio/main.cpp
  extern MultiSerialInterface interface_manager;
  extern SerialBLEInterface bluetooth_interface;
  #define C6L_HAS_BLE 1
#endif

#if defined(C6L_HAS_BLE)
/** True when the BT controller and the Bluedroid host both started (fails e.g. when heap is short). */
static inline bool c6lBleStackOk() {
  return esp_bt_controller_get_status() == ESP_BT_CONTROLLER_STATUS_ENABLED &&
         esp_bluedroid_get_status() == ESP_BLUEDROID_STATUS_ENABLED;
}

/** Make the C6L discoverable now: turn the BLE link on (until reboot) and (re)start advertising. */
static inline void c6lBlePairNow(bool connected) {
  if (!c6lBleStackOk()) return;
  if (!interface_manager.isBluetoothEnabled()) {
    interface_manager.enableBluetooth();   // enable() starts advertising
  } else if (!connected) {
    BLEDevice::startAdvertising();
  }
}

/**
 * True once a phone/tablet is connected over BLE *and* has entered the PIN (the BLE
 * link only reports connected after authentication succeeds). Do not use
 * interface_manager.isConnected() here: USB and Grove serial links always report
 * "connected", even when disabled.
 */
static inline bool c6lBleConnected() {
  return interface_manager.isBluetoothEnabled() && bluetooth_interface.isConnected();
}

static inline int c6lBleBondCount() {
  return c6lBleStackOk() ? esp_ble_get_bond_device_num() : 0;
}

/** Forget every phone/tablet paired with the C6L (fixes stale pairings after a PIN change). */
static inline int c6lBleUnpairAll() {
  if (!c6lBleStackOk()) return -1;
  int n = esp_ble_get_bond_device_num();
  if (n <= 0) return 0;
  esp_ble_bond_dev_t* list = (esp_ble_bond_dev_t*)malloc(sizeof(esp_ble_bond_dev_t) * n);
  if (!list) return -1;
  esp_ble_get_bond_device_list(&n, list);
  for (int i = 0; i < n; i++) esp_ble_remove_bond_device(list[i].bd_addr);
  free(list);
  return n;
}
#endif

enum class C6lScreen : uint8_t {
  GestureHelp = 0,  // first-boot button instructions
  PresetSetup,      // first-boot radio preset gate
  Menu,
  Messages,
  MessageDetail,
  Reply,
  Contacts,       // favourites only + "other contacts"
  OtherContacts,  // non-favourites + "erase list"
  ContactDetail,
  Advert,         // menu label: Nodes
  Status,
  Settings,
  IfaceMenu,     // Settings → Interfaces
  LoRaSettings,  // Settings → LoRa
  PresetList,
  PathHash,
  ModeSetup,  // first-boot companion Mode (BLE/USB/WiFi/Grove)
  DeviceMenu, // Settings → Device: About · Factory reset
  NearbyMenu, // Nearby: Discover · Advert · Heard
  Discover,   // Nearby → Discover: repeaters answering a zero-hop discover request
};

enum class ModalKind : uint8_t {
  None = 0,
  Status,
  PickMode,
  PickUsbDbg,
  BlePin,
  BleMenu,   // Interfaces → BLE: Pair now · Unpair all · BLE info
  BleInfo,
  WifiStatus,
  Factory,
  AdvertPick,  // Nearby → Advert: Local (zero hop) / Flood
  PickClock,   // Settings → Device → Clock: screensaver time zone
  PickSound,   // Settings → Sound: On / Messages only / Off
};

struct CannedReply {
  const char* label;
  const char* text;
};

static const CannedReply C6L_CANNED[] = {
  {"Yes", "Yes"},
  {"No", "No"},
  {"Cant talk", "Can't talk right now"},
  {"Find me", "Please find me"},
  {"OMW", "On my way"},
  {"Help", "Help"},
};
static const int C6L_CANNED_N = sizeof(C6L_CANNED) / sizeof(C6L_CANNED[0]);

/** Home carousel: Messages · Contacts · Nearby · Settings (Status lives in Settings → Device → About). */
static const char* C6L_MENU[] = {"Messages", "Contacts", "Nearby", "Settings"};
static const int C6L_MENU_N = 4;

/** Contact.flags LSB = favourite (MeshCore companion protocol). */
static inline bool c6lContactIsFavorite(const ContactInfo& c) {
  return (c.flags & 0x01) != 0;
}

/** Settings root: Radio · Connection · Device */
static const int C6L_SETTINGS_N = 4;
static const char* const C6L_SOUND_ITEMS[3] = {"On", "Messages", "Off"};
static const char* const C6L_SOUND_SHORT[3] = {"on", "msgs", "off"};
/** Connection submenu: Mode · Bluetooth · WiFi · USB debug */
static const int C6L_IFACE_N = 4;
/** Radio submenu: Preset · Repeat · Path hash */
static const int C6L_LORA_N = 3;
/** Device submenu: About · Factory reset */
static const int C6L_DEVICE_N = 4;
/** Nearby submenu: Discover · Advert · Heard */
static const int C6L_NEARBY_N = 3;
static const char* C6L_ADVERT_ITEMS[2] = {"Local", "Flood"};

/** Node discovery (same control packets as MeshCore's simple_repeater / companion UI). */
#define C6L_CTL_NODE_DISCOVER_REQ  0x80
#define C6L_CTL_NODE_DISCOVER_RESP 0x90
static const int C6L_DISC_MAX = 8;
static constexpr uint32_t C6L_DISC_SCAN_MS = 5000;

struct C6lDiscNode {
  uint8_t prefix[8];
  char name[16];
  int8_t snr_in4;    // SNR of the reply as we hear it, x4
  int8_t snr_out4;   // SNR of our request at the node, x4
  uint8_t type;      // ADV_TYPE_*
};
/** About rows: node ID · contacts · MHz · link (PIN/IP) · free RAM */
static const int C6L_ABOUT_N = 5;

/** OLED labels for path_hash_mode 0/1/2 (1/2/3 byte hashes). */
static const char* C6L_HASH_LABELS[3] = {
  "1B 64 hops",
  "2B 32 hops",
  "3B 21 hops",
};

static const char* c6lSerialModeLabel(uint8_t mode) {
  if (mode == 1) return "USB";
  if (mode == 2) return "WiFi";
  if (mode == 3) return "Grove";
  return "BLE";
}

/** Mode pick-list labels (BLE/USB/WiFi[/Grove]); count = C6L_SERIAL_MODE_COUNT. */
static const char* C6L_SERIAL_MODE_ITEMS[4] = {"BLE", "USB", "WiFi", "Grove"};

/** Interfaces → BLE pick-list. */
static const char* C6L_BLE_MENU_ITEMS[3] = {"Pair now", "Unpair all", "BLE info"};
static const int C6L_BLE_MENU_N = 3;


/**
 * Screen tree + navigation for 64x48 companion UI.
 * Mesh I/O via the_mesh / UITask callbacks.
 */
class ScreenNav {
public:
  C6lScreen screen = C6lScreen::Menu;
  int menu_cursor = 0;
  int list_cursor = 0;
  int detail_idx = 0;
  int msg_cursor = 0;
  int reply_cursor = 0;
  int settings_cursor = 0;
  int iface_cursor = 0;
  int lora_cursor = 0;
  int device_cursor = 0;
  int nearby_cursor = 0;
  bool advert_flood = false;   // last Advert pick (read by UITask when want_advert)

  // Discover results
  C6lDiscNode disc[C6L_DISC_MAX];
  int disc_n = 0;
  uint32_t disc_tag = 0;
  uint32_t disc_t0 = 0;
  bool disc_sent = false;
  bool disc_end_shown = true;   // end-of-scan tick/cross already played
  int about_cursor = 0;
  int preset_cursor = 0;
  int path_cursor = 0;
  int mode_cursor = 1;    // first-boot ModeSetup default: USB
  int detail_cursor = 0;  // ContactDetail row (0 = favourite toggle)
  int help_page = 0;      // GestureHelp page 0..1
  uint8_t detail_pub[PUB_KEY_SIZE] = {};
  bool detail_has_key = false;
  C6lScreen contact_detail_from = C6lScreen::Contacts;

  // Unified modal (factory / picks / status / BLE PIN / WiFi status)
  ModalKind modal = ModalKind::None;
  int modal_cursor = 0;

  bool modalActive() const { return modal != ModalKind::None; }

  void closeModal() { modal = ModalKind::None; modal_cursor = 0; }

  void openFactoryConfirm() {
    flash_active = false;
    modal = ModalKind::Factory;
    modal_cursor = 0;
  }

  void openPickMode(UiPrefs& ui) {
    flash_active = false;
    modal = ModalKind::PickMode;
    modal_cursor = (int)ui.serial_mode;
    if (modal_cursor < 0 || modal_cursor > C6L_SERIAL_MODE_MAX) modal_cursor = 0;
  }

  void openPickUsbDbg(UiPrefs& ui) {
    flash_active = false;
    modal = ModalKind::PickUsbDbg;
    modal_cursor = ui.usb_debug ? 0 : 1;  // 0=ON 1=OFF
  }

  void openBlePinModal() {
    flash_active = false;
    modal = ModalKind::BlePin;
    modal_cursor = 0;
  }

  void openBleMenu() {
    flash_active = false;
    modal = ModalKind::BleMenu;
    modal_cursor = 0;
  }

  /** WiFi companion status: IP :port when Mode=WiFi and connected. */
  void openWifiStatusModal(UiPrefs& ui) {
    flash_active = false;
    modal = ModalKind::WifiStatus;
    modal_cursor = 0;
#if !defined(ENABLE_WIFI_INTERFACE)
    (void)ui;
    strncpy(flash_text, "no WiFi", sizeof(flash_text) - 1);
#else
    // MeshCore 1.19: effective SSID = NodePrefs (CLI "set wifi.ssid") or -D WIFI_SSID
    extern char wifi_ssid[33];
#ifndef TCP_PORT
    const int tcp_port = 5000;
#else
    const int tcp_port = TCP_PORT;
#endif
    if (ui.serial_mode != 2) {
      strncpy(flash_text, "Mode not WiFi", sizeof(flash_text) - 1);
    } else if (wifi_ssid[0] == 0) {
      strncpy(flash_text, "no SSID", sizeof(flash_text) - 1);
    } else if (WiFi.status() != WL_CONNECTED) {
      strncpy(flash_text, "not connected", sizeof(flash_text) - 1);
    } else {
      IPAddress ip = WiFi.localIP();
      snprintf(flash_text, sizeof(flash_text), "%d.%d.%d.%d :%d",
               ip[0], ip[1], ip[2], ip[3], tcp_port);
    }
#endif
    flash_text[sizeof(flash_text) - 1] = 0;
  }

  /** Update status modal text. */
  void setModalStatus(const char* text) {
    strncpy(flash_text, text ? text : "", sizeof(flash_text) - 1);
    flash_text[sizeof(flash_text) - 1] = 0;
  }

  static int settingsCount() { return C6L_SETTINGS_N; }


  // Double-click select blink (highlight flash before action)
  bool select_blink_active = false;
  uint32_t select_blink_start = 0;
  static constexpr uint32_t SELECT_BLINK_HALF_MS = 55;
  static constexpr int SELECT_BLINK_HALVES = 6;  // 3 full on/off cycles

  void startSelectBlink(uint32_t now) {
    select_blink_active = true;
    select_blink_start = now;
  }

  bool selectBlinkActive() const { return select_blink_active; }

  /** true = draw cursor highlighted; false = off phase of blink. */
  bool selectCursorLit(uint32_t now) const {
    if (!select_blink_active) return true;
    return ((now - select_blink_start) / SELECT_BLINK_HALF_MS) % 2 == 0;
  }

  /** Returns true when blink just finished (caller should run pending select). */
  bool tickSelectBlink(uint32_t now) {
    if (!select_blink_active) return false;
    if (now - select_blink_start >= SELECT_BLINK_HALF_MS * (uint32_t)SELECT_BLINK_HALVES) {
      select_blink_active = false;
      return true;
    }
    return false;
  }

  void cancelSelectBlink() { select_blink_active = false; }

  // Flash / bordered popup
  bool flash_active = false;
  bool popup_to_menu = false;
  char flash_text[32];
  uint32_t flash_until = 0;
  static constexpr uint32_t POPUP_MS = 2500;

  void showFlash(const char* text, uint32_t ms, uint32_t now) {
    strncpy(flash_text, text ? text : "", sizeof(flash_text) - 1);
    flash_text[sizeof(flash_text) - 1] = 0;
    flash_active = true;
    popup_to_menu = false;
    flash_until = now + ms;
  }

  void showPopup(const char* text, uint32_t now, bool return_to_menu) {
    strncpy(flash_text, text ? text : "", sizeof(flash_text) - 1);
    flash_text[sizeof(flash_text) - 1] = 0;
    flash_active = true;
    popup_to_menu = return_to_menu;
    flash_until = now + POPUP_MS;
  }

  bool consumeFlash(uint32_t now) {
    if (flash_active && now >= flash_until) {
      flash_active = false;
      if (popup_to_menu) {
        screen = C6lScreen::Menu;
        popup_to_menu = false;
      }
      return true;
    }
    return false;
  }

  void dismissPopup() {
    if (!flash_active) return;
    flash_active = false;
    if (popup_to_menu) {
      screen = C6lScreen::Menu;
      popup_to_menu = false;
    }
  }

  void initFromPrefs(const UiPrefs& ui) {
    if (ui.radio_setup_done) {
      screen = C6lScreen::Menu;
    } else if (ui.last_preset >= 0 && ui.last_preset < C6L_PRESET_N) {
      // Preset chosen; Mode gate next (hash skipped — default 2B applied with preset)
      screen = C6lScreen::ModeSetup;
      mode_cursor = 1;  // USB default
    } else {
      screen = C6lScreen::GestureHelp;
      help_page = 0;
      preset_cursor = 0;
    }
  }

  /** True if long-hold go-back can leave this screen. */
  bool canGoBack() const {
    if (modalActive()) return true;  // hold cancels modal
    return screen != C6lScreen::Menu
        && screen != C6lScreen::GestureHelp
        && screen != C6lScreen::PresetSetup
        && screen != C6lScreen::ModeSetup;
  }

  /** Parent screen for go-back preview (no state mutation). */
  C6lScreen parentScreen() const {
    if (modalActive()) return screen;  // cancel modal stays on same screen
    switch (screen) {
      case C6lScreen::GestureHelp:
      case C6lScreen::PresetSetup:
      case C6lScreen::ModeSetup:
      case C6lScreen::Menu:
        return screen;
      case C6lScreen::Messages:
      case C6lScreen::Contacts:
      case C6lScreen::NearbyMenu:
      case C6lScreen::Settings:
        return C6lScreen::Menu;
      case C6lScreen::Advert:
      case C6lScreen::Discover:
        return C6lScreen::NearbyMenu;
      case C6lScreen::Status:
        return C6lScreen::DeviceMenu;
      case C6lScreen::OtherContacts:
        return C6lScreen::Contacts;
      case C6lScreen::MessageDetail:
        return C6lScreen::Messages;
      case C6lScreen::Reply:
        return C6lScreen::MessageDetail;
      case C6lScreen::ContactDetail:
        return contact_detail_from;
      case C6lScreen::IfaceMenu:
      case C6lScreen::LoRaSettings:
      case C6lScreen::DeviceMenu:
        return C6lScreen::Settings;
      case C6lScreen::PathHash:
        return C6lScreen::LoRaSettings;
      case C6lScreen::PresetList:
        return C6lScreen::LoRaSettings;
      default:
        return C6lScreen::Menu;
    }
  }

  /** Navigate up one level. Returns true if left a screen. */
  bool goBack() {
    if (modalActive()) {  // hold-to-back cancels modal first
      closeModal();
      flash_active = false;
      return true;
    }
    dismissPopup();
    switch (screen) {
      case C6lScreen::GestureHelp:
      case C6lScreen::PresetSetup:
      case C6lScreen::ModeSetup:
        return false;
      case C6lScreen::Menu:
        return false;
      case C6lScreen::Messages:
      case C6lScreen::Contacts:
      case C6lScreen::NearbyMenu:
      case C6lScreen::Settings:
        screen = C6lScreen::Menu;
        return true;
      case C6lScreen::Advert:
      case C6lScreen::Discover:
        screen = C6lScreen::NearbyMenu;
        return true;
      case C6lScreen::Status:
        screen = C6lScreen::DeviceMenu;
        return true;
      case C6lScreen::OtherContacts:
        list_cursor = 0;
        screen = C6lScreen::Contacts;
        return true;
      case C6lScreen::MessageDetail:
        screen = C6lScreen::Messages;
        return true;
      case C6lScreen::Reply:
        screen = C6lScreen::MessageDetail;
        return true;
      case C6lScreen::ContactDetail:
        screen = contact_detail_from;
        detail_has_key = false;
        return true;
      case C6lScreen::IfaceMenu:
      case C6lScreen::LoRaSettings:
      case C6lScreen::DeviceMenu:
        screen = C6lScreen::Settings;
        return true;
      case C6lScreen::PathHash:
        screen = C6lScreen::LoRaSettings;
        return true;
      case C6lScreen::PresetList:
        screen = C6lScreen::LoRaSettings;
        return true;
      default:
        screen = C6lScreen::Menu;
        return true;
    }
  }

  void enterSection(uint32_t now, MessageRing& msgs, MyMesh& mesh) {
    switch (menu_cursor) {
      case 0:
        screen = C6lScreen::Messages;
        list_cursor = 0;
        if (msgs.count() == 0) showPopup("This place is empty", now, true);
        break;
      case 1:
        screen = C6lScreen::Contacts;
        list_cursor = 0;
        if (mesh.getNumContacts() <= 0) showPopup("Nobody here", now, true);
        break;
      case 2:
        screen = C6lScreen::NearbyMenu;
        nearby_cursor = 0;
        break;
      case 3:
        screen = C6lScreen::Settings;
        settings_cursor = 0;
        break;
      default:
        break;
    }
  }

  static int collectChatAdverts(MyMesh& mesh, AdvertPath* out) {
    AdvertPath all[ADVERT_PATH_TABLE_SIZE];
    mesh.getRecentlyHeard(all, ADVERT_PATH_TABLE_SIZE);
    int n = 0;
    for (int i = 0; i < ADVERT_PATH_TABLE_SIZE; i++) {
      if (all[i].recv_timestamp == 0) continue;
      if (all[i].type != ADV_TYPE_CHAT) continue;
      if (all[i].name[0] == 0) continue;
      out[n++] = all[i];
    }
    return n;
  }

  /** Real contacts only (skip MAX_ANON_CONTACTS slots). display_idx is 0..getNumContacts()-1. */
  static bool getRealContact(MyMesh& mesh, int display_idx, ContactInfo& dest) {
    if (display_idx < 0) return false;
    ContactsIterator it = mesh.startContactsIterator();
    ContactInfo c;
    int i = 0;
    while (it.hasNext(&mesh, c)) {
      if (i == display_idx) {
        dest = c;
        return true;
      }
      i++;
    }
    return false;
  }

  static int countFavorites(MyMesh& mesh) {
    int n = 0;
    ContactsIterator it = mesh.startContactsIterator();
    ContactInfo c;
    while (it.hasNext(&mesh, c)) {
      if (c6lContactIsFavorite(c)) n++;
    }
    return n;
  }

  static int countOthers(MyMesh& mesh) {
    int n = 0;
    ContactsIterator it = mesh.startContactsIterator();
    ContactInfo c;
    while (it.hasNext(&mesh, c)) {
      if (!c6lContactIsFavorite(c)) n++;
    }
    return n;
  }

  /** Favourites list: 0..fav-1 = contacts, last row = "other contacts". */
  static int favoritesListCount(MyMesh& mesh) {
    return countFavorites(mesh) + 1;
  }

  /** Other list: row 0 = "erase list", then non-favourites. */
  static int othersListCount(MyMesh& mesh) {
    return countOthers(mesh) + 1;
  }

  static bool getFavoriteContact(MyMesh& mesh, int fav_idx, ContactInfo& dest) {
    if (fav_idx < 0) return false;
    ContactsIterator it = mesh.startContactsIterator();
    ContactInfo c;
    int i = 0;
    while (it.hasNext(&mesh, c)) {
      if (!c6lContactIsFavorite(c)) continue;
      if (i == fav_idx) {
        dest = c;
        return true;
      }
      i++;
    }
    return false;
  }

  static bool getOtherContact(MyMesh& mesh, int other_idx, ContactInfo& dest) {
    if (other_idx < 0) return false;
    ContactsIterator it = mesh.startContactsIterator();
    ContactInfo c;
    int i = 0;
    while (it.hasNext(&mesh, c)) {
      if (c6lContactIsFavorite(c)) continue;
      if (i == other_idx) {
        dest = c;
        return true;
      }
      i++;
    }
    return false;
  }

  static bool lookupDetailContact(MyMesh& mesh, const uint8_t* pub, ContactInfo& dest) {
    if (!pub) return false;
    ContactInfo* p = mesh.lookupContactByPubKey(pub, PUB_KEY_SIZE);
    if (!p) return false;
    dest = *p;
    return true;
  }

  static int contactDetailRowCount(const ContactInfo& c) {
    int n = 4;  // fav, name, pubkey, hops
    if (c.gps_lat != 0 || c.gps_lon != 0) n += 1;
    return n;
  }

  void openContactDetail(const ContactInfo& c, C6lScreen from) {
    memcpy(detail_pub, c.id.pub_key, PUB_KEY_SIZE);
    detail_has_key = true;
    contact_detail_from = from;
    detail_cursor = 0;
    screen = C6lScreen::ContactDetail;
  }

  /**
   * Build Nodes list order: unknown (not in contacts) first, optional "----", then known.
   * out_map[i] = index into recent[], or -1 for separator.
   */
  static int buildNodesRows(MyMesh& mesh, const AdvertPath* recent, int chat_n,
                            int* out_map, int max_out) {
    if (!recent || !out_map || max_out <= 0) return 0;
    int n = 0;
    int known_start = -1;
    for (int pass = 0; pass < 2; pass++) {
      bool want_known = (pass == 1);
      if (pass == 1 && n > 0) {
        // Only insert separator if both sides have entries
        int unknowns = n;
        int knowns = 0;
        for (int i = 0; i < chat_n; i++) {
          bool in = mesh.lookupContactByPubKey(recent[i].pub_key, PUB_KEY_SIZE) != nullptr;
          if (in) knowns++;
        }
        if (unknowns > 0 && knowns > 0 && n < max_out) {
          out_map[n++] = -1;
          known_start = n;
        }
      }
      for (int i = 0; i < chat_n && n < max_out; i++) {
        bool in = mesh.lookupContactByPubKey(recent[i].pub_key, PUB_KEY_SIZE) != nullptr;
        if (in != want_known) continue;
        out_map[n++] = i;
      }
    }
    (void)known_start;
    return n;
  }

  /** Click = next; Double = select/enter. Returns true if UI should beep. */
  bool handle(BtnEvent ev, MessageRing& msgs, MyMesh& mesh, bool connected, uint32_t now,
              NodePrefs* prefs, UiPrefs& ui, bool* need_reboot, bool* applied_preset,
              bool* want_advert = nullptr,
              bool* want_factory = nullptr, bool* want_repeat = nullptr,
              bool* applied_mode = nullptr) {
    (void)connected;
    if (need_reboot) *need_reboot = false;
    if (applied_preset) *applied_preset = false;
    if (want_advert) *want_advert = false;
    if (want_factory) *want_factory = false;
    if (want_repeat) *want_repeat = false;
    if (applied_mode) *applied_mode = false;
    if (ev != BtnEvent::Click && ev != BtnEvent::Double) return false;

    bool select = (ev == BtnEvent::Double);

    // A press during the advert/discover animation just closes it
    if (radio_anim_active) {
      radio_anim_active = false;
      return false;
    }

    // Interactive modals first
    if (modal == ModalKind::Factory) {
      if (select) {
        closeModal();
        if (want_factory) *want_factory = true;
        return true;
      }
      closeModal();  // click cancels
      return false;
    }

    if (modal == ModalKind::PickMode) {
      if (!select) {
        modal_cursor = (modal_cursor + 1) % C6L_SERIAL_MODE_COUNT;
        return false;
      }
      ui.serial_mode = (uint8_t)modal_cursor;
      ui.save();
      closeModal();
      char line[16];
      snprintf(line, sizeof(line), "%s mode", c6lSerialModeLabel(ui.serial_mode));
      showFlash(line, 900, now);
      if (need_reboot) *need_reboot = true;
      return true;
    }

    if (modal == ModalKind::PickUsbDbg) {
      if (!select) {
        modal_cursor = (modal_cursor + 1) % 2;
        return false;
      }
      ui.usb_debug = (modal_cursor == 0) ? 1 : 0;
      ui.save();
      closeModal();
      showFlash(ui.usb_debug ? "debug ON" : "debug OFF", 900, now);
      if (need_reboot) *need_reboot = true;
      return true;
    }

    if (modal == ModalKind::BlePin || modal == ModalKind::BleInfo) {
      if (select) {
        closeModal();
        return true;
      }
      return false;
    }

    if (modal == ModalKind::BleMenu) {
      if (!select) {
        modal_cursor = (modal_cursor + 1) % C6L_BLE_MENU_N;
        return false;
      }
#if defined(C6L_HAS_BLE)
      if (modal_cursor == 0) {          // Pair now
        c6lBlePairNow(connected);
        modal = ModalKind::BlePin;
        modal_cursor = 0;
      } else if (modal_cursor == 1) {   // Unpair all
        int n = c6lBleUnpairAll();
        closeModal();
        char line[16];
        if (n < 0) snprintf(line, sizeof(line), "BLE error");
        else snprintf(line, sizeof(line), "%d unpaired", n);
        showFlash(line, 1200, now);
      } else {                          // BLE info
        modal = ModalKind::BleInfo;
        modal_cursor = 0;
      }
#else
      closeModal();
      showFlash("no BLE", 900, now);
#endif
      return true;
    }

    if (modal == ModalKind::PickSound) {
      if (!select) {
        modal_cursor = (modal_cursor + 1) % 3;
        return false;
      }
      ui.sound = (uint8_t)modal_cursor;
      ui.save();
      closeModal();
      static const char* const msg[3] = {"sound on", "alerts only", "sound off"};
      showFlash(msg[ui.sound], 900, now);
      return true;
    }

    if (modal == ModalKind::PickClock) {
      if (!select) {
        modal_cursor = (modal_cursor + 1) % C6lTheme::CLOCK_ZONE_N;
        return false;
      }
      ui.clock_zone = (uint8_t)modal_cursor;
      ui.save();
      closeModal();
      showFlash(ui.clock_zone ? "clock set" : "clock off", 900, now);
      return true;
    }

    if (modal == ModalKind::AdvertPick) {
      if (!select) {
        modal_cursor = (modal_cursor + 1) % 2;
        return false;
      }
      advert_flood = (modal_cursor == 1);
      closeModal();
      if (want_advert) *want_advert = true;
      return true;
    }

    if (modal == ModalKind::WifiStatus) {
      if (select) {
        closeModal();
        return true;
      }
      return false;
    }

    if (flash_active) {
      dismissPopup();
      return false;
    }

    if (screen == C6lScreen::GestureHelp) {
      if (!select) {
        if (help_page < 1) help_page++;
        return false;
      }
      if (help_page < 1) {
        help_page++;
        return false;
      }
      screen = C6lScreen::PresetSetup;
      preset_cursor = 0;
      return true;
    }

    if (screen == C6lScreen::PresetSetup) {
      if (!select) {
        preset_cursor = (preset_cursor + 1) % C6L_PRESET_N;
        return false;
      }
      if (applied_preset) *applied_preset = true;
      return true;
    }

    if (screen == C6lScreen::Menu) {
      if (!select) {
        menu_cursor = (menu_cursor + 1) % C6L_MENU_N;
        return false;
      }
      enterSection(now, msgs, mesh);
      return true;
    }

    if (screen == C6lScreen::Messages) {
      int n = msgs.count();
      if (n <= 0) {
        showPopup("This place is empty", now, true);
        return false;
      }
      if (!select) {
        list_cursor = (list_cursor + 1) % n;
        return false;
      }
      detail_idx = list_cursor;
      msg_cursor = 0;   // scroll position (lines)
      msgs.markRead(detail_idx);
      screen = C6lScreen::MessageDetail;
      return true;
    }

    if (screen == C6lScreen::MessageDetail) {
      if (!select) {
        // click scrolls the bubble one line; wraps to the top after the Reply chip
        int maxs = detailMaxScroll(msgs);
        msg_cursor = (msg_cursor >= maxs) ? 0 : msg_cursor + 1;
        return false;
      }
      const MsgRingEntry* m = msgs.get(detail_idx);
      if (m && !m->is_dm) {
        showFlash("DM only", 900, now);
        return false;
      }
      reply_cursor = 0;
      screen = C6lScreen::Reply;
      return true;
    }

    if (screen == C6lScreen::Reply) {
      if (!select) {
        reply_cursor = (reply_cursor + 1) % C6L_CANNED_N;
        return false;
      }
      const MsgRingEntry* m = msgs.get(detail_idx);
      if (m && m->is_dm) {
        ContactInfo* c = nullptr;
        if (m->has_prefix) c = mesh.lookupContactByPubKey(m->pub_prefix, 7);
        if (!c) c = mesh.searchContactsByPrefix(m->name);
        if (c) {
          uint32_t ack = 0, timeout = 0;
          uint32_t ts = mesh.getRTCClock()->getCurrentTime();
          mesh.sendMessage(*c, ts, 0, C6L_CANNED[reply_cursor].text, ack, timeout);
          msgs.markRead(detail_idx);
          char flash[16];
          TinyListDraw::clip(flash, sizeof(flash), C6L_CANNED[reply_cursor].text, 12);
          char line[20];
          snprintf(line, sizeof(line), "sent %s", flash);
          showFlash(line, 900, now);
        } else {
          showFlash("no contact", 900, now);
        }
      } else {
        showFlash("DM only", 900, now);
      }
      list_cursor = detail_idx;
      screen = C6lScreen::Messages;
      return true;
    }

    if (screen == C6lScreen::Contacts) {
      int nc = mesh.getNumContacts();
      if (nc <= 0) {
        showPopup("Nobody here", now, true);
        return false;
      }
      int rows = favoritesListCount(mesh);
      if (!select) {
        list_cursor = (list_cursor + 1) % rows;
        return false;
      }
      int fav_n = countFavorites(mesh);
      if (list_cursor == fav_n) {
        // last row → other contacts
        list_cursor = 0;
        screen = C6lScreen::OtherContacts;
        return true;
      }
      ContactInfo c;
      if (getFavoriteContact(mesh, list_cursor, c)) {
        openContactDetail(c, C6lScreen::Contacts);
        return true;
      }
      return false;
    }

    if (screen == C6lScreen::OtherContacts) {
      int rows = othersListCount(mesh);
      if (!select) {
        list_cursor = (list_cursor + 1) % rows;
        return false;
      }
      if (list_cursor == 0) {
        int n = mesh.eraseNonFavoriteContacts();
        char line[16];
        snprintf(line, sizeof(line), "erased %d", n);
        showFlash(line, 1000, now);
        list_cursor = 0;
        return true;
      }
      ContactInfo c;
      if (getOtherContact(mesh, list_cursor - 1, c)) {
        openContactDetail(c, C6lScreen::OtherContacts);
        return true;
      }
      return false;
    }

    if (screen == C6lScreen::ContactDetail) {
      ContactInfo c;
      if (!detail_has_key || !lookupDetailContact(mesh, detail_pub, c)) {
        screen = contact_detail_from;
        return true;
      }
      int rows = contactDetailRowCount(c);
      if (!select) {
        detail_cursor = (detail_cursor + 1) % rows;
        return false;
      }
      if (detail_cursor == 0) {
        bool next = !c6lContactIsFavorite(c);
        if (mesh.setContactFavorite(detail_pub, next)) {
          showFlash(next ? "Fav ON" : "Fav OFF", 800, now);
        }
        return true;
      }
      return false;
    }

    if (screen == C6lScreen::NearbyMenu) {
      if (!select) {
        nearby_cursor = (nearby_cursor + 1) % C6L_NEARBY_N;
        return false;
      }
      if (nearby_cursor == 0) {
        screen = C6lScreen::Discover;
        list_cursor = 0;
        startDiscover(mesh, now);
      } else if (nearby_cursor == 1) {
        flash_active = false;
        modal = ModalKind::AdvertPick;
        modal_cursor = advert_flood ? 1 : 0;
      } else {
        AdvertPath recent[ADVERT_PATH_TABLE_SIZE];
        if (collectChatAdverts(mesh, recent) == 0) {
          showFlash("No one heard", 1200, now);
          return false;
        }
        screen = C6lScreen::Advert;
        list_cursor = 0;
      }
      return true;
    }

    if (screen == C6lScreen::Discover) {
      int rows = 1 + disc_n;   // row 0 = Scan again
      if (!select) {
        list_cursor = (list_cursor + 1) % rows;
        return false;
      }
      if (list_cursor == 0) {
        if (!discScanning(now)) startDiscover(mesh, now);
        return true;
      }
      const C6lDiscNode& n = disc[list_cursor - 1];
      char line[32];
      snprintf(line, sizeof(line), "in %.1f dB\nout %.1f dB", n.snr_in4 / 4.0, n.snr_out4 / 4.0);
      showFlash(line, 1800, now);
      return true;
    }

    if (screen == C6lScreen::Advert) {
      AdvertPath recent[ADVERT_PATH_TABLE_SIZE];
      int chat_n = collectChatAdverts(mesh, recent);
      if (chat_n <= 0) {
        screen = C6lScreen::NearbyMenu;
        showFlash("No one heard", 1200, now);
        return false;
      }
      int map[ADVERT_PATH_TABLE_SIZE + 1];
      int rows = buildNodesRows(mesh, recent, chat_n, map, ADVERT_PATH_TABLE_SIZE + 1);
      if (rows <= 0) return false;
      if (!select) {
        list_cursor = (list_cursor + 1) % rows;
        return false;
      }
      int ai = map[list_cursor];
      if (ai < 0) return true;  // separator
      if (ai >= 0 && ai < chat_n) {
        int rc = mesh.addContactFromRecent(recent[ai].pub_key);
        if (rc == 1) showFlash("added", 1000, now);
        else if (rc == 2) showFlash("known", 1000, now);
        else showFlash("fail", 1000, now);
      }
      return true;
    }

    if (screen == C6lScreen::Status) {
      if (!select) about_cursor = (about_cursor + 1) % C6L_ABOUT_N;
      return false;
    }

    if (screen == C6lScreen::Settings) {
      if (!select) {
        settings_cursor = (settings_cursor + 1) % settingsCount();
        return false;
      }
      switch (settings_cursor) {
        case 0:
          screen = C6lScreen::LoRaSettings;
          lora_cursor = 0;
          break;
        case 1:
          screen = C6lScreen::IfaceMenu;
          iface_cursor = 0;
          break;
        case 2:
          screen = C6lScreen::DeviceMenu;
          device_cursor = 0;
          break;
        case 3:
          flash_active = false;
          modal = ModalKind::PickSound;
          modal_cursor = ui.sound < 3 ? ui.sound : 0;
          break;
      }
      return true;
    }

    if (screen == C6lScreen::DeviceMenu) {
      if (!select) {
        device_cursor = (device_cursor + 1) % C6L_DEVICE_N;
        return false;
      }
      switch (device_cursor) {
        case 0:
          screen = C6lScreen::Status;
          about_cursor = 0;
          break;
        case 1:   // Screensaver on/off: toggles in place
          ui.saver = ui.saver ? 0 : 1;
          ui.save();
          showFlash(ui.saver ? "saver on" : "saver off", 900, now);
          break;
        case 2:
          flash_active = false;
          modal = ModalKind::PickClock;
          modal_cursor = ui.clock_zone < C6lTheme::CLOCK_ZONE_N ? ui.clock_zone : 0;
          break;
        case 3:
          openFactoryConfirm();
          break;
      }
      return true;
    }

    if (screen == C6lScreen::IfaceMenu) {
      if (!select) {
        iface_cursor = (iface_cursor + 1) % C6L_IFACE_N;
        return false;
      }
      switch (iface_cursor) {
        case 0:
          openPickMode(ui);
          break;
        case 1:
          openBleMenu();
          break;
        case 2:
          openWifiStatusModal(ui);
          break;
        case 3:
          openPickUsbDbg(ui);
          break;
      }
      return true;
    }

    if (screen == C6lScreen::LoRaSettings) {
      if (!select) {
        lora_cursor = (lora_cursor + 1) % C6L_LORA_N;
        return false;
      }
      if (lora_cursor == 2) {
        screen = C6lScreen::PathHash;
        path_cursor = prefs ? prefs->path_hash_mode : 0;
        if (path_cursor > 2) path_cursor = 0;
        return true;
      }
      if (lora_cursor == 0) {
        if (prefs && prefs->isRepeatEn()) {
          showFlash("locked", 800, now);
          return true;
        }
        screen = C6lScreen::PresetList;
        preset_cursor = (ui.last_preset >= 0) ? ui.last_preset : 0;
        return true;
      }
      if (want_repeat) *want_repeat = true;
      return true;
    }

    if (screen == C6lScreen::PresetList) {
      // Belt-and-suspenders: preset picker is locked while client-repeat is on
      if (prefs && prefs->isRepeatEn()) {
        screen = C6lScreen::LoRaSettings;
        showFlash("locked", 800, now);
        return true;
      }
      if (!select) {
        preset_cursor = (preset_cursor + 1) % C6L_PRESET_N;
        return false;
      }
      if (applied_preset) *applied_preset = true;
      return true;
    }

    if (screen == C6lScreen::PathHash) {
      if (!select) {
        path_cursor = (path_cursor + 1) % 3;
        return false;
      }
      if (prefs) {
        prefs->path_hash_mode = (uint8_t)path_cursor;
        mesh.savePrefs();
        showFlash("hash saved", 800, now);
      }
      screen = C6lScreen::LoRaSettings;
      return true;
    }

    if (screen == C6lScreen::ModeSetup) {
      if (!select) {
        mode_cursor = (mode_cursor + 1) % C6L_SERIAL_MODE_COUNT;
        return false;
      }
      if (applied_mode) *applied_mode = true;
      return true;
    }

    return false;
  }

  // ------------------------------------------------------------------ discover

  bool discScanning(uint32_t now) const { return disc_sent && (now - disc_t0) < C6L_DISC_SCAN_MS; }

  /** Zero-hop "who is there?" request; repeaters in direct range answer with their key prefix + SNR. */
  void startDiscover(MyMesh& mesh, uint32_t now) {
    uint8_t cmd[6];
    cmd[0] = C6L_CTL_NODE_DISCOVER_REQ | 1;   // prefix-only answers
    cmd[1] = 0xFF;                            // any node type
    mesh.getRNG()->random((uint8_t*)&disc_tag, 4);
    memcpy(&cmd[2], &disc_tag, 4);
    disc_n = 0;
    disc_sent = false;
    mesh::Packet* req = mesh.createControlData(cmd, sizeof(cmd));
    if (!req) {
      showFlash("radio busy", 1000, now);
      return;
    }
    mesh.sendZeroHop(req);
    disc_sent = true;
    disc_t0 = now;
    disc_end_shown = false;
  }

  /** Called from UITask::onControlDataRecv for every control packet. */
  void onDiscoverResponse(const mesh::Packet* pkt, MyMesh& mesh, float snr_in) {
    if (!pkt || pkt->payload_len < 14) return;
    if ((pkt->payload[0] & 0xF0) != C6L_CTL_NODE_DISCOVER_RESP) return;
    // replies to a discover started from the app: count them on the radar animation
    if (radio_anim_active && radio_anim_kind == 1 &&
        (millis() - radio_anim_t0) < C6lTheme::DISCOVER_ACTIVE_MS) radio_anim_replies++;
    if (!disc_sent || memcmp(&pkt->payload[2], &disc_tag, 4) != 0) return;
    const uint8_t* prefix = &pkt->payload[6];
    for (int i = 0; i < disc_n; i++) {
      if (memcmp(disc[i].prefix, prefix, 8) == 0) return;   // duplicate (e.g. retransmit)
    }
    if (disc_n >= C6L_DISC_MAX) return;
    C6lDiscNode& n = disc[disc_n++];
    memcpy(n.prefix, prefix, 8);
    n.type = pkt->payload[0] & 0x0F;
    n.snr_out4 = (int8_t)pkt->payload[1];
    float s4 = snr_in * 4.f;
    n.snr_in4 = (int8_t)(s4 > 127.f ? 127 : (s4 < -128.f ? -128 : s4));
    n.name[0] = 0;
    ContactInfo* c = mesh.lookupContactByPubKey(prefix, 8);
    if (c) {
      strncpy(n.name, c->name, sizeof(n.name) - 1);
    } else {
      AdvertPath recent[ADVERT_PATH_TABLE_SIZE];
      int k = mesh.getRecentlyHeard(recent, ADVERT_PATH_TABLE_SIZE);
      for (int i = 0; i < k; i++) {
        if (recent[i].recv_timestamp && memcmp(recent[i].pub_key, prefix, 8) == 0) {
          strncpy(n.name, recent[i].name, sizeof(n.name) - 1);
          break;
        }
      }
    }
    n.name[sizeof(n.name) - 1] = 0;
    if (!n.name[0]) {
      snprintf(n.name, sizeof(n.name), "%02x%02x%02x%02x", prefix[0], prefix[1], prefix[2], prefix[3]);
    }
  }

  // ------------------------------------------------------------------ radio animation

  bool radio_anim_active = false;
  uint8_t radio_anim_kind = 0;    // 0 = advert, 1 = discover, 2 = message sent
  char radio_anim_to[24] = "";    // recipient (kind 2)
  bool radio_anim_flood = false;
  uint32_t radio_anim_t0 = 0;
  int radio_anim_replies = 0;
  // active phase + "done" phase (tick / cross), then back to the screen underneath
  static constexpr uint32_t RADIO_ANIM_ADVERT_MS = C6lTheme::ADVERT_ACTIVE_MS + C6lTheme::DONE_MS;
  static constexpr uint32_t RADIO_ANIM_DISCOVER_MS = C6lTheme::DISCOVER_ACTIVE_MS + C6lTheme::DONE_MS;
  static constexpr uint32_t RADIO_ANIM_SENT_MS = 2000;

  /** "Message sent" animation (app sent a text to a contact or a channel). */
  void startSentAnim(const char* to, bool is_channel, uint32_t now) {
    startRadioAnim(2, is_channel, now);
    strncpy(radio_anim_to, to ? to : "?", sizeof(radio_anim_to) - 1);
    radio_anim_to[sizeof(radio_anim_to) - 1] = 0;
  }

  /** Full-screen advert / discover animation (app request or C6L menu). */
  void startRadioAnim(uint8_t kind, bool flood, uint32_t now) {
    radio_anim_active = true;
    radio_anim_kind = kind;
    radio_anim_flood = flood;
    radio_anim_t0 = now;
    radio_anim_replies = 0;
    flash_active = false;
  }

  bool radioAnimRunning(uint32_t now) {
    if (!radio_anim_active) return false;
    uint32_t dur = radio_anim_kind == 1 ? RADIO_ANIM_DISCOVER_MS
                 : radio_anim_kind == 2 ? RADIO_ANIM_SENT_MS : RADIO_ANIM_ADVERT_MS;
    if (now - radio_anim_t0 >= dur) radio_anim_active = false;
    return radio_anim_active;
  }

  // ------------------------------------------------------------------ toast

  bool toast_active = false;
  bool toast_dm = true;
  uint32_t toast_t0 = 0;
  char toast_name[16] = "";
  static constexpr uint32_t TOAST_IN_MS = 260;
  static constexpr uint32_t TOAST_HOLD_MS = 2200;
  static constexpr uint32_t TOAST_OUT_MS = 200;

  /** New message banner that drops from the top of the screen. */
  void showToast(const char* name, bool is_dm, uint32_t now) {
    strncpy(toast_name, name ? name : "?", sizeof(toast_name) - 1);
    toast_name[sizeof(toast_name) - 1] = 0;
    toast_dm = is_dm;
    toast_t0 = now;
    toast_active = true;
  }

  /** 0 = hidden .. 1 = fully shown; clears toast_active once it has gone. */
  float toastPos(uint32_t now) {
    if (!toast_active) return 0.f;
    uint32_t el = now - toast_t0;
    if (el < TOAST_IN_MS) return C6lTheme::backOut((float)el / TOAST_IN_MS);
    el -= TOAST_IN_MS;
    if (el < TOAST_HOLD_MS) return 1.f;
    el -= TOAST_HOLD_MS;
    if (el < TOAST_OUT_MS) return 1.f - C6lTheme::easeOut((float)el / TOAST_OUT_MS);
    toast_active = false;
    return 0.f;
  }

  /** True while something on screen moves (pill, carousel, toast, pairing rings). */
  bool animating(uint32_t now) {
    if (radioAnimRunning(now)) return true;
    if (toast_active) return true;
    if (modal == ModalKind::BlePin) return true;
    if (screen == C6lScreen::Discover && discScanning(now)) return true;
    if (disc_sent && !disc_end_shown && !discScanning(now)) {
      // Scan over: tick (replies) or cross (none), then the result list comes back.
      disc_end_shown = true;
      if (screen == C6lScreen::Discover && (now - disc_t0) < C6L_DISC_SCAN_MS + 2000) {
        startRadioAnim(1, false, now - C6lTheme::DISCOVER_ACTIVE_MS);  // jump to the end phase
        radio_anim_replies = disc_n;
      }
      return true;   // one more frame either way so "Scanning..." is replaced
    }
    if (screen == C6lScreen::Menu || flash_active) {
      // status-bar link glyph blinks while BLE/WiFi waits for the app
      if (now - last_blink_frame >= 350) { last_blink_frame = now; return true; }
    }
    return C6lTheme::animating(now);
  }
  uint32_t last_blink_frame = 0;

  // ------------------------------------------------------------------ helpers

  static Adafruit_GFX& G(DisplayDriver* d) { return static_cast<SSD1306SPIDisplay*>(d)->gfx(); }

  /** Phone/app link state for the status bar glyph. */
  static bool linkUp(const UiPrefs& ui) {
#if defined(C6L_HAS_BLE)
    if (ui.serial_mode == 0) return c6lBleConnected();
#endif
#if defined(ENABLE_WIFI_INTERFACE)
    if (ui.serial_mode == 2) return WiFi.status() == WL_CONNECTED;
#endif
    (void)ui;
    return true;
  }

  static constexpr int DETAIL_TOP = 13;   // first pixel under the message header

  /** Message bubble geometry: number of wrapped lines and total content height. */
  static int detailLines(const MsgRingEntry* m, char ls[][24]) {
    return C6lTheme::wrap(m ? m->text : "", C6lFont::Body, C6lTheme::W - 9, ls, 5);
  }

  int detailMaxScroll(MessageRing& msgs) {
    const MsgRingEntry* m = msgs.get(detail_idx);
    if (!m) return 0;
    char ls[5][24];
    int n = detailLines(m, ls);
    int content = n * 10 + 4 + (m->is_dm ? 15 : 0);
    int extra = content - (C6lTheme::H - DETAIL_TOP);
    if (extra <= 0) return 0;
    return (extra + 9) / 10;
  }

  static void ageText(uint32_t since_ms, uint32_t now, char* out, size_t n) {
    if (since_ms == 0) { out[0] = 0; return; }
    formatRelativeAge((now - since_ms) / 1000, out, n);
  }

  // ------------------------------------------------------------------ frame

  C6lScreen last_painted = C6lScreen::GestureHelp;
  bool painted_once = false;

  /** Draw one frame into the display buffer (no endFrame / panel push). */
  void paintFrame(DisplayDriver* d, MessageRing& msgs, MyMesh& mesh, bool connected,
                  NodePrefs* prefs, UiPrefs& ui, bool include_modals = true) {
    if (!d) return;
    const uint32_t now = millis();
    const bool lit = selectCursorLit(now);
    d->startFrame();
    if (!painted_once || screen != last_painted) {
      C6lTheme::resetAnim();   // new screen: pill / carousel start in place
      last_painted = screen;
      painted_once = true;
    }
    drawScreenBody(d, msgs, mesh, connected, prefs, ui, lit, now);
    if (include_modals && radioAnimRunning(now)) {
      if (radio_anim_kind == 2)
        C6lTheme::sentAnim(G(d), radio_anim_to, radio_anim_flood, now - radio_anim_t0);
      else
        C6lTheme::radioAnim(G(d), radio_anim_kind, radio_anim_flood, now - radio_anim_t0,
                            radio_anim_replies);
      return;
    }
    if (include_modals) {
      paintModal(d, mesh, lit, now);
      if (toast_active) {
        float t = toastPos(now);
        if (t > 0.f) C6lTheme::toast(G(d), t, toast_name, toast_dm);
      }
    }
  }

  void paintModal(DisplayDriver* d, MyMesh& mesh, bool lit, uint32_t now) {
    if (!d) return;
    Adafruit_GFX& g = G(d);
    switch (modal) {
      case ModalKind::Factory:
        C6lTheme::messageBox(g, "Reset all?\n2x = yes\nhold = no");
        break;
      case ModalKind::PickMode:
        C6lTheme::pickBox(g, C6L_SERIAL_MODE_ITEMS, C6L_SERIAL_MODE_COUNT, modal_cursor, lit);
        break;
      case ModalKind::PickUsbDbg: {
        static const char* items[2] = {"debug ON", "debug OFF"};
        C6lTheme::pickBox(g, items, 2, modal_cursor, lit);
        break;
      }
      case ModalKind::BlePin: {
        int state = 0;
#if defined(C6L_HAS_BLE)
        if (!c6lBleStackOk()) state = 2;
        else if (c6lBleConnected()) state = 1;
#endif
        C6lTheme::pinScreen(g, mesh.getBLEPin(), state, now);
        break;
      }
      case ModalKind::BleMenu:
        C6lTheme::pickBox(g, C6L_BLE_MENU_ITEMS, C6L_BLE_MENU_N, modal_cursor, lit);
        break;
      case ModalKind::AdvertPick:
        C6lTheme::pickBox(g, C6L_ADVERT_ITEMS, 2, modal_cursor, lit);
        break;
      case ModalKind::PickSound:
        C6lTheme::pickBox(g, C6L_SOUND_ITEMS, 3, modal_cursor, lit);
        break;
      case ModalKind::PickClock:
        C6lTheme::pickBox(g, C6lTheme::CLOCK_ZONE_ITEMS, C6lTheme::CLOCK_ZONE_N, modal_cursor, lit);
        break;
      case ModalKind::BleInfo: {
        char line[64];
#if defined(C6L_HAS_BLE)
        snprintf(line, sizeof(line), "BT %s, %s\nheap %luk\nbonds %d",
                 c6lBleStackOk() ? "ok" : "ERR",
                 interface_manager.isBluetoothEnabled() ? "on" : "off",
                 (unsigned long)(ESP.getFreeHeap() / 1024), c6lBleBondCount());
#else
        snprintf(line, sizeof(line), "no BLE");
#endif
        C6lTheme::messageBox(g, line);
        break;
      }
      case ModalKind::WifiStatus:
        C6lTheme::messageBox(g, flash_text[0] ? flash_text : "WiFi");
        break;
      default:
        if (flash_active) C6lTheme::messageBox(g, flash_text);
        break;
    }
  }

  void render(DisplayDriver* d, MessageRing& msgs, MyMesh& mesh, bool connected, NodePrefs* prefs,
              UiPrefs& ui) {
    if (!d) return;
    paintFrame(d, msgs, mesh, connected, prefs, ui, true);
    d->endFrame();
  }

  /** Screensaver frame (floating clock), shown instead of the menus while idle. */
  void renderSaver(DisplayDriver* d, MessageRing& msgs, MyMesh& mesh, NodePrefs* prefs,
                   UiPrefs& ui, uint32_t el) {
    if (!d) return;
    d->startFrame();
    int hh = 0, mm = 0;
    bool has_time = C6lTheme::localTime(mesh.getRTCClock()->getCurrentTime(), ui.clock_zone, hh, mm);
    C6lTheme::saverClock(G(d), el, has_time, hh, mm, msgs.unreadCount(),
                         prefs ? prefs->node_name : nullptr);
    d->endFrame();
  }

  /**
   * Render parent screen into the display buffer without mutating nav state
   * (for hold-to-back slide preview). Does not push to panel.
   */
  void paintParentPreview(DisplayDriver* d, MessageRing& msgs, MyMesh& mesh, bool connected,
                          NodePrefs* prefs, UiPrefs& ui) {
    if (!d || !canGoBack()) return;
    C6lScreen saved = screen;
    ModalKind saved_modal = modal;
    bool saved_toast = toast_active;
    modal = ModalKind::None;
    toast_active = false;
    screen = parentScreen();
    paintFrame(d, msgs, mesh, connected, prefs, ui, false);
    screen = saved;
    modal = saved_modal;
    toast_active = saved_toast;
  }

  // ------------------------------------------------------------------ screens

  void drawScreenBody(DisplayDriver* d, MessageRing& msgs, MyMesh& mesh, bool connected,
                      NodePrefs* prefs, UiPrefs& ui, bool lit, uint32_t now) {
    using namespace C6lTheme;
    (void)connected;
    Adafruit_GFX& g = G(d);
    const int unread = msgs.unreadCount();
    const bool link = linkUp(ui);
    auto bar = [&](const char* title) { statusBar(g, title, ui.serial_mode, link, unread, now); };

    if (screen == C6lScreen::GestureHelp) {
      bar(help_page == 0 ? "Button 1/2" : "Button 2/2");
      Row r[3];
      if (help_page == 0) {
        r[0] = {"1 click", "next", RowMark::None};
        r[1] = {"2 clicks", "select", RowMark::None};
        r[2] = {"hold", "back", RowMark::None};
      } else {
        r[0] = {"3 clicks", "silent", RowMark::None};
        r[1] = {"", nullptr, RowMark::Separator};
        r[2] = {"2 clicks to start", nullptr, RowMark::None};
      }
      list(g, r, 3, 0, false, now);
      return;
    }

    if (screen == C6lScreen::PresetSetup || screen == C6lScreen::PresetList) {
      bar("Radio preset");
      Row r[C6L_PRESET_N];
      for (int i = 0; i < C6L_PRESET_N; i++) {
        bool current = (screen == C6lScreen::PresetList) && (i == ui.last_preset);
        r[i] = {C6L_PRESETS[i].label, nullptr, current ? RowMark::Star : RowMark::None};
      }
      list(g, r, C6L_PRESET_N, preset_cursor, lit, now);
      return;
    }

    if (screen == C6lScreen::Menu) {
      bar(nullptr);
      CarouselItem items[C6L_MENU_N] = {
        {ICON16_ENVELOPE_CLOSED, C6L_MENU[0], unread},
        {ICON16_PEOPLE, C6L_MENU[1], 0},
        {ICON16_TARGET, C6L_MENU[2], 0},
        {ICON16_COG, C6L_MENU[3], 0},
      };
      carousel(g, items, C6L_MENU_N, menu_cursor, lit, now);
      return;
    }

    if (screen == C6lScreen::Messages) {
      bar("Messages");
      int n = msgs.count();
      if (n == 0) return;  // empty popup drawn as overlay by render()
      Row r[C6L_MSG_RING_SIZE];
      char ages[C6L_MSG_RING_SIZE][6];
      for (int i = 0; i < n; i++) {
        const MsgRingEntry* m = msgs.get(i);
        ageText(m->rx_ms, now, ages[i], sizeof(ages[i]));
        r[i] = {m->is_dm ? m->name : m->ch, ages[i], m->unread ? RowMark::Unread : RowMark::None};
      }
      list(g, r, n, list_cursor, lit, now);
      return;
    }

    if (screen == C6lScreen::MessageDetail) {
      const MsgRingEntry* m = msgs.get(detail_idx);
      if (!m) { bar("Message"); return; }
      char ls[5][24];
      int n = detailLines(m, ls);
      int y = DETAIL_TOP + 1 - msg_cursor * 10;
      int bh = n * 10 + 3;
      g.drawRoundRect(0, y, W, bh, 4, 1);
      for (int i = 0; i < n; i++) text(g, 4, y + 2 + i * 10, ls[i], C6lFont::Body);
      if (m->is_dm) {
        int cy = y + bh + 3;
        bool sel = lit;
        if (sel) g.fillRoundRect(12, cy, 40, 12, 5, 1);
        else g.drawRoundRect(12, cy, 40, 12, 5, 1);
        textCentered(g, W / 2, cy + 1, "Reply", C6lFont::Body, sel ? 0 : 1);
      }
      // header drawn last so the bubble scrolls under it
      g.fillRect(0, 0, W, DETAIL_TOP - 1, 0);
      const char* who = m->is_dm ? m->name : m->ch;
      char ini[2] = {(char)toupper((unsigned char)(who[0] ? who[0] : '?')), 0};
      g.fillCircle(4, 5, 4, 1);
      text(g, 3, 3, ini, C6lFont::Tiny, 0);
      char age[6];
      ageText(m->rx_ms, now, age, sizeof(age));
      int aw = textWidth(age, C6lFont::Tiny);
      char nm[20];
      fit(nm, sizeof(nm), who, C6lFont::Bold, W - 12 - aw - 3);
      text(g, 11, 1, nm, C6lFont::Bold);
      textRight(g, W - 1, 2, age, C6lFont::Tiny);
      dottedHLine(g, DETAIL_TOP - 2);
      return;
    }

    if (screen == C6lScreen::Reply) {
      bar("Quick reply");
      Row r[C6L_CANNED_N];
      for (int i = 0; i < C6L_CANNED_N; i++) r[i] = {C6L_CANNED[i].label, nullptr, RowMark::None};
      list(g, r, C6L_CANNED_N, reply_cursor, lit, now);
      return;
    }

    if (screen == C6lScreen::Contacts) {
      bar("Contacts");
      if (mesh.getNumContacts() == 0) return;
      const int max_show = 24;
      char names[max_show][16];
      Row r[max_show];
      int fav_n = countFavorites(mesh);
      int n = 0;
      for (int i = 0; i < fav_n && n < max_show - 1; i++) {
        ContactInfo c;
        if (!getFavoriteContact(mesh, i, c)) continue;
        TinyListDraw::clip(names[n], sizeof(names[n]), c.name[0] ? c.name : "?", 15);
        r[n] = {names[n], nullptr, RowMark::Star};
        n++;
      }
      r[n++] = {"Others", nullptr, RowMark::More};
      list(g, r, n, list_cursor, lit, now);
      return;
    }

    if (screen == C6lScreen::OtherContacts) {
      bar("Others");
      const int max_show = 24;
      char names[max_show][16];
      Row r[max_show];
      int other_n = countOthers(mesh);
      int n = 0;
      r[n++] = {"Erase list", nullptr, RowMark::None};
      for (int i = 0; i < other_n && n < max_show; i++) {
        ContactInfo c;
        if (!getOtherContact(mesh, i, c)) continue;
        TinyListDraw::clip(names[n], sizeof(names[n]), c.name[0] ? c.name : "?", 15);
        r[n] = {names[n], nullptr, RowMark::None};
        n++;
      }
      list(g, r, n, list_cursor, lit, now);
      return;
    }

    if (screen == C6lScreen::ContactDetail) {
      ContactInfo c;
      if (!detail_has_key || !lookupDetailContact(mesh, detail_pub, c)) {
        bar("Contact");
        return;
      }
      bar(c.name[0] ? c.name : "Contact");
      Row r[5];
      int n = 0;
      bool fav = c6lContactIsFavorite(c);
      r[n++] = {"Favorite", fav ? "on" : "off", fav ? RowMark::Star : RowMark::None};
      char name[16];
      TinyListDraw::clip(name, sizeof(name), c.name[0] ? c.name : "?", 15);
      r[n++] = {name, nullptr, RowMark::None};
      char key[12];
      snprintf(key, sizeof(key), "%02x%02x%02x%02x", c.id.pub_key[0], c.id.pub_key[1],
               c.id.pub_key[2], c.id.pub_key[3]);
      r[n++] = {"Key", key, RowMark::None};
      char hops[8];
      if (c.out_path_len == OUT_PATH_UNKNOWN) strcpy(hops, "?");
      else if (c.out_path_len == 0) strcpy(hops, "direct");
      else snprintf(hops, sizeof(hops), "%u hops", (unsigned)c.out_path_len);
      r[n++] = {"Route", hops, RowMark::None};
      char gps[20];
      if (c.gps_lat != 0 || c.gps_lon != 0) {
        snprintf(gps, sizeof(gps), "%.2f %.2f",
                 (double)c.gps_lat / 1000000.0, (double)c.gps_lon / 1000000.0);
        r[n++] = {"GPS", gps, RowMark::None};
      }
      list(g, r, n, detail_cursor, lit, now);
      return;
    }

    if (screen == C6lScreen::NearbyMenu) {
      bar("Nearby");
      AdvertPath recent[ADVERT_PATH_TABLE_SIZE];
      char heard[6];
      snprintf(heard, sizeof(heard), "%d", collectChatAdverts(mesh, recent));
      Row r[C6L_NEARBY_N] = {
        {"Discover", nullptr, RowMark::More},
        {"Advert", nullptr, RowMark::None},
        {"Heard", heard, RowMark::None},
      };
      list(g, r, C6L_NEARBY_N, nearby_cursor, lit, now);
      return;
    }

    if (screen == C6lScreen::Discover) {
      bool scanning = discScanning(now);
      bar("Discover");
      Row r[1 + C6L_DISC_MAX];
      char snr[C6L_DISC_MAX][8];
      static const char* DOTS[4] = {"Scanning", "Scanning.", "Scanning..", "Scanning..."};
      r[0] = {scanning ? DOTS[(now / 300) % 4] : "Scan again", nullptr, RowMark::None};
      for (int i = 0; i < disc_n; i++) {
        snprintf(snr[i], sizeof(snr[i]), "%.1f", disc[i].snr_in4 / 4.0);
        r[1 + i] = {disc[i].name, snr[i], RowMark::None};
      }
      list(g, r, 1 + disc_n, list_cursor, lit, now);
      if (!scanning && disc_n == 0) textCentered(g, W / 2, 24, "no reply", C6lFont::Body);
      if (scanning) {
        // progress line under the status bar
        int w = (int)((now - disc_t0) * (uint32_t)W / C6L_DISC_SCAN_MS);
        g.drawFastHLine(0, BAR_H - 1, w, 1);
      }
      return;
    }

    if (screen == C6lScreen::Advert) {
      bar("Heard");
      AdvertPath recent[ADVERT_PATH_TABLE_SIZE];
      int chat_n = collectChatAdverts(mesh, recent);
      if (chat_n == 0) return;
      int map[ADVERT_PATH_TABLE_SIZE + 1];
      int rows = buildNodesRows(mesh, recent, chat_n, map, ADVERT_PATH_TABLE_SIZE + 1);
      Row r[ADVERT_PATH_TABLE_SIZE + 1];
      char ages[ADVERT_PATH_TABLE_SIZE + 1][6];
      uint32_t tnow = mesh.getRTCClock()->getCurrentTime();
      for (int i = 0; i < rows; i++) {
        if (map[i] < 0) {
          r[i] = {"", nullptr, RowMark::Separator};
          continue;
        }
        int ai = map[i];
        uint32_t age = (tnow > recent[ai].recv_timestamp) ? (tnow - recent[ai].recv_timestamp) : 0;
        formatRelativeAge(age, ages[i], sizeof(ages[i]));
        r[i] = {recent[ai].name, ages[i], RowMark::None};
      }
      list(g, r, rows, list_cursor, lit, now);
      return;
    }

    if (screen == C6lScreen::Status) {
      bar(prefs ? prefs->node_name : "About");
      Row r[C6L_ABOUT_N];
      int n = 0;
      char id[8];
      snprintf(id, sizeof(id), "%02x%02x", mesh.self_id.pub_key[0], mesh.self_id.pub_key[1]);
      r[n++] = {"Node ID", id, RowMark::None};
      char peers[8];
      snprintf(peers, sizeof(peers), "%d", mesh.getNumContacts());
      r[n++] = {"Contacts", peers, RowMark::None};
      char radio[16];
      if (prefs) snprintf(radio, sizeof(radio), "%.3f", prefs->freq);
      else strcpy(radio, "?");
      r[n++] = {"MHz", radio, RowMark::None};
      char link_line[20];
      link_line[0] = 0;
#if defined(ENABLE_WIFI_INTERFACE)
      if (ui.serial_mode == 2 && WiFi.status() == WL_CONNECTED) {
        IPAddress ip = WiFi.localIP();
        snprintf(link_line, sizeof(link_line), "%d.%d.%d.%d", ip[0], ip[1], ip[2], ip[3]);
        r[n++] = {"IP", link_line, RowMark::None};
      } else
#endif
      if (ui.serial_mode == 0) {
        uint32_t pin = mesh.getBLEPin();
        if (pin != 0) snprintf(link_line, sizeof(link_line), "%06lu", (unsigned long)pin);
        r[n++] = {"PIN", link_line[0] ? link_line : "-", RowMark::None};
      } else {
        r[n++] = {"Link", c6lSerialModeLabel(ui.serial_mode), RowMark::None};
      }
      char heap[8];
      snprintf(heap, sizeof(heap), "%luk", (unsigned long)(ESP.getFreeHeap() / 1024));
      r[n++] = {"Free RAM", heap, RowMark::None};
      list(g, r, n, about_cursor % n, lit, now);
      return;
    }

    if (screen == C6lScreen::Settings) {
      bar("Settings");
      Row r[C6L_SETTINGS_N] = {
        {"Radio", nullptr, RowMark::More},
        {"Connection", nullptr, RowMark::More},
        {"Device", nullptr, RowMark::More},
        {"Sound", C6L_SOUND_SHORT[ui.sound < 3 ? ui.sound : 0], RowMark::None},
      };
      list(g, r, C6L_SETTINGS_N, settings_cursor, lit, now);
      return;
    }

    if (screen == C6lScreen::IfaceMenu) {
      bar("Connection");
      Row r[C6L_IFACE_N] = {
        {"Mode", c6lSerialModeLabel(ui.serial_mode), RowMark::None},
        {"Bluetooth", nullptr, RowMark::More},
        {"WiFi", nullptr, RowMark::More},
        {"USB debug", ui.usb_debug ? "on" : "off", RowMark::None},
      };
      list(g, r, C6L_IFACE_N, iface_cursor, lit, now);
      return;
    }

    if (screen == C6lScreen::LoRaSettings) {
      bar("Radio");
      char preset[16];
      if (prefs && prefs->isRepeatEn())
        snprintf(preset, sizeof(preset), "CR %.3f", (double)prefs->freq);
      else if (ui.last_preset >= 0 && ui.last_preset < C6L_PRESET_N)
        strncpy(preset, C6L_PRESETS[ui.last_preset].label, sizeof(preset) - 1), preset[sizeof(preset) - 1] = 0;
      else
        strcpy(preset, "-");
      int mode = prefs ? (int)prefs->path_hash_mode : 0;
      if (mode < 0 || mode > 2) mode = 0;
      static const char* HASH_SHORT[3] = {"1B", "2B", "3B"};
      Row r[C6L_LORA_N] = {
        {"Preset", preset, RowMark::None},
        {"Repeat", prefs && prefs->isRepeatEn() ? "on" : "off", RowMark::None},
        {"Path hash", HASH_SHORT[mode], RowMark::None},
      };
      list(g, r, C6L_LORA_N, lora_cursor, lit, now);
      return;
    }

    if (screen == C6lScreen::DeviceMenu) {
      bar("Device");
      Row r[C6L_DEVICE_N] = {
        {"About", nullptr, RowMark::More},
        {"Saver", ui.saver ? "on" : "off", RowMark::None},
        {"Clock", C6lTheme::CLOCK_ZONE_ITEMS[ui.clock_zone < C6lTheme::CLOCK_ZONE_N ? ui.clock_zone : 0],
         RowMark::None},
        {"Reset all", nullptr, RowMark::None},
      };
      list(g, r, C6L_DEVICE_N, device_cursor, lit, now);
      return;
    }

    if (screen == C6lScreen::PathHash) {
      bar("Path hash");
      int cur = prefs ? (int)prefs->path_hash_mode : -1;
      Row r[3];
      for (int i = 0; i < 3; i++) r[i] = {C6L_HASH_LABELS[i], nullptr, i == cur ? RowMark::Star : RowMark::None};
      list(g, r, 3, path_cursor, lit, now);
      return;
    }

    if (screen == C6lScreen::ModeSetup) {
      bar("Connect via");
      Row r[4];
      for (int i = 0; i < C6L_SERIAL_MODE_COUNT; i++) r[i] = {C6L_SERIAL_MODE_ITEMS[i], nullptr, RowMark::None};
      list(g, r, C6L_SERIAL_MODE_COUNT, mode_cursor, lit, now);
      return;
    }
  }
};
