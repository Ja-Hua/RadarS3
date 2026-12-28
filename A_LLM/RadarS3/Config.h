#pragma once
#include <Arduino.h>

// ---- 腳位 ----
constexpr int PIN_SDA = 5, PIN_SCL = 6;
constexpr int PIN_SERVO = 18;
constexpr int PIN_TFT_CS = 10, PIN_TFT_DC = 9, PIN_TFT_RST = 8;
constexpr int PIN_SCK = 12, PIN_MISO = 13, PIN_MOSI = 11;
constexpr int PIN_TOUCH_CS = 16;
constexpr int PIN_LED_G = 4, PIN_LED_Y = 7, PIN_LED_R = 15, PIN_BUZZER = 17;

// ---- 選配功能 ----
constexpr bool LEDS = false;
constexpr bool BUZZ = false;
constexpr int BUZZER_ON = LOW;

// ---- 馬達校正（使用手冊第 06 節，實機量測後調整）----
constexpr int PULSE_CENTER = 1500;  // 正前方的脈寬 µs
constexpr int US_PER_DEG = 10;      // 每度脈寬，超出行程時降到 8
constexpr int SIGN = 1;             // 左右相反時改 -1

// ---- 開機後自動執行的指令，'0' 表示待機 ----
constexpr char AUTO_BOOT = '0';

// ---- 掃描參數 ----
constexpr int ANGLE_LIMIT = 60;
constexpr int SETTLE_BASE_MS = 35, SETTLE_PER_DEG_MS = 3;
constexpr int MIN_RANGE_MM = 100;
constexpr int CLUSTER_GAP_MM = 150;
constexpr int MATCH_RANGE_MM = 250;
constexpr int ALERT_MM = 250;
constexpr int MAX_TIMEOUTS = 3;
constexpr int SENSOR_TIMEOUT_MS = 150;
