#pragma once
// [A43] datapath：ILI9341 繪圖。使用權由 A0 的互斥狀態（6、7、9）決定
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include "Config.h"
#include "Interfaces.h"
constexpr uint16_t GRID=0x02a6, MINT=0x07f0, SKY=0x07ff, GOLD=0xffe0, REDC=0xf800, WHITEC=0xffff;
class Lcd {
  Adafruit_ILI9341 t_{TFT_CS_PIN, TFT_DC_PIN, TFT_RST_PIN};
  bool open_ = false;
  int ray_ = 999, dotX_ = -1, dotY_ = 0;
  uint8_t map_[13] = {};
  static int px(int a, int r) { return 160 + (int)roundf(r * sinf(a * DEG_TO_RAD)); }
  static int py(int a, int r) { return 180 - (int)roundf(r * cosf(a * DEG_TO_RAD)); }
  void ray(int a, uint16_t c) { t_.drawLine(160, 180, px(a, 148), py(a, 148), c); }
  void mark(int a, int r, uint16_t c) { t_.fillCircle(px(a, r), py(a, r), 3, c); }
public:
  bool isOpen() const { return open_; }
  void text(int x, int y, const char* s, uint16_t c, int size = 2) { t_.setTextSize(size); t_.setTextColor(c, 0); t_.setCursor(x, y); t_.print(s); }
  void open() {
    if (open_) return;
    SPI.begin(12, 13, 11, TFT_CS_PIN); t_.begin(16000000); t_.setRotation(1); t_.setTextWrap(false);
    open_ = true;
  }
  void grid() {                                        // [R20] 25/50/75/100 cm 弧線
    for (int a = -60; a <= 60; a += 30) ray(a, GRID);
    for (int r = 37; r <= 148; r += 37) for (int a = -60; a < 60; a += 4) t_.drawLine(px(a, r), py(a, r), px(a + 4, r), py(a + 4, r), GRID);
  }
  void base() {
    t_.fillScreen(0); ray_ = 999; dotX_ = -1; memset(map_, 0, sizeof(map_));
    grid();
    const char* name[3] = {"RUN", "STOP", "GATE"};
    for (int i = 0; i < 3; i++) { t_.fillRect(i * 108, 200, 104, 40, 0x022c); t_.setTextColor(WHITEC); t_.setTextSize(2); t_.setCursor(i * 108 + 28, 212); t_.print(name[i]); }
    text(4, 34, "L", MINT); text(301, 34, "R", MINT);
  }
  void testDot() { t_.fillCircle(160, 106, 5, GOLD); }
  void gate(int mm) {
    char b[16]; snprintf(b, sizeof(b), "GATE %d cm", mm / 10);
    t_.fillRect(0, 0, 320, 24, 0); text(4, 5, b, MINT);
  }
  void erase() { if (ray_ != 999) ray(ray_, 0); if (dotX_ >= 0) t_.fillCircle(dotX_, dotY_, 5, 0); ray_ = 999; dotX_ = -1; }
  void plot(const Row& w) {
    if (w.mode == 's') {
      uint8_t& m = map_[(w.s.angle + 60) / 10];
      if (m) mark(w.s.angle, m, 0);
      m = w.s.mm >= 100 && w.s.mm <= 1000 ? w.s.mm * 148 / 1000 : 0;
      for (int i = 0; i < 13; i++) if (map_[i]) mark(i * 10 - 60, map_[i], GOLD);
    }
    ray(w.s.angle, w.t.phase == SEARCH ? MINT : SKY); ray_ = w.s.angle;
    if (w.t.range) { int r = w.t.range * 148 / 1000; dotX_ = px(w.t.center, r); dotY_ = py(w.t.center, r); t_.fillCircle(dotX_, dotY_, 5, w.t.range <= ALERT_MM ? REDC : GOLD); }
  }
  void status(const Row& w, const char* label) {
    char b[32];
    if (w.t.range) snprintf(b, sizeof(b), "%-6s %+3d DEG %3d cm  ", label, w.t.center, w.t.range / 10);
    else snprintf(b, sizeof(b), "%-6s  --- DEG  -- cm  ", label);
    text(4, 5, b, SKY);
    snprintf(b, sizeof(b), "GATE %d cm ", w.gate / 10); text(234, 184, b, GOLD, 1);
    if (w.mode == 'd') text(280, 26, "SIM", GOLD);
  }
  void cross(int x, int y) { t_.fillScreen(0); text(58, 108, "TAP + THEN RELEASE", SKY); t_.drawFastHLine(x - 10, y, 21, GOLD); t_.drawFastVLine(x, y - 10, 21, GOLD); }
};
