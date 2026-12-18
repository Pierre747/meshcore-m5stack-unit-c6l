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

  c.fillScreen(0);
  radioAnim(c, 0, true, 800, 0);
  dump(c, "advert");

  c.fillScreen(0);
  radioAnim(c, 1, false, DISCOVER_ACTIVE_MS + 900, 2);
  dump(c, "discover-done");

  c.fillScreen(0);
  sentAnim(c, "Gilles", false, 1900);
  dump(c, "sent");

  c.fillScreen(0);
  saverConstellation(c, 4000);
  dump(c, "screensaver");
  return 0;
}
