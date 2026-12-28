#pragma once
// [A42] datapath：燈號與蜂鳴器
#include "Config.h"
class AlertOut {
public:
  void begin() {
    if (LEDS) { pinMode(GREEN_PIN, OUTPUT); pinMode(YELLOW_PIN, OUTPUT); pinMode(RED_PIN, OUTPUT); }
    if (BUZZ) pinMode(BEEP_PIN, OUTPUT);
    set(0);
  }
  void set(int level) {                                // 0 全關、1 綠、2 黃、3 紅＋鳴叫 [R13][R18]
    if (LEDS) { digitalWrite(GREEN_PIN, level == 1); digitalWrite(YELLOW_PIN, level == 2); digitalWrite(RED_PIN, level == 3); }
    if (BUZZ) digitalWrite(BEEP_PIN, level == 3 ? BEEP_ON : !BEEP_ON);
  }
};
