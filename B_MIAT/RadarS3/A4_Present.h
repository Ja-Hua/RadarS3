#pragma once
// A4 呈現掃描結果（GRAFCET G4、G43）
#include "Grafcet.h"
#include "Interfaces.h"
#include "DP_Alert.h"
#include "DP_Lcd.h"
class A43Draw : public Grafcet {         // 繪製雷達畫面 [A43][R20]：拆成四步，每拍只畫一部分
  Lcd& lcd_;
public:
  explicit A43Draw(Lcd& l) : Grafcet(430, 430), lcd_(l) {}
  bool done() const { return X(435); }
  void clock(bool start, const Row& w, const char* label) {
    go("T430-431", S(430), S(431), start);
    go("T431-432", S(431), S(432), done_);
    go("T432-433", S(432), S(433), done_);
    go("T433-434", S(433), S(434), done_);
    go("T434-435", S(434), S(435), done_);
    go("T435-430", S(435), S(430), !start);
    commit();
    if (R(431)) { lcd_.erase(); done_ = true; }
    if (R(432)) { lcd_.grid(); done_ = true; }
    if (R(433)) { lcd_.plot(w); done_ = true; }
    if (R(434)) { lcd_.status(w, label); done_ = true; }
  }
};
class A4Present : public Grafcet {       // 呈現掃描結果 [A4]
  AlertOut& alert_; Lcd& lcd_; A43Draw a43;
  static void csv(const Row& w, const char* label) {                                         // [A41][R12]
    Serial.printf("%lu,%c,%d,%d,%d,%s,%d,%d,%d\n", millis(), w.mode, w.s.angle, w.s.mm, w.passEnd, label, w.t.center, w.t.range, w.gate);
  }
  void alert(const Row& w) {                                                                 // [A42][R13]
    if (w.passEnd && w.mode != 'd') alert_.set(w.t.range == 0 ? 1 : w.t.range <= ALERT_MM ? 3 : 2);
  }
  bool csvDone_ = false, alertDone_ = false;
public:
  A4Present(AlertOut& a, Lcd& l) : Grafcet(40, 40), alert_(a), lcd_(l), a43(l) {}
  bool done() const { return X(45); }
  void base(char mode) { lcd_.base(); if (mode != 'd') alert_.set(1); }
  void clock(bool start, const Row& w, const char* label) {
    go("T40-41+42+43", S(40), S(41) | S(42) | S(43), start && w.valid);
    go("T40-44", S(40), S(44), start && !w.valid);
    go("T41+42+43-45", S(41) | S(42) | S(43), S(45), csvDone_ && alertDone_ && a43.done());
    go("T44-45", S(44), S(45), done_);
    go("T45-40", S(45), S(40), !start);
    commit();
    if (R(41)) { csv(w, label); csvDone_ = true; }
    if (R(42)) { alert(w); alertDone_ = true; }
    if (R(44)) { base(w.mode); done_ = true; }
    if (R(45)) csvDone_ = alertDone_ = false;
    a43.clock(X(43), w, label);
  }
};
