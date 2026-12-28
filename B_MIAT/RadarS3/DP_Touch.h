#pragma once
// [A12] datapath：觸控去彈跳與座標換算。校正係數存在 NVS
#include <XPT2046_Touchscreen.h>
#include <Preferences.h>
#include "Config.h"
struct TouchCal {                                      // [R19] 三點校正係數
  int c[6] = {};
  long det() const { return (long)(c[2] - c[0]) * (c[5] - c[1]) - (long)(c[4] - c[0]) * (c[3] - c[1]); }
  bool ok() const { return labs(det()) > 1000000; }
  void load() { Preferences p; p.begin("radar", true); if (p.getBytesLength("xy") == sizeof(c)) p.getBytes("xy", c, sizeof(c)); p.end(); }
  void save() const { Preferences p; p.begin("radar", false); p.putBytes("xy", c, sizeof(c)); p.end(); }
};
class TouchPad {
  XPT2046_Touchscreen ts_{TOUCH_CS_PIN};
  bool begun_ = false, pressed_ = false;
  uint32_t lastTap_ = 0;
public:
  TouchCal cal;
  int x = 0, y = 0;
  void begin() { if (!begun_) { ts_.begin(); ts_.setRotation(1); begun_ = true; } }
  bool tapped(uint32_t now) {                          // 新的一次按下才回傳 true
    if (!begun_ || !ts_.touched()) { pressed_ = false; return false; }
    if (pressed_ || now - lastTap_ < 300) return false;
    TS_Point p = ts_.getPoint();
    if (p.z < 200) return false;
    pressed_ = true; lastTap_ = now; x = p.x; y = p.y;
    return true;
  }
  char button() const {                                // 觸控點 → 指令碼，0 表示不是按鈕
    if (!cal.ok()) return 0;
    const int* c = cal.c;
    long u = x - c[0], v = y - c[1];
    float d = cal.det();
    int sx = 24 + 271.0f * (u * (c[5] - c[1]) - v * (c[4] - c[0])) / d;
    int sy = 24 + 191.0f * (v * (c[2] - c[0]) - u * (c[3] - c[1])) / d;
    if (sy < 200 || sy >= 245 || sx < 0 || sx >= 320) return 0;
    return sx < 106 ? 'r' : sx < 214 ? '0' : 'g';
  }
};
