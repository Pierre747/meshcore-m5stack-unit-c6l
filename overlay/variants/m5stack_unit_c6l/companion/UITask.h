#pragma once

#include <Arduino.h>
#include <helpers/ui/DisplayDriver.h>
#include <helpers/ui/SSD1306SPIDisplay.h>
#include <helpers/SensorManager.h>
#include <helpers/MultiSerialInterface.h>
#include <helpers/BaseChatMesh.h>
#include <helpers/CompanionNodePrefs.h>
#include <helpers/ui/AbstractUITask.h>
#include "ui/ButtonGestures.h"
#include "ui/MessageRing.h"
#include "ui/DmNotifyLed.h"
#include "ui/ScreenSlide.h"
#include "ui/UiPrefs.h"

#define C6L_COMPANION_UI 1

class M5StackUnitC6LBoard;
// MeshCore 1.19: target.h now declares ui_task, and MyMesh.h includes target.h,
// so this header must not pull in MyMesh.h (via ScreenNav.h). ScreenNav is
// therefore held by pointer and only fully included from UITask.cpp.
class ScreenNav;
enum class C6lScreen : uint8_t;

#ifdef PIN_BUZZER
  #include <helpers/ui/buzzer.h>
#endif

/**
 * Thin AbstractUITask adapter for Unit C6L companion.
 * UI logic lives in companion/ui/* for MeshCore upgrade isolation.
 *
 * Gestures: Click = next; Double = select/enter (right slide); Long-hold = interruptible
 * left-slide go-back; Triple = stealth. Local advert is Settings → Local advert.
 */
class UITask : public AbstractUITask {
public:
  explicit UITask(M5StackUnitC6LBoard* board);

  void begin(DisplayDriver* display, SensorManager* sensors, NodePrefs* node_prefs,
             MultiSerialInterface* serial, BaseChatMesh* mesh, uint32_t ble_pin,
             const char* ver, const char* build_date);
  void loop() override;
  void notify(UIEventType t = UIEventType::none) override;

  // MeshEventListener (MeshCore 1.18+)
  void onMessageRecv(mesh::Packet* pkt, const ContactInfo& from, uint8_t txt_type,
                     uint32_t sender_timestamp, const char* text) override;
  void onChannelMessageRecv(mesh::Packet* pkt, ChannelDetails& channel_details, const char* text) override;
  void onQueueSizeChanged(int msgcount) override;
  void onControlDataRecv(const mesh::Packet* pkt) override;
  /** App asked for an advert (kind 0) or a node discover (kind 1): play the radio animation. */
  void onAppRadioAction(uint8_t kind, bool flood);
  /** App sent a text (to a contact or a channel): play the "message sent" animation. */
  void onAppMessageSent(const char* to, bool is_channel, uint32_t msg_timestamp);

private:
  void msgRead(int msgcount);
  void newMsg(const char* from_name, const char* text, bool is_dm);
  void syncWifiPref();
  void wake(uint32_t now);
  void sleepScreen();
  void navBeep();
  void playMsgNotify();
  void playStartup();
  void playBoot();
  void toggleStealth(uint32_t now);
  void doLocalAdvert(uint32_t now);
  void applyRadioPreset(int idx, bool from_setup, uint32_t now);
  void completeFirstBootMode(uint32_t now);
  void doQuietLocalAdvert();
  void toggleClientRepeat(uint32_t now);
  void factoryReset();
  void playFactoryTune();
  void applySerialMode();
  void renderNow();
  void captureCurrentFrame();
  void captureParentFrame();
  void playForwardSlideIfNeeded(C6lScreen before);
  void prepareHoldBackPair();
  void startHoldBack(uint32_t now);
  void cancelHoldBack();
  void tickHoldBack(bool pressed, uint32_t now);
  void runPendingSelect(uint32_t now);
  SSD1306SPIDisplay* oled();

  DisplayDriver* _display;
  M5StackUnitC6LBoard* _c6l_board;
  NodePrefs* _node_prefs;
  UiPrefs _ui_prefs;

  ButtonGestures _gestures;
  MessageRing _msgs;
  DmNotifyLed _led;
  ScreenNav* _nav;
  ScreenSlide _slide;

#ifdef PIN_BUZZER
  genericBuzzer _buzzer;
#endif

  bool _asleep = false;
  bool _saver = false;           // floating-clock screensaver showing (screen still on)
  uint32_t _saver_t0 = 0;
  uint32_t _last_activity = 0;
  bool _need_refresh = true;
  bool _was_connected = false;   // BLE link state (paired + connected) seen by the last loop()
  bool _booted = false;
  const char* _version = nullptr;
  uint32_t _last_anim_frame = 0;
  uint32_t _last_sent_ts = 0;
  uint32_t _reboot_at = 0;

  // Long-hold go-back slide (interruptible)
  bool _hold_back_active = false;
  uint32_t _hold_back_start = 0;
  uint32_t _hold_back_duration = 0;

  // Deferred double-click select (after highlight blink)
  bool _select_pending = false;

  static constexpr uint32_t SLEEP_MS = 30000;        // idle → screensaver
  static constexpr uint32_t SAVER_MS = 10UL * 60000; // screensaver → screen off (OLED wear, power)
  static constexpr uint32_t SAVER_FRAME_MS = 50;
  static constexpr uint32_t HOLD_BACK_FIRST_MS = 1000;
  static constexpr uint32_t HOLD_BACK_MIN_MS = 250;
  static constexpr uint32_t FORWARD_SLIDE_MS = 280;
};
