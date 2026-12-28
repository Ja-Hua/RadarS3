#pragma once
#include <Wire.h>
#include <VL53L0X.h>
#include "Config.h"

// SG90 伺服馬達
class ServoDriver {
public:
  void moveTo(int angle) {
    angle = constrain(angle, -ANGLE_LIMIT, ANGLE_LIMIT);
    if (!attached) attach();
    int us = constrain(PULSE_CENTER + SIGN * angle * US_PER_DEG, 900, 2100);
    write((us * 16383UL + 10000) / 20000);
    // 上次移動沒走完就被中斷時，實際位置未知，改用全行程估計
    int travel = positionKnown && ready() ? abs(angle - lastAngle) : 2 * ANGLE_LIMIT;
    readyAt = millis() + SETTLE_BASE_MS + travel * SETTLE_PER_DEG_MS;
    lastAngle = angle;
    positionKnown = true;
  }
  bool ready() const { return (int32_t)(millis() - readyAt) >= 0; }
  void detach() {
    if (attached) {
      if (!ready()) positionKnown = false;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
      ledcDetach(PIN_SERVO);
#else
      ledcDetachPin(PIN_SERVO);
#endif
      attached = false;
    }
    pinMode(PIN_SERVO, OUTPUT);
    digitalWrite(PIN_SERVO, LOW);
  }
private:
  bool attached = false;
  bool positionKnown = true;
  int lastAngle = 0;
  unsigned long readyAt = 0;
  void attach() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttach(PIN_SERVO, 50, 14);
#else
    ledcSetup(0, 50, 14);
    ledcAttachPin(PIN_SERVO, 0);
#endif
    attached = true;
  }
  void write(uint32_t duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcWrite(PIN_SERVO, duty);
#else
    ledcWrite(0, duty);
#endif
  }
};

// VL53L0X 距離感測器
class RangeSensor {
public:
  int timeouts = 0;
  bool begin() {
    Wire.beginTransmission(0x29);
    if (Wire.endTransmission() != 0) {
      ready = false;
      Serial.println("SENSOR ERROR: no response at 0x29, check wiring");
      return false;
    }
    if (ready) return true;
    sensor.setTimeout(SENSOR_TIMEOUT_MS);
    ready = sensor.init();
    Serial.println(ready ? "SENSOR OK" : "SENSOR ERROR: init failed");
    return ready;
  }
  // -1 逾時，0 無可用讀值
  int read() {
    int mm = sensor.readRangeSingleMillimeters();
    if (sensor.timeoutOccurred()) { timeouts++; return -1; }
    timeouts = 0;
    return mm > 0 && mm < 8190 ? mm : 0;
  }
  void invalidate() { ready = false; }
private:
  VL53L0X sensor;
  bool ready = false;
};

// LED 與蜂鳴器
class AlertOutput {
public:
  enum Level { OFF, GREEN, YELLOW, RED };
  void begin() {
    if (LEDS) { pinMode(PIN_LED_G, OUTPUT); pinMode(PIN_LED_Y, OUTPUT); pinMode(PIN_LED_R, OUTPUT); }
    if (BUZZ) pinMode(PIN_BUZZER, OUTPUT);
    set(OFF);
  }
  void set(Level level) {
    if (LEDS) {
      digitalWrite(PIN_LED_G, level == GREEN);
      digitalWrite(PIN_LED_Y, level == YELLOW);
      digitalWrite(PIN_LED_R, level == RED);
    }
    if (BUZZ) digitalWrite(PIN_BUZZER, level == RED ? BUZZER_ON : !BUZZER_ON);
  }
};
