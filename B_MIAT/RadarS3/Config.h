#pragma once
// A0 的 Control 與 Mechanism：所有規則、限制與腳位集中在這裡
#include <Arduino.h>
constexpr int SDA_PIN=5, SCL_PIN=6, SERVO_PIN=18;
constexpr int TFT_CS_PIN=10, TFT_DC_PIN=9, TFT_RST_PIN=8, TOUCH_CS_PIN=16;
constexpr int GREEN_PIN=4, YELLOW_PIN=7, RED_PIN=15, BEEP_PIN=17, BEEP_ON=LOW;
constexpr bool LEDS=false, BUZZ=false;
constexpr int PULSE_CENTER=1500, US_PER_DEG=10, SIGN=1;  // A21 馬達校正參數，見使用手冊第 06 節
constexpr char AUTO_BOOT='0';                            // A1 開機指令，'0' 表示待機
constexpr int ANGLE_MAX=60;                              // R05
constexpr int SETTLE_BASE_MS=35, SETTLE_MS_PER_DEG=3;    // R06
constexpr int VALID_MIN_MM=100, SPLIT_MM=150, MATCH_MM=250; // R09
constexpr int LOST_PASSES=2;                             // R10
constexpr int ALERT_MM=250;                              // R13
constexpr int RANGE_TIMEOUT_MS=150, MAX_TIMEOUTS=3;      // R14
