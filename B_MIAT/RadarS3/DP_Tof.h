#pragma once
// [A22] datapath：VL53L0X 單次量測拆成「啟動、查詢、讀取」三個不等待的函式
#include <Wire.h>
#include <VL53L0X.h>
#include "Config.h"
class TofDriver {
  VL53L0X s_;
  bool ready_ = false;
  uint8_t stopVar_ = 0;
  void unlock() { s_.writeReg(0x80, 1); s_.writeReg(0xFF, 1); s_.writeReg(0x00, 0); }
  void lock()   { s_.writeReg(0x00, 1); s_.writeReg(0xFF, 0); s_.writeReg(0x80, 0); }
public:
  bool begin() {                                       // [R15]
    Wire.beginTransmission(0x29);
    if (Wire.endTransmission() != 0) { ready_ = false; Serial.println("NO ACK 0x29: check 3V3 GND SDA5 SCL6"); return false; }
    if (ready_) return true;
    s_.setTimeout(RANGE_TIMEOUT_MS);
    ready_ = s_.init();
    if (ready_) { unlock(); stopVar_ = s_.readReg(0x91); lock(); }
    Serial.println(ready_ ? "0x29 OK" : "INIT FAILED: power cycle");
    return ready_;
  }
  void invalidate() { ready_ = false; }
  void startSingle() {                                 // 同 Pololu readRangeSingleMillimeters() 的啟動段
    s_.writeReg(VL53L0X::SYSTEM_INTERRUPT_CLEAR, 1);
    unlock(); s_.writeReg(0x91, stopVar_); lock();
    s_.writeReg(VL53L0X::SYSRANGE_START, 1);
  }
  bool dataReady() {
    uint8_t v = s_.readReg(VL53L0X::RESULT_INTERRUPT_STATUS);
    return s_.last_status == 0 && (v & 0x07);          // 斷線時讀值不可信，視為未完成
  }
  int readMm() {
    int d = s_.readReg16Bit(VL53L0X::RESULT_RANGE_STATUS + 10);
    s_.writeReg(VL53L0X::SYSTEM_INTERRUPT_CLEAR, 1);
    return d > 0 && d < 8190 ? d : 0;
  }
};
