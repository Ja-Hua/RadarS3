#pragma once
// A0 主控制器（GRAFCET G0）：只協調啟動、完成、中止，不做運算
#include "A1_Command.h"
#include "A2_Acquire.h"
#include "A3_Track.h"
#include "A4_Present.h"
#include "A5_Service.h"
class A0Main : public Grafcet {
  AlertOut alert; Lcd lcd;
  A1Command a1; A2Acquire a2; A21Locate a21; A22Range a22; A3Track a3; A4Present a4{alert, lcd}; A5Service a5{alert, lcd};
  Command cmd{CMD_STOP, '0'};
  bool runOk = false, serviceOk = false, resetReq = false;
  void initPlatform() {                                                                      // [A0][R01]
    Serial.begin(115200);
    pinMode(TFT_CS_PIN, OUTPUT); digitalWrite(TFT_CS_PIN, HIGH);
    pinMode(TOUCH_CS_PIN, OUTPUT); digitalWrite(TOUCH_CS_PIN, HIGH);
    alert.begin(); Wire.begin(SDA_PIN, SCL_PIN, 100000); a1.touch.cal.load();
    delay(350); Serial.println("RadarS3 READY 115200"); A5Service::help();
  }
  bool prepareRun() {                                                                        // [A0][R15]
    lcd.open(); a1.touch.begin(); lcd.base();
    if (cmd.code != 'd' && !a22.tof.begin()) { lcd.text(4, 5, "CHECK TOF", REDC); return false; }
    a22.timeouts = 0; a1.gateEvt = false; resetReq = true;
    Serial.println("ms,mode,angle_cmd_deg,raw_mm,pass_end,phase,center_deg,range_mm,gate_mm");
    return true;
  }
  void dispatch() {
    cmd = a1.take();
    runOk = cmd.kind == CMD_RUN && prepareRun();
    serviceOk = cmd.kind == CMD_SERVICE && (cmd.code != 'i' || a22.tof.begin());
    done_ = true;
  }
  void safeStop() {                                                                          // [A0][R03][R14]
    a21.release(); alert.set(0);
    if (a22.fault()) {
      a22.tof.invalidate(); a22.timeouts = 0;
      Serial.println("3 TIMEOUTS"); lcd.text(4, 5, "TOF TIMEOUT", REDC);
    } else if (cmd.kind == CMD_STOP) {
      if (lcd.isOpen()) { lcd.base(); lcd.text(4, 5, "STOPPED", GOLD); }
      Serial.println("STOPPED");
    }
    a1.touch.cal.load(); done_ = true;
  }
public:
  A0Main() : Grafcet(0, 0) {}
  void clock() {
    bool abort = a1.pending(), fault = X(4) && a22.fault();
    go("T0-1", S(0), S(1), done_);
    go("T1-2+3", S(1), S(2) | S(3), a1.pending());
    go("T3-5", S(3), S(5), done_ && runOk);
    go("T3-7", S(3), S(7), done_ && serviceOk);
    go("T3-8", S(3), S(8), done_ && !runOk && !serviceOk);
    go("T4-5", S(4), S(5), (a2.done() || a1.gateEvt) && !abort && !fault);
    go("T4-8", S(4), S(8), abort || fault);
    go("T5-6", S(5), S(6), a3.done());
    go("T6-4", S(6), S(4), a4.done() && !abort);
    go("T6-8", S(6), S(8), a4.done() && abort);
    go("T7-8", S(7), S(8), a5.done() || abort);
    go("T2+8-9", S(2) | S(8), S(9), done_);
    go("T9-1", S(9), S(1), done_);
    commit();
    if (X(0)) { initPlatform(); done_ = true; }
    if (a1.gateEvt && (X(1) || (X(7) && cmd.code != 'k'))) {                                 // [A0][R11] 非掃描時直接顯示
      a1.gateEvt = false;
      if (lcd.isOpen()) lcd.gate(a1.gate);
    }
    if (R(3)) dispatch();
    if (R(5)) { resetReq = resetReq || a1.gateEvt; a1.gateEvt = false; }
    if (R(6)) resetReq = false;
    if (R(8)) done_ = true;
    if (R(9)) safeStop();
    // ICOM 接線：上層狀態 active = 下層 start
    bool sim = cmd.code == 'd', serve = X(7);
    a1.calibrating = serve && cmd.code == 'k';
    a1.clock();
    a2.clock(X(4), sim, a3.angle(), a21.done(), a22);
    a21.clock(a2.X(21) || a5.wantMove(), serve ? A5Service::angleOf(cmd.code) : a3.angle());
    a22.clock(a2.X(22) || a5.wantRange());
    a3.clock(X(5), resetReq, a2.out, a1.gate, cmd.code);
    a4.clock(X(6), a3.out, a3.label());
    a5.clock(serve, cmd.code, a22, a1.tapEvt, a1.touch);
  }
};
