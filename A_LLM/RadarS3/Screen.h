#pragma once
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <XPT2046_Touchscreen.h>
#include <Preferences.h>
#include "TargetTracker.h"

constexpr uint16_t C_BLACK = 0x0000, C_WHITE = 0xFFFF, C_GRID = 0x02A6, C_GREEN = 0x07F0;
constexpr uint16_t C_CYAN = 0x07FF, C_YELLOW = 0xFFE0, C_RED = 0xF800, C_BTN = 0x022C;

class Screen {
public:
  void open() {
    if (opened) return;
    SPI.begin(PIN_SCK, PIN_MISO, PIN_MOSI, PIN_TFT_CS);
    tft.begin(16000000);
    tft.setRotation(1);
    tft.setTextWrap(false);
    touch.begin();
    touch.setRotation(1);
    opened = true;
  }
  bool isOpen() const { return opened; }

  void drawBase() {
    tft.fillScreen(C_BLACK);
    lastRay = NONE;
    lastDotX = -1;
    memset(map, 0, sizeof(map));
    drawGrid();
    button(0, "RUN");
    button(1, "STOP");
    button(2, "GATE");
    print(4, 34, 2, C_GREEN, "L");
    print(301, 34, 2, C_GREEN, "R");
  }

  void testDot() { tft.fillCircle(160, 106, 5, C_YELLOW); }

  void message(const char* text, uint16_t color) {
    tft.fillRect(0, 0, 320, 24, C_BLACK);
    print(4, 5, 2, color, text);
  }

  void update(int angle, int mm, const TargetTracker& t, char mode) {
    // 清除上一次的掃描線與目標點
    if (lastRay != NONE) line(lastRay, C_BLACK);
    if (lastDotX >= 0) tft.fillCircle(lastDotX, lastDotY, 5, C_BLACK);
    drawGrid();
    if (mode == 's') drawMap(angle, mm);
    line(angle, t.phase == Phase::SEARCH ? C_GREEN : C_CYAN);
    lastRay = angle;
    lastDotX = -1;
    char buf[32];
    if (t.range > 0) {
      int r = toPixels(t.range);
      lastDotX = polarX(t.center, r);
      lastDotY = polarY(t.center, r);
      tft.fillCircle(lastDotX, lastDotY, 5, t.range <= ALERT_MM ? C_RED : C_YELLOW);
      snprintf(buf, sizeof(buf), "%-6s %+3d deg %3d cm ", t.phaseName(), t.center, t.range / 10);
    } else {
      snprintf(buf, sizeof(buf), "%-6s --- deg --- cm ", t.phaseName());
    }
    print(4, 5, 2, C_CYAN, buf);
    snprintf(buf, sizeof(buf), "GATE %d cm ", t.gate / 10);
    print(236, 184, 1, C_YELLOW, buf);
    if (mode == 'd') print(284, 26, 2, C_YELLOW, "SIM");
  }

  void drawCross(int x, int y) {
    tft.fillScreen(C_BLACK);
    print(70, 110, 2, C_CYAN, "TOUCH THE CROSS");
    tft.drawFastHLine(x - 10, y, 21, C_YELLOW);
    tft.drawFastVLine(x, y - 10, 21, C_YELLOW);
  }

  bool rawTouch(int& x, int& y) {
    if (!opened || !touch.touched()) return false;
    TS_Point p = touch.getPoint();
    x = p.x;
    y = p.y;
    return p.z >= 200;
  }

private:
  static constexpr int NONE = 999;
  Adafruit_ILI9341 tft{PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST};
  XPT2046_Touchscreen touch{PIN_TOUCH_CS};
  bool opened = false;
  int lastRay = NONE, lastDotX = -1, lastDotY = 0;
  uint8_t map[13] = {};

  static int toPixels(int mm) { return min(148, mm * 148 / 1000); }
  static int polarX(int deg, int r) { return 160 + (int)roundf(r * sinf(deg * DEG_TO_RAD)); }
  static int polarY(int deg, int r) { return 180 - (int)roundf(r * cosf(deg * DEG_TO_RAD)); }
  void line(int deg, uint16_t color) { tft.drawLine(160, 180, polarX(deg, 148), polarY(deg, 148), color); }
  void print(int x, int y, int size, uint16_t color, const char* s) {
    tft.setTextSize(size);
    tft.setTextColor(color, C_BLACK);
    tft.setCursor(x, y);
    tft.print(s);
  }
  void button(int i, const char* label) {
    int x = i * 108;
    tft.fillRect(x, 200, 104, 40, C_BTN);
    tft.setTextSize(2);
    tft.setTextColor(C_WHITE);
    tft.setCursor(x + 28, 212);
    tft.print(label);
  }
  void drawGrid() {
    for (int a = -60; a <= 60; a += 30) line(a, C_GRID);
    for (int r = 37; r <= 148; r += 37)
      for (int a = -60; a < 60; a += 4)
        tft.drawLine(polarX(a, r), polarY(a, r), polarX(a + 4, r), polarY(a + 4, r), C_GRID);
  }
  void drawMap(int angle, int mm) {
    int i = (angle + 60) / 10;
    if (map[i]) tft.fillCircle(polarX(angle, map[i]), polarY(angle, map[i]), 3, C_BLACK);
    map[i] = mm >= 100 && mm <= 1000 ? toPixels(mm) : 0;
    for (int k = 0; k < 13; k++)
      if (map[k]) tft.fillCircle(polarX(k * 10 - 60, map[k]), polarY(k * 10 - 60, map[k]), 3, C_YELLOW);
  }
};

// 三點觸控校正
class TouchCalibration {
public:
  bool valid = false;
  void load() {
    prefs.begin("radar", false);
    if (prefs.getBytesLength("xy") == sizeof(c)) {
      prefs.getBytes("xy", c, sizeof(c));
      valid = labs(det()) > 1000000;
    }
  }
  void setPoint(int i, int x, int y) { c[2 * i] = x; c[2 * i + 1] = y; }
  bool finish() {
    valid = labs(det()) > 1000000;
    if (valid) prefs.putBytes("xy", c, sizeof(c));
    return valid;
  }
  void toScreen(int rx, int ry, int& x, int& y) const {
    long u = rx - c[0], v = ry - c[1];
    float d = det();
    x = 24 + 271.0f * (u * (c[5] - c[1]) - v * (c[4] - c[0])) / d;
    y = 24 + 191.0f * (v * (c[2] - c[0]) - u * (c[3] - c[1])) / d;
  }
private:
  Preferences prefs;
  int c[6] = {};
  long det() const { return (long)(c[2] - c[0]) * (c[5] - c[1]) - (long)(c[4] - c[0]) * (c[3] - c[1]); }
};
