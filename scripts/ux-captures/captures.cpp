// Host-side renders of the OLED screens for the documentation, drawn by the real
// firmware theme (companion/ui/Theme.h) through the real Adafruit_GFX library into
// a 64x48 1-bit canvas. Build and run with scripts/ux-captures/render.sh.
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <ctype.h>
#include "Theme.h"

uint32_t g_millis = 100000;
using namespace C6lTheme;

static void dump(GFXcanvas1& c, const char* name) {
  char p[160];
  snprintf(p, sizeof p, "%s.pbm", name);
  FILE* f = fopen(p, "wb");
  fprintf(f, "P1\n64 48\n");
  for (int y = 0; y < 48; y++) {
    for (int x = 0; x < 64; x++) fprintf(f, "%d ", c.getPixel(x, y) ? 1 : 0);
    fprintf(f, "\n");
  }
  fclose(f);
}

// Animated captures: frames anim-<name>-NNN.pbm, 40 ms apart (render.sh turns them into GIFs).
static int g_frame = 0;
static const char* g_anim = "";
static void frame(GFXcanvas1& c) {
  char n[64];
  snprintf(n, sizeof n, "anim-%s-%03d", g_anim, g_frame++);
  dump(c, n);
}
static void begin(const char* name) { g_anim = name; g_frame = 0; }
static const uint32_t STEP = 40;

// Same layout as ScreenNav::drawScreenBody (MessageDetail)
static void messageDetail(GFXcanvas1& g, const char* who, const char* txt, const char* age) {
  const int TOP = 13;
  char ls[5][24];
  int n = wrap(txt, C6lFont::Body, W - 9, ls, 5);
  int y = TOP + 1, bh = n * 10 + 3;
  g.drawRoundRect(0, y, W, bh, 4, 1);
  for (int i = 0; i < n; i++) text(g, 4, y + 2 + i * 10, ls[i], C6lFont::Body);
  int cy = y + bh + 3;
  g.fillRoundRect(12, cy, 40, 12, 5, 1);
  textCentered(g, W / 2, cy + 1, "Reply", C6lFont::Body, 0);
  g.fillRect(0, 0, W, TOP - 1, 0);
  char ini[2] = {(char)toupper(who[0]), 0};
  g.fillCircle(4, 5, 4, 1);
  text(g, 3, 3, ini, C6lFont::Tiny, 0);
  text(g, 11, 1, who, C6lFont::Bold);
  textRight(g, W - 1, 2, age, C6lFont::Tiny);
  dottedHLine(g, TOP - 2);
}

int main() {
  GFXcanvas1 c(64, 48);
  const uint32_t now = g_millis;

  CarouselItem items[4] = {{ICON16_ENVELOPE_CLOSED, "Messages", 2}, {ICON16_PEOPLE, "Contacts", 0},
                           {ICON16_TARGET, "Nearby", 0}, {ICON16_COG, "Settings", 0}};
  c.fillScreen(0); resetAnim();
  statusBar(c, nullptr, 0, true, 2, now);
  carousel(c, items, 4, 0, true, now);
  dump(c, "menu");

  Row msgs[4] = {{"Gilles", "2m", RowMark::Unread}, {"Public", "9m", RowMark::Unread},
                 {"Marie", "1h", RowMark::None}, {"Alpha-Rpt", "3h", RowMark::None}};
  c.fillScreen(0); resetAnim();
  statusBar(c, "Messages", 0, true, 2, now);
  list(c, msgs, 4, 0, true, now);
  dump(c, "messages");

  c.fillScreen(0);
  messageDetail(c, "Gilles", "Hi! Do you copy from the roof?", "2m");
  dump(c, "message");

  Row settings[4] = {{"Radio", nullptr, RowMark::More}, {"Connection", nullptr, RowMark::More},
                     {"Device", nullptr, RowMark::More}, {"Sound", "on", RowMark::None}};
  c.fillScreen(0); resetAnim();
  statusBar(c, "Settings", 0, true, 0, now);
  list(c, settings, 4, 0, true, now);
  dump(c, "settings");

  Row about[5] = {{"Node ID", "3fa1", RowMark::None}, {"Contacts", "12", RowMark::None},
                  {"MHz", "869.618", RowMark::None}, {"PIN", "482913", RowMark::None},
                  {"Free RAM", "97k", RowMark::None}};
  c.fillScreen(0); resetAnim();
  statusBar(c, "Pierre-C6L", 0, true, 0, now);
  list(c, about, 5, 0, true, now);
  dump(c, "about");

  Row modes[4] = {{"BLE", nullptr, RowMark::None}, {"USB", nullptr, RowMark::None},
                  {"WiFi", nullptr, RowMark::None}, {"Grove", nullptr, RowMark::None}};
  c.fillScreen(0); resetAnim();
  statusBar(c, "Connect via", 1, true, 0, now);
  list(c, modes, 4, 1, true, now);
  dump(c, "mode");

  c.fillScreen(0);
  pinScreen(c, 482913, 0, 300);
  dump(c, "pairing");

  Row nearby[3] = {{"Discover", nullptr, RowMark::More}, {"Advert", nullptr, RowMark::None},
                   {"Heard", "4", RowMark::None}};
  c.fillScreen(0); resetAnim();
  statusBar(c, "Nearby", 0, true, 0, now);
  list(c, nearby, 3, 0, true, now);
  dump(c, "nearby");

  Row disc[3] = {{"Scan again", nullptr, RowMark::None}, {"Rptr-North", "7.5", RowMark::None},
                 {"Roof", "-2.3", RowMark::None}};
  c.fillScreen(0); resetAnim();
  statusBar(c, "Discover", 0, true, 0, now);
  list(c, disc, 3, 0, true, now);
  dump(c, "discover");

  c.fillScreen(0); resetAnim();
  statusBar(c, "Nearby", 0, true, 0, now);
  list(c, nearby, 3, 1, true, now);
  {
    static const char* const pick[2] = {"Local", "Flood"};
    pickBox(c, pick, 2, 1, true);
  }
  dump(c, "advert-pick");

  c.fillScreen(0);
  radioAnim(c, 0, true, 800, 0);
  dump(c, "advert");

  c.fillScreen(0);
  radioAnim(c, 0, true, ADVERT_ACTIVE_MS + 900, 0);
  dump(c, "advert-done");

  c.fillScreen(0);
  radioAnim(c, 1, false, DISCOVER_ACTIVE_MS + 900, 2);
  dump(c, "discover-done");

  c.fillScreen(0);
  sentAnim(c, "Gilles", false, 1900);
  dump(c, "sent");

  c.fillScreen(0);
  saverConstellation(c, 4000);
  dump(c, "screensaver");

  // ---------------------------------------------------------------- animations
  begin("boot");
  for (uint32_t t = 0; t < 1800; t += STEP) {
    c.fillScreen(0);
    bootFrame(c, t >= 900 ? 1.f : (float)t / 900.f, "v1.19.3");
    frame(c);
  }

  begin("menu");
  resetAnim();
  for (uint32_t t = 0; t < 4000; t += STEP) {
    g_millis = 200000 + t;
    int cur = (int)(t / 800) % 4;
    c.fillScreen(0);
    statusBar(c, nullptr, 0, true, 2, g_millis);
    carousel(c, items, 4, t >= 3200 ? 0 : cur, true, g_millis);
    frame(c);
  }

  begin("list");
  resetAnim();
  for (uint32_t t = 0; t < 3200; t += STEP) {
    g_millis = 300000 + t;
    c.fillScreen(0);
    statusBar(c, "Settings", 0, true, 0, g_millis);
    list(c, settings, 4, (int)(t / 640) % 4 == 0 && t >= 2560 ? 0 : (int)(t / 640) % 4, true, g_millis);
    frame(c);
  }

  begin("toast");
  resetAnim();
  for (uint32_t t = 0; t < 2400; t += STEP) {
    g_millis = 400000 + t;
    c.fillScreen(0);
    statusBar(c, "Messages", 0, true, t > 300 ? 3 : 2, g_millis);
    list(c, msgs, 4, 0, true, g_millis);
    float k = 0.f;
    if (t >= 300 && t < 550) k = easeOut((float)(t - 300) / 250.f);
    else if (t >= 550 && t < 1900) k = 1.f;
    else if (t >= 1900 && t < 2150) k = 1.f - easeOut((float)(t - 1900) / 250.f);
    if (k > 0.f) toast(c, k, "Gilles", true);
    frame(c);
  }

  begin("advert-flood");
  for (uint32_t t = 0; t < ADVERT_ACTIVE_MS + DONE_MS; t += STEP) {
    c.fillScreen(0);
    radioAnim(c, 0, true, t, 0);
    frame(c);
  }

  begin("advert-local");
  for (uint32_t t = 0; t < ADVERT_ACTIVE_MS + DONE_MS; t += STEP) {
    c.fillScreen(0);
    radioAnim(c, 0, false, t, 0);
    frame(c);
  }

  begin("discover");
  for (uint32_t t = 0; t < DISCOVER_ACTIVE_MS + DONE_MS; t += STEP) {
    int rep = t < 1200 ? 0 : (t < 2400 ? 1 : (t < 3500 ? 2 : 3));
    c.fillScreen(0);
    radioAnim(c, 1, false, t, rep);
    frame(c);
  }

  begin("discover-none");
  for (uint32_t t = DISCOVER_ACTIVE_MS - 1500; t < DISCOVER_ACTIVE_MS + DONE_MS; t += STEP) {
    c.fillScreen(0);
    radioAnim(c, 1, false, t, 0);
    frame(c);
  }

  begin("sent");
  for (uint32_t t = 0; t < 2400; t += STEP) {
    c.fillScreen(0);
    sentAnim(c, "Gilles", false, t);
    frame(c);
  }

  begin("pairing");
  for (uint32_t t = 0; t < 3200; t += STEP) {
    c.fillScreen(0);
    pinScreen(c, 482913, t < 2400 ? 0 : 1, t);
    frame(c);
  }

  begin("screensaver");
  for (uint32_t t = 0; t < 9600; t += STEP) {
    c.fillScreen(0);
    saverConstellation(c, t);
    frame(c);
  }
  return 0;
}
