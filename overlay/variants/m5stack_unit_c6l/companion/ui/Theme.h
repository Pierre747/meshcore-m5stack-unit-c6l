#pragma once

/**
 * "Épuré" theme for the 64x48 OLED (design A, chosen by Pierre 2026-12-18).
 *
 * Drawing helpers on top of Adafruit_GFX: proportional fonts, 16x16 icons, rounded
 * pill selection that glides between rows, icon carousel, toasts, PIN screen.
 * Everything here is const data in flash or a few bytes of animation state: no
 * extra RAM buffers (the 384-byte frame buffer is the one Adafruit_SSD1306 owns).
 */

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Fonts/TomThumb.h>
#include "fonts/C6L_Body.h"
#include "fonts/C6L_Bold.h"
#include "fonts/C6L_Digits.h"
#include "C6lIcons16.h"

enum class C6lFont : uint8_t { Tiny = 0, Body, Bold, Digits };

// 7px status glyphs (Adafruit drawBitmap format, 1 byte per row, MSB = left)
static const uint8_t GLYPH_BT[7] PROGMEM = {0x20, 0x30, 0xA8, 0x70, 0xA8, 0x30, 0x20};
static const uint8_t GLYPH_ENV[5] PROGMEM = {0xFE, 0xC6, 0xAA, 0x92, 0xFE};
static const uint8_t GLYPH_WIFI[5] PROGMEM = {0x7C, 0x82, 0x38, 0x44, 0x10};
static const uint8_t GLYPH_CHEVRON[5] PROGMEM = {0x80, 0x40, 0x20, 0x40, 0x80};
static const uint8_t GLYPH_STAR[5] PROGMEM = {0x20, 0xF8, 0x70, 0x50, 0x88};

namespace C6lTheme {

static constexpr int W = 64;
static constexpr int H = 48;
static constexpr int BAR_H = 8;           // status bar (7px + dotted separator)
static constexpr int ROW_H = 10;          // list row height
static constexpr int LIST_Y = BAR_H;      // first list row
static constexpr int ROWS = (H - LIST_Y) / ROW_H;  // 4 visible rows

// ---------------------------------------------------------------- fonts / text

inline const GFXfont* font(C6lFont f) {
  switch (f) {
    case C6lFont::Body:   return &C6L_Body;
    case C6lFont::Bold:   return &C6L_Bold;
    case C6lFont::Digits: return &C6L_Digits;
    default:              return &TomThumb;
  }
}

/** Cap height of the font = distance from the top of 'H' to the baseline. */
inline int capHeight(C6lFont f) {
  const GFXfont* gf = font(f);
  uint16_t first = pgm_read_word(&gf->first);
  GFXglyph* glyphs = (GFXglyph*)pgm_read_ptr(&gf->glyph);
  return -(int8_t)pgm_read_byte(&glyphs['H' - first].yOffset);
}

/** Advance width of str (sum of xAdvance), the width used for centring. */
inline int textWidth(const char* s, C6lFont f) {
  if (!s) return 0;
  const GFXfont* gf = font(f);
  uint16_t first = pgm_read_word(&gf->first);
  uint16_t last = pgm_read_word(&gf->last);
  GFXglyph* glyphs = (GFXglyph*)pgm_read_ptr(&gf->glyph);
  int w = 0;
  for (; *s; s++) {
    uint8_t c = (uint8_t)*s;
    if (c < first || c > last) continue;
    w += (uint8_t)pgm_read_byte(&glyphs[c - first].xAdvance);
  }
  return w;
}

/** Draw text with its cap top at y (not the baseline). Transparent background. */
inline void text(Adafruit_GFX& g, int x, int y, const char* s, C6lFont f, uint16_t color = 1) {
  if (!s) return;
  g.setFont(font(f));
  g.setTextSize(1);
  g.setTextWrap(false);
  g.setTextColor(color);
  g.setCursor(x, y + capHeight(f));
  g.print(s);
  g.setFont(&TomThumb);
}

inline void textCentered(Adafruit_GFX& g, int cx, int y, const char* s, C6lFont f, uint16_t color = 1) {
  text(g, cx - textWidth(s, f) / 2, y, s, f, color);
}

inline void textRight(Adafruit_GFX& g, int right_x, int y, const char* s, C6lFont f, uint16_t color = 1) {
  text(g, right_x - textWidth(s, f), y, s, f, color);
}

/** Copy src into dest, shortened with ".." so it fits max_w pixels in font f. */
inline void fit(char* dest, size_t dest_len, const char* src, C6lFont f, int max_w) {
  if (!dest || dest_len == 0) return;
  strncpy(dest, src ? src : "", dest_len - 1);
  dest[dest_len - 1] = 0;
  if (textWidth(dest, f) <= max_w) return;
  int dots = textWidth("..", f);
  size_t n = strlen(dest);
  while (n > 0 && textWidth(dest, f) > max_w - dots) dest[--n] = 0;
  while (n > 0 && dest[n - 1] == ' ') dest[--n] = 0;
  if (n + 2 < dest_len) { dest[n] = '.'; dest[n + 1] = '.'; dest[n + 2] = 0; }
}

/**
 * Word-wrap src into up to max_lines lines of max_w pixels. Returns the line count.
 * Words wider than a line are split.
 */
inline int wrap(const char* src, C6lFont f, int max_w, char lines[][24], int max_lines) {
  int n = 0;
  const char* p = src ? src : "";
  while (*p && n < max_lines) {
    while (*p == ' ') p++;
    if (!*p) break;
    char cur[24] = "";
    int len = 0;
    int last_break = -1;  // index in cur after the last full word
    const char* last_break_p = nullptr;
    while (*p && len < 23) {
      cur[len] = *p;
      cur[len + 1] = 0;
      if (textWidth(cur, f) > max_w) { cur[len] = 0; break; }
      if (*p == ' ') { last_break = len; last_break_p = p; }
      len++;
      p++;
    }
    if (*p && *p != ' ' && last_break > 0) {  // cut back to the last space
      cur[last_break] = 0;
      p = last_break_p;
    }
    strncpy(lines[n], cur, 23);
    lines[n][23] = 0;
    n++;
  }
  return n;
}

// ---------------------------------------------------------------- animation

inline float easeOut(float t) {
  if (t <= 0.f) return 0.f;
  if (t >= 1.f) return 1.f;
  float u = 1.f - t;
  return 1.f - u * u * u;
}

inline float backOut(float t) {
  if (t <= 0.f) return 0.f;
  if (t >= 1.f) return 1.f;
  const float c1 = 1.70158f, c3 = c1 + 1.f;
  float u = t - 1.f;
  return 1.f + c3 * u * u * u + c1 * u * u;
}

/** One animated value (pill y, carousel position) that glides to a new target. */
struct Glide {
  float from = 0.f, to = 0.f;
  uint32_t t0 = 0;
  uint16_t dur = 140;
  bool init = false;

  float value(uint32_t now) const {
    if (!init) return to;
    float t = (float)(now - t0) / (float)dur;
    return from + (to - from) * easeOut(t);
  }
  bool running(uint32_t now) const { return init && (now - t0) < dur; }
  void snap(float v) { from = to = v; init = true; t0 = 0; }
  void target(float v, uint32_t now) {
    if (!init) { snap(v); return; }
    if (v == to) return;
    from = value(now);
    to = v;
    t0 = now;
  }
};

struct AnimState {
  Glide pill;          // list pill y (pixels)
  Glide carousel;      // menu position (items)
  uint8_t epoch = 0;   // bumped on screen change: next draw snaps instead of gliding
  uint8_t pill_epoch = 0xFF;
  uint8_t carousel_epoch = 0xFF;
};

inline AnimState& anim() {
  static AnimState s;
  return s;
}

/** Call when the visible screen changes so the pill/carousel do not glide across screens. */
inline void resetAnim() { anim().epoch++; }

inline bool animating(uint32_t now) {
  return anim().pill.running(now) || anim().carousel.running(now);
}

// ---------------------------------------------------------------- primitives

inline void dottedHLine(Adafruit_GFX& g, int y, int x0 = 0, int x1 = W) {
  for (int x = x0; x < x1; x += 2) g.drawPixel(x, y, 1);
}

/** Knock out pixels in a Bayer-like pattern: level 0 = all off, 4 = untouched. */
inline void fade(Adafruit_GFX& g, int x, int y, int w, int h, int level) {
  if (level >= 4) return;
  for (int j = y; j < y + h; j++) {
    for (int i = x; i < x + w; i++) {
      bool keep;
      switch (level) {
        case 1: keep = ((i & 1) == 0) && ((j & 1) == 0); break;   // 25%
        case 2: keep = ((i + j) & 1) == 0; break;                 // 50%
        case 3: keep = !(((i & 1) == 1) && ((j & 1) == 1)); break; // 75%
        default: keep = false; break;
      }
      if (!keep) g.drawPixel(i, j, 0);
    }
  }
}

/** Small round badge with a number (e.g. unread count on an icon). */
inline void badge(Adafruit_GFX& g, int cx, int cy, int n, uint16_t color = 1) {
  if (n <= 0) return;
  char b[4];
  if (n > 9) strcpy(b, "9+"); else snprintf(b, sizeof(b), "%d", n);
  int tw = textWidth(b, C6lFont::Tiny);
  int r = 4;
  g.fillRoundRect(cx - tw / 2 - 3, cy - r - 1, tw + 5, 2 * r + 2, r + 1, !color);  // halo
  g.fillRoundRect(cx - tw / 2 - 2, cy - r, tw + 3, 2 * r + 1, r, color);
  text(g, cx - tw / 2, cy - 2, b, C6lFont::Tiny, !color);
}

// ---------------------------------------------------------------- status bar

/**
 * Top bar: link glyph (or a title) on the left, unread envelope on the right,
 * dotted separator at y=7.
 * mode: 0=BLE 1=USB 2=WiFi 3=Grove. link_up: the phone/app link is connected.
 */
inline void statusBar(Adafruit_GFX& g, const char* title, uint8_t mode, bool link_up, int unread,
                      uint32_t now) {
  g.fillRect(0, 0, W, BAR_H, 0);
  if (title) {
    char t[20];
    fit(t, sizeof(t), title, C6lFont::Tiny, unread > 0 ? 44 : 62);
    text(g, 1, 1, t, C6lFont::Tiny);
  } else {
    // link glyph: steady when connected, slow blink while waiting for the app
    bool show = link_up || ((now / 700) % 2 == 0);
    if (mode == 0) {
      if (show) g.drawBitmap(1, 0, GLYPH_BT, 5, 7, 1);
      text(g, 8, 1, link_up ? "BLE" : "BLE..", C6lFont::Tiny);
    } else if (mode == 2) {
      if (show) g.drawBitmap(1, 1, GLYPH_WIFI, 7, 5, 1);
      text(g, 10, 1, "WiFi", C6lFont::Tiny);
    } else {
      text(g, 1, 1, mode == 3 ? "GROVE" : "USB", C6lFont::Tiny);
    }
  }
  if (unread > 0) {
    char b[4];
    if (unread > 9) strcpy(b, "9+"); else snprintf(b, sizeof(b), "%d", unread);
    int tw = textWidth(b, C6lFont::Tiny);
    int x = W - tw - 1;
    text(g, x, 1, b, C6lFont::Tiny);
    g.drawBitmap(x - 9, 1, GLYPH_ENV, 7, 5, 1);
  }
  dottedHLine(g, BAR_H - 1);
}

// ---------------------------------------------------------------- list

enum class RowMark : uint8_t { None = 0, Unread, More, Star, Separator };

struct Row {
  const char* text;
  const char* right;   // optional right-aligned tiny text (age, value)
  RowMark mark;
};

inline void drawRowAt(Adafruit_GFX& g, int y, const Row& r, bool inverted) {
  uint16_t col = inverted ? 0 : 1;
  if (r.mark == RowMark::Separator) {
    dottedHLine(g, y + ROW_H / 2, 4, W - 4);
    return;
  }
  int x = 3;
  if (r.mark == RowMark::Unread) {
    g.fillRect(3, y + 4, 3, 3, col);
    x = 8;
  } else if (r.mark == RowMark::Star) {
    g.drawBitmap(2, y + 3, GLYPH_STAR, 5, 5, col);
    x = 9;
  }
  int right_w = 0;
  if (r.right && r.right[0]) {
    // the label keeps its full width when it can; the value gets what is left
    int label_w = textWidth(r.text, C6lFont::Body);
    int max_r = W - 3 - x - label_w - 4;
    if (max_r < 16) max_r = 16;
    char rt[20];
    fit(rt, sizeof(rt), r.right, C6lFont::Tiny, max_r);
    right_w = textWidth(rt, C6lFont::Tiny) + 4;
    textRight(g, W - 3, y + 3, rt, C6lFont::Tiny, col);
  } else if (r.mark == RowMark::More) {
    g.drawBitmap(W - 6, y + 3, GLYPH_CHEVRON, 3, 5, col);
    right_w = 5;
  }
  char t[24];
  fit(t, sizeof(t), r.text, C6lFont::Body, W - x - right_w - 1);
  text(g, x, y + 2, t, C6lFont::Body, col);
}

/**
 * Scrolling list under the status bar with a rounded pill on the cursor row.
 * The pill glides between rows (call animating() to keep refreshing).
 * lit=false draws the cursor row without the pill (select blink off phase).
 */
inline void list(Adafruit_GFX& g, const Row* rows, int n, int cursor, bool lit, uint32_t now,
                 int y0 = LIST_Y, int max_rows = ROWS) {
  if (n <= 0) {
    textCentered(g, W / 2, y0 + 12, "(empty)", C6lFont::Body);
    return;
  }
  if (cursor < 0) cursor = 0;
  if (cursor >= n) cursor = n - 1;
  int top = 0;
  if (n > max_rows) {
    top = cursor - (max_rows - 1);
    if (top < 0) top = 0;
    if (top > n - max_rows) top = n - max_rows;
  }
  AnimState& a = anim();
  float target = (float)(y0 + (cursor - top) * ROW_H);
  if (a.pill_epoch != a.epoch) { a.pill.snap(target); a.pill_epoch = a.epoch; }
  else a.pill.target(target, now);
  int py = (int)(a.pill.value(now) + 0.5f);

  int sb = (n > max_rows) ? 2 : 0;   // room for the scrollbar
  if (lit) g.fillRoundRect(0, py, W - sb, ROW_H, 4, 1);
  for (int i = 0; i < max_rows; i++) {
    int idx = top + i;
    if (idx >= n) break;
    int ry = y0 + i * ROW_H;
    // invert text only where the pill actually covers the row (mid-glide too)
    bool inv = lit && abs(py - ry) < ROW_H / 2;
    drawRowAt(g, ry, rows[idx], inv);
  }
  if (sb) {
    int track = max_rows * ROW_H;
    int thumb = track * max_rows / n;
    if (thumb < 4) thumb = 4;
    int ty = y0 + (track - thumb) * top / (n - max_rows);
    for (int y = y0; y < y0 + track; y += 3) g.drawPixel(W - 1, y, 1);
    g.fillRect(W - 1, ty, 1, thumb, 1);
  }
}

/** Static info lines (no cursor) under the status bar. */
inline void lines(Adafruit_GFX& g, const char* const* ls, int n, int y0 = LIST_Y) {
  for (int i = 0; i < n && i < ROWS; i++) {
    char t[24];
    fit(t, sizeof(t), ls[i], C6lFont::Body, W - 6);
    text(g, 3, y0 + i * ROW_H + 2, t, C6lFont::Body);
  }
}

// ---------------------------------------------------------------- carousel

struct CarouselItem {
  const uint8_t* icon16;
  const char* label;
  int badge;
};

/** Home carousel: one big icon + bold label, neighbours peeking on the sides, page dots. */
inline void carousel(Adafruit_GFX& g, const CarouselItem* items, int n, int cursor, bool lit,
                     uint32_t now) {
  AnimState& a = anim();
  // Unwrap so that last -> first glides forward instead of rewinding.
  float cur = a.carousel.to;
  float target = (float)cursor;
  if (a.carousel_epoch != a.epoch || !a.carousel.init) {
    a.carousel.snap(target);
    a.carousel_epoch = a.epoch;
  } else {
    int cur_i = ((int)cur % n + n) % n;
    if (cur_i != cursor) {
      int step = (cursor - cur_i + n) % n;   // forward steps (click only goes forward)
      a.carousel.target(cur + (float)step, now);
    }
  }
  float pos = a.carousel.value(now);
  // keep numbers small once the glide is over
  if (!a.carousel.running(now) && (a.carousel.to >= n || a.carousel.to < 0)) {
    a.carousel.snap((float)cursor);
    pos = (float)cursor;
  }

  const int spacing = 40;
  const int icon_y = 11;
  int base = (int)floorf(pos);
  float frac = pos - (float)base;
  for (int k = -1; k <= 2; k++) {
    int idx = ((base + k) % n + n) % n;
    int cx = W / 2 + (int)roundf(((float)k - frac) * spacing);
    if (cx < -10 || cx > W + 10) continue;
    g.drawBitmap(cx - 8, icon_y, items[idx].icon16, 16, 16, 1);
    if (items[idx].badge > 0) badge(g, cx + 8, icon_y + 2, items[idx].badge);
    // side icons dimmed so the centre one stands out
    if (abs(cx - W / 2) > 12) fade(g, cx - 10, icon_y - 4, 22, 22, 2);
  }
  // centred label slides with the icon and dims mid-glide
  int li = ((int)roundf(pos) % n + n) % n;
  float off = pos - roundf(pos);
  int lx = W / 2 - (int)roundf(off * spacing);
  if (lit) textCentered(g, lx, 30, items[li].label, C6lFont::Bold);
  if (fabsf(off) > 0.2f) fade(g, 0, 29, W, 11, 2);
  // page dots
  int dots_w = n * 6;
  int x0 = (W - dots_w) / 2 + 1;
  for (int i = 0; i < n; i++) {
    int x = x0 + i * 6;
    if (i == li) g.fillRoundRect(x, 44, 5, 3, 1, 1);
    else g.drawFastHLine(x + 1, 45, 2, 1);
  }
}

// ---------------------------------------------------------------- overlays

/** Rounded box with a 1px black halo, drawn over whatever is on screen. */
inline void box(Adafruit_GFX& g, int x, int y, int w, int h) {
  g.fillRoundRect(x - 1, y - 1, w + 2, h + 2, 5, 0);
  g.drawRoundRect(x, y, w, h, 4, 1);
}

/**
 * Centred message box. '\n' forces a line break, long lines are wrapped.
 * Up to 4 lines in the body font.
 */
inline void messageBox(Adafruit_GFX& g, const char* msg) {
  char ls[4][24];
  int n = 0;
  char buf[64];
  strncpy(buf, msg ? msg : "", sizeof(buf) - 1);
  buf[sizeof(buf) - 1] = 0;
  char* save = nullptr;
  for (char* part = strtok_r(buf, "\n", &save); part && n < 4; part = strtok_r(nullptr, "\n", &save)) {
    n += wrap(part, C6lFont::Body, W - 8, &ls[n], 4 - n);
  }
  if (n == 0) { strcpy(ls[0], "?"); n = 1; }
  int h = n * 10 + 4;
  int y = (H - h) / 2;
  if (y < 1) y = 1;
  box(g, 1, y, W - 2, h);
  for (int i = 0; i < n; i++) textCentered(g, W / 2, y + 2 + i * 10, ls[i], C6lFont::Body);
}

/** Centred pick list in a rounded box (4 rows visible, scrolls past that), pill on the cursor. */
inline void pickBox(Adafruit_GFX& g, const char* const* items, int n, int cursor, bool lit) {
  const int rows = n > 4 ? 4 : n;
  const int first = (n > 4 && cursor > 3) ? cursor - 3 : 0;
  int h = rows * ROW_H + 4;
  int y = (H - h) / 2;
  box(g, 4, y, W - 8, h);
  for (int k = 0; k < rows; k++) {
    int i = first + k;
    int ry = y + 2 + k * ROW_H;
    bool sel = (i == cursor) && lit;
    if (sel) g.fillRoundRect(6, ry, W - 12, ROW_H, 4, 1);
    textCentered(g, W / 2, ry + 2, items[i], C6lFont::Body, sel ? 0 : 1);
  }
}

/** New-message toast sliding down from the top. t: 0 = hidden, 1 = fully shown. */
inline void toast(Adafruit_GFX& g, float t, const char* name, bool is_dm) {
  int y = (int)roundf(-17.f + 17.f * t);
  if (y <= -17) return;
  g.fillRect(0, y, W, 17, 0);
  g.fillRoundRect(1, y, W - 2, 16, 4, 1);
  g.drawBitmap(5, y + 6, GLYPH_ENV, 7, 5, 0);
  char t2[20];
  fit(t2, sizeof(t2), name, C6lFont::Bold, W - 20);
  text(g, 16, y + 2, t2, C6lFont::Bold, 0);
  text(g, 16, y + 10, is_dm ? "new message" : "channel", C6lFont::Tiny, 0);
}

// ---------------------------------------------------------------- screens

/** Bluetooth pairing screen: title, pulsing rings around the BLE glyph, big PIN. */
inline void pinScreen(Adafruit_GFX& g, uint32_t pin, int state, uint32_t now) {
  // state: 0 = waiting for the phone, 1 = connected, 2 = BLE error
  g.fillRect(0, 0, W, H, 0);
  const int cx = W / 2, cy = 22;
  if (state == 0) {
    for (int k = 0; k < 2; k++) {
      int r = 5 + (int)((now / 60 + k * 6) % 12);
      g.drawCircle(cx, cy, r, 1);
    }
    g.fillRect(0, 0, W, 12, 0);
    g.fillRect(0, 33, W, H - 33, 0);
    g.drawBitmap(cx - 2, cy - 3, GLYPH_BT, 5, 7, 1);
    textCentered(g, cx, 1, "Pairing", C6lFont::Bold);
    char s[12];
    if (pin) snprintf(s, sizeof(s), "%03lu %03lu", (unsigned long)(pin / 1000), (unsigned long)(pin % 1000));
    else strcpy(s, "--- ---");
    textCentered(g, cx, 36, s, C6lFont::Digits);
  } else if (state == 1) {
    textCentered(g, cx, 1, "Paired", C6lFont::Bold);
    g.drawCircle(cx, cy, 9, 1);
    // check mark
    g.drawLine(cx - 4, cy, cx - 1, cy + 3, 1);
    g.drawLine(cx - 1, cy + 3, cx + 5, cy - 3, 1);
    g.drawLine(cx - 4, cy + 1, cx - 1, cy + 4, 1);
    g.drawLine(cx - 1, cy + 4, cx + 5, cy - 2, 1);
    textCentered(g, cx, 37, "hold = back", C6lFont::Tiny);
  } else {
    textCentered(g, cx, 1, "BLE error", C6lFont::Bold);
    textCentered(g, cx, 20, "see BLE info", C6lFont::Body);
    textCentered(g, cx, 37, "hold = back", C6lFont::Tiny);
  }
}

// Radio animation timing: active phase, then a "done" phase with a tick or a cross.
static constexpr uint32_t ADVERT_ACTIVE_MS = 1600;
static constexpr uint32_t DISCOVER_ACTIVE_MS = 5000;
static constexpr uint32_t DONE_MS = 1300;

/**
 * "Task done" mark: a circle that closes, then a tick (ok) or a cross drawn stroke by
 * stroke. t: 0..1 over the drawing (stays complete after 1).
 */
inline void doneMark(Adafruit_GFX& g, int cx, int cy, bool ok, float t) {
  const int R = 10;
  float tc = t / 0.45f;   // circle first
  if (tc >= 1.f) {
    g.drawCircle(cx, cy, R, 1);
    g.drawCircle(cx, cy, R - 1, 1);
  } else {
    int steps = (int)(tc * 48);
    for (int i = 0; i < steps; i++) {
      float a = -1.5708f + i * (6.2832f / 48);
      for (int r = R - 1; r <= R; r++)
        g.drawPixel(cx + (int)roundf(r * cosf(a)), cy + (int)roundf(r * sinf(a)), 1);
    }
  }
  float tm = (t - 0.45f) / 0.45f;   // then the mark
  if (tm <= 0.f) return;
  if (tm > 1.f) tm = 1.f;
  auto seg = [&](int x0, int y0, int x1, int y1, float u) {
    if (u <= 0.f) return;
    if (u > 1.f) u = 1.f;
    int xe = x0 + (int)roundf((x1 - x0) * u), ye = y0 + (int)roundf((y1 - y0) * u);
    g.drawLine(x0, y0, xe, ye, 1);
    g.drawLine(x0, y0 + 1, xe, ye + 1, 1);
  };
  if (ok) {
    seg(cx - 5, cy, cx - 2, cy + 3, tm * 2.f);
    seg(cx - 2, cy + 3, cx + 5, cy - 4, tm * 2.f - 1.f);
  } else {
    seg(cx - 4, cy - 4, cx + 4, cy + 4, tm * 2.f);
    seg(cx + 4, cy - 4, cx - 4, cy + 4, tm * 2.f - 1.f);
  }
}

/**
 * Full-screen radio animation, shown when an advert or a node discover is sent
 * (from the app over BLE/USB/WiFi/Grove, or from the C6L menus).
 * kind 0 = advert: rings spread out from the node, then a tick and "sent".
 * kind 1 = discover: radar sweep with one blip per reply, then a tick and the
 * number of replies (a cross when nobody answered). el = ms since the start.
 */
inline void radioAnim(Adafruit_GFX& g, int kind, bool flood, uint32_t el, int replies) {
  g.fillRect(0, 0, W, H, 0);
  const int cx = W / 2, cy = 25;
  const uint32_t active = kind == 0 ? ADVERT_ACTIVE_MS : DISCOVER_ACTIVE_MS;
  if (el >= active) {   // done phase
    float t = (float)(el - active) / 500.f;
    bool ok = (kind == 0) || replies > 0;
    textCentered(g, cx, 1, kind == 0 ? "Advert" : "Discover", C6lFont::Bold);
    doneMark(g, cx, cy, ok, t);
    char b[20];
    if (kind == 0) snprintf(b, sizeof(b), "%s sent", flood ? "flood" : "local");
    else if (replies <= 0) strcpy(b, "no reply");
    else snprintf(b, sizeof(b), replies == 1 ? "%d reply" : "%d replies", replies);
    textCentered(g, cx, 41, b, C6lFont::Tiny);
    return;
  }
  if (kind == 0) {
    for (int k = 0; k < 3; k++) {
      int r = 4 + (int)((el / 35 + k * 7) % 21);
      g.drawCircle(cx, cy, r, 1);
    }
    g.fillRect(0, 0, W, 12, 0);
    g.fillRect(0, 39, W, H - 39, 0);
    g.fillCircle(cx, cy, 3, 1);
    textCentered(g, cx, 1, "Advert", C6lFont::Bold);
    textCentered(g, cx, 41, flood ? "flood" : "local", C6lFont::Tiny);
    // progress line at the bottom
    g.drawFastHLine(0, H - 1, (int)(el * (uint32_t)W / active), 1);
  } else {
    const int R = 13;
    g.drawCircle(cx, cy, R, 1);
    for (int a = 0; a < 360; a += 30) {
      float rad = a * 0.0174533f;
      g.drawPixel(cx + (int)roundf(7 * cosf(rad)), cy + (int)roundf(7 * sinf(rad)), 1);
    }
    float a = (float)el * 0.0063f;   // ~1 turn per second
    g.drawLine(cx, cy, cx + (int)roundf(R * cosf(a)), cy + (int)roundf(R * sinf(a)), 1);
    for (int k = 1; k <= 3; k++) {   // dotted trail behind the sweep
      float b = a - 0.22f * k;
      for (int r = 3; r < R; r += k + 1)
        g.drawPixel(cx + (int)roundf(r * cosf(b)), cy + (int)roundf(r * sinf(b)), 1);
    }
    int n = replies > 8 ? 8 : replies;
    for (int i = 0; i < n; i++) {
      float b = 0.7f + 2.4f * i;
      int r = 5 + (i * 5) % 7;
      g.fillRect(cx + (int)roundf(r * cosf(b)) - 1, cy + (int)roundf(r * sinf(b)) - 1, 3, 3, 1);
    }
    g.fillRect(0, 0, W, 11, 0);
    textCentered(g, cx, 1, "Discover", C6lFont::Bold);
    char b[16];
    if (replies <= 0) strcpy(b, "listening");
    else snprintf(b, sizeof(b), replies == 1 ? "%d reply" : "%d replies", replies);
    g.fillRect(0, 40, W, H - 40, 0);
    textCentered(g, cx, 41, b, C6lFont::Tiny);
    g.drawFastHLine(0, H - 1, (int)(el * (uint32_t)W / active), 1);
  }
}

/**
 * "Message sent" animation: the envelope takes off from bottom left to top right
 * with a dotted trail, then "Sent" and the recipient. el = ms since the start.
 */
inline void sentAnim(Adafruit_GFX& g, const char* to, bool is_channel, uint32_t el) {
  g.fillRect(0, 0, W, H, 0);
  const uint32_t FLY = 900;
  if (el < FLY) {
    float u0 = (float)el / FLY;
    float t = u0 * u0 * 1.25f;   // accelerates like a take-off and leaves the screen
    // quadratic curve from (2,34) to (66,-14), bulging down-right
    float x0 = 2, y0 = 34, x1 = 44, y1 = 34, x2 = 66, y2 = -14;
    auto px = [&](float u) { return (1 - u) * (1 - u) * x0 + 2 * (1 - u) * u * x1 + u * u * x2; };
    auto py = [&](float u) { return (1 - u) * (1 - u) * y0 + 2 * (1 - u) * u * y1 + u * u * y2; };
    for (int k = 1; k <= 8; k++) {   // trail
      float u = t - k * 0.06f;
      if (u < 0) break;
      g.drawPixel((int)px(u) + 8, (int)py(u) + 8, 1);
      if (k < 4) g.drawPixel((int)px(u) + 6, (int)py(u) + 9, 1);
    }
    int ex = (int)px(t), ey = (int)py(t);
    g.fillRect(ex - 1, ey - 1, 18, 18, 0);
    g.drawBitmap(ex, ey, ICON16_ENVELOPE_CLOSED, 16, 16, 1);
    // speed lines
    g.drawFastHLine(ex - 7, ey + 6, 4, 1);
    g.drawFastHLine(ex - 9, ey + 10, 5, 1);
  } else {
    uint32_t e2 = el - FLY;
    int level = (int)(e2 / 60);   // fade in over ~240 ms
    textCentered(g, W / 2, 8, "Sent", C6lFont::Bold);
    char name[24];
    char tmp[24];
    snprintf(tmp, sizeof(tmp), "%s%s", is_channel ? "#" : "", to ? to : "?");
    fit(name, sizeof(name), tmp, C6lFont::Body, W - 4);
    textCentered(g, W / 2, 24, name, C6lFont::Body);
    int w = (int)(30.f * easeOut((float)e2 / 300.f));
    g.drawFastHLine(W / 2 - w / 2, 20, w, 1);
    if (level < 4) fade(g, 0, 0, W, H, level);
  }
}

/** Boot wordmark; t in [0..1] fades it in and grows the underline. */
inline void bootFrame(Adafruit_GFX& g, float t, const char* version) {
  g.fillRect(0, 0, W, H, 0);
  textCentered(g, W / 2, 13, "MeshCore", C6lFont::Bold);
  int level = (int)(t * 5.f);   // 0..4 fade steps
  if (level < 4) fade(g, 0, 0, W, 30, level);
  float u = (t - 0.4f) / 0.4f;
  int w = (int)(52.f * easeOut(u));
  if (w > 0) g.drawFastHLine(W / 2 - w / 2, 26, w, 1);
  if (t > 0.75f && version) {   // e.g. "C6L v1.19.3"
    char v[24];
    snprintf(v, sizeof(v), "C6L %s", version);
    char f2[24];
    fit(f2, sizeof(f2), v, C6lFont::Tiny, W - 2);
    textCentered(g, W / 2, 33, f2, C6lFont::Tiny);
  }
}


// ---------------------------------------------------------------- screensaver

/** Days since 1970-01-01 for a civil date (proleptic Gregorian). */
inline int32_t daysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (int32_t)doe - 719468;
}

inline int yearFromDays(int32_t z) {
  z += 719468;
  const int era = (z >= 0 ? z : z - 146096) / 146097;
  const unsigned doe = (unsigned)(z - era * 146097);
  const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const unsigned mp = (5 * doy + 2) / 153;
  const unsigned m = mp < 10 ? mp + 3 : mp - 9;
  return (int)yoe + era * 400 + (m <= 2);
}

/** UTC epoch of the last Sunday of a 31-day month, 01:00 UTC (EU DST switch). */
inline uint32_t euSwitch(int y, unsigned m) {
  int32_t d31 = daysFromCivil(y, m, 31);
  int wd = (int)((d31 + 4) % 7);  // 0 = Sunday
  return (uint32_t)(d31 - wd) * 86400u + 3600u;
}

/** Clock zones offered in Settings → Device → Clock. */
static const int CLOCK_ZONE_N = 5;
static const char* const CLOCK_ZONE_ITEMS[CLOCK_ZONE_N] = {"Off", "UTC", "London", "Paris", "Athens"};

/** Local hour/minute from a UTC epoch. Returns false when the clock is off or unknown. */
inline bool localTime(uint32_t utc, uint8_t zone, int& hh, int& mm) {
  if (zone == 0 || zone >= CLOCK_ZONE_N || utc < 1704067200u) return false;  // before 2024: never synced
  int32_t off = 0;
  if (zone >= 2) {
    off = (int32_t)(zone - 2) * 3600;               // London 0, Paris +1, Athens +2
    int y = yearFromDays((int32_t)(utc / 86400u));
    if (utc >= euSwitch(y, 3) && utc < euSwitch(y, 10)) off += 3600;  // summer time
  }
  uint32_t t = utc + off;
  hh = (int)((t / 3600u) % 24u);
  mm = (int)((t / 60u) % 60u);
  return true;
}

/** Back-and-forth position in [0, range] (DVD-style bounce). */
inline int bounce(uint32_t el_ms, uint32_t ms_per_px, int range) {
  if (range <= 0) return 0;
  uint32_t p = (el_ms / ms_per_px) % (uint32_t)(2 * range);
  return (int)(p <= (uint32_t)range ? p : 2 * range - p);
}

/**
 * Screensaver "floating clock": time (or the node name when no clock) and the
 * unread count drift slowly around the screen so no pixel stays lit for long.
 */
inline void saverClock(Adafruit_GFX& g, uint32_t el, bool has_time, int hh, int mm,
                       int unread, const char* name) {
  g.fillScreen(0);
  char hm[8], mn[4];
  snprintf(hm, sizeof(hm), "%02d", hh);
  snprintf(mn, sizeof(mn), "%02d", mm);
  const C6lFont big = has_time ? C6lFont::Digits : C6lFont::Bold;
  char nm[16] = "";
  if (!has_time) fit(nm, sizeof(nm), name ? name : "MeshCore", C6lFont::Bold, W - 2);
  const int bw = has_time ? textWidth("00:00", big) : textWidth(nm, big);
  const int bh = capHeight(big) + 5 + 5;  // digits + gap + envelope row
  const int x = bounce(el, 110, W - bw);
  const int y = bounce(el + 2400, 170, H - bh);
  if (has_time) {
    int cx = x;
    text(g, cx, y, hm, big);
    cx += textWidth(hm, big);
    if ((el / 500) % 2 == 0) text(g, cx, y, ":", big);
    cx += textWidth(":", big);
    text(g, cx, y, mn, big);
  } else {
    text(g, x, y, nm, big);
  }
  if (unread > 0) {
    const int uy = y + capHeight(big) + 5;
    g.drawRect(x, uy, 7, 5, 1);
    g.drawLine(x, uy, x + 3, uy + 2, 1);
    g.drawLine(x + 6, uy, x + 3, uy + 2, 1);
    char n[6];
    snprintf(n, sizeof(n), "%d", unread > 99 ? 99 : unread);
    text(g, x + 9, uy, n, C6lFont::Tiny);
  }
}

}  // namespace C6lTheme
