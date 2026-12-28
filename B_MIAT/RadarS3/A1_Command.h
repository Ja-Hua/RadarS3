#pragma once
// A1 解析操作命令（GRAFCET G1）
#include "Grafcet.h"
#include "Interfaces.h"
#include "DP_Touch.h"
class A1Command : public Grafcet {
  bool pending_ = false, charOk_ = false;
  char code_ = 0;
  Command cmd_{CMD_STOP, '0'};
  uint32_t lastPoll_ = 0;
  static bool ignored(char c) { return c == '\n' || c == '\r' || c == ' '; }                // [A11][R02]
  static CmdKind classify(char c) {                                                          // [A13][R02]
    if (c == '0') return CMD_STOP;
    return c == 's' || c == 'r' || c == 'd' ? CMD_RUN : CMD_SERVICE;
  }
public:
  A1Command() : Grafcet(10, 10) { if (AUTO_BOOT != '0') { cmd_ = {classify(AUTO_BOOT), AUTO_BOOT}; pending_ = true; } }
  TouchPad touch;
  bool calibrating = false;              // Control：校正中，觸控點不轉成命令
  bool tapEvt = false;                   // Output：觸控點
  int gate = 800;                        // Output：GATE 設定
  bool gateEvt = false;
  bool pending() const { return pending_; }
  Command take() { pending_ = false; return cmd_; }
  void clock() {
    uint32_t now = millis();
    bool avail = Serial.available() > 0, due = now - lastPoll_ >= 25;
    bool isGate = code_ == 'g';
    go("T10-11", S(10), S(11), avail && !pending_);
    go("T10-12", S(10), S(12), !avail && due && !pending_);
    go("T11-13", S(11), S(13), charOk_);
    go("T11-10", S(11), S(10), !charOk_);
    go("T12-13", S(12), S(13), code_ != 0);
    go("T12-10", S(12), S(10), code_ == 0);
    go("T13-14", S(13), S(14), !isGate);
    go("T13-15", S(13), S(15), isGate);
    go("T14-10", S(14), S(10), done_);
    go("T15-10", S(15), S(10), done_);
    commit();
    tapEvt = false;
    if (R(11)) { code_ = Serial.read(); charOk_ = !ignored(code_); }
    if (R(12)) {                                                                             // [A12][R19]
      lastPoll_ = now; code_ = 0;
      if (touch.tapped(now)) { if (calibrating) tapEvt = true; else code_ = touch.button(); }
    }
    if (R(14)) { cmd_ = {classify(code_), code_}; pending_ = true; done_ = true; }
    if (R(15)) {                                                                             // [A13][R11]
      gate = gate == 800 ? 600 : gate == 600 ? 400 : 800;
      gateEvt = true; done_ = true;
      Serial.printf("gate_mm=%d\n", gate);
    }
  }
};
