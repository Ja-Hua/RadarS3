#pragma once
// [A21] datapath：SG90 脈寬輸出
#include "Config.h"
class ServoPwm {
  bool on_ = false;
public:
  void write(int angle) {                              // [R04][R05]
    if (!on_) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
      ledcAttach(SERVO_PIN, 50, 14);
#else
      ledcSetup(0, 50, 14); ledcAttachPin(SERVO_PIN, 0);
#endif
      on_ = true;
    }
    int us = constrain(PULSE_CENTER + SIGN * US_PER_DEG * angle, 900, 2100);
    uint32_t duty = (us * 16383UL + 10000) / 20000;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcWrite(SERVO_PIN, duty);
#else
    ledcWrite(0, duty);
#endif
  }
  void off() {                                         // [R03]
    if (on_) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
      ledcDetach(SERVO_PIN);
#else
      ledcDetachPin(SERVO_PIN);
#endif
      on_ = false;
    }
    pinMode(SERVO_PIN, OUTPUT); digitalWrite(SERVO_PIN, LOW);
  }
};
