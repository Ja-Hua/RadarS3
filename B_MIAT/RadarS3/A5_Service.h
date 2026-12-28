#pragma once
// A5 執行單項測試（GRAFCET G5）。定位與量測借用 A21、A22，由 A0 的互斥狀態保證不衝突
#include "Grafcet.h"
#include "A2_Acquire.h"
#include "DP_Alert.h"
#include "DP_Lcd.h"
#include "DP_Touch.h"
class A5Service : public Grafcet {
  AlertOut& alert_; Lcd& lcd_;
  uint32_t t0_ = 0;
  TouchCal cal_; int calStep_ = 0;
  static bool isAngle(char c) { return c == 'c' || c == 'l' || c == 'h' || c == '[' || c == ']'; }
  void cross() { static const int X_[3] = {24, 295, 24}, Y_[3] = {24, 24, 215}; lcd_.cross(X_[calStep_], Y_[calStep_]); }
  void calibrate(const TouchPad& p) {                                                        // [A5][R19]
    cal_.c[2 * calStep_] = p.x; cal_.c[2 * calStep_ + 1] = p.y;
    if (++calStep_ < 3) { cross(); return; }
    if (cal_.ok()) cal_.save();
    lcd_.base(); lcd_.text(4, 5, cal_.ok() ? "CAL OK" : "RETRY K", GOLD);
    done_ = true;
  }
public:
  A5Service(AlertOut& a, Lcd& l) : Grafcet(50, 50), alert_(a), lcd_(l) {}
  static int angleOf(char c) { return c == 'l' ? -30 : c == 'h' ? 30 : c == '[' ? -60 : c == ']' ? 60 : 0; }  // [A5][R04]
  bool done() const { return X(58); }
  bool wantMove() const { return X(51); }
  bool wantRange() const { return X(52); }
  static void help() { Serial.println("0 stop | i ToF | c center | l h +/-30 | [ ] +/-60 | t LCD | k calibrate | d demo | s scan | r track | g gate | b alarm"); }
  void clock(bool start, char code, const A22Range& r, bool tapEvt, TouchPad& pad) {
    uint32_t now = millis();
    bool other = !isAngle(code) && code != 'i' && code != 't' && code != 'k' && code != 'b';
    go("T50-51", S(50), S(51), start && isAngle(code));
    go("T50-52", S(50), S(52), start && code == 'i');
    go("T50-54", S(50), S(54), start && code == 't');
    go("T50-55", S(50), S(55), start && code == 'k');
    go("T50-56", S(50), S(56), start && code == 'b');
    go("T50-57", S(50), S(57), start && other);
    go("T51-50", S(51), S(50), !start);
    go("T52-53", S(52), S(53), r.done() && start);
    go("T52-50", S(52), S(50), !start);
    go("T53-52", S(53), S(52), now - t0_ >= 200 && start);
    go("T53-50", S(53), S(50), !start);
    go("T54-50", S(54), S(50), !start);
    go("T55-58", S(55), S(58), done_ && start);
    go("T55-50", S(55), S(50), !start);
    go("T56-58", S(56), S(58), now - t0_ >= 2400 && start);
    go("T56-50", S(56), S(50), !start);
    go("T57-58", S(57), S(58), done_);
    go("T58-50", S(58), S(50), !start);
    commit();
    if (R(51)) Serial.printf("command_deg=%d\n", angleOf(code));
    if (R(53)) { t0_ = now; Serial.printf("mm=%d\n", r.mm); }                                // [A5][R17]
    if (R(54)) { lcd_.open(); pad.begin(); lcd_.base(); lcd_.text(4, 5, "DISPLAY TEST", MINT); lcd_.testDot(); }
    if (R(55)) { lcd_.open(); pad.begin(); calStep_ = 0; cross(); }
    if (X(55) && tapEvt && !done_) calibrate(pad);
    if (R(56)) t0_ = now;
    if (X(56)) alert_.set(1 + min<uint32_t>(2, (now - t0_) / 800));                          // [A5][R18]
    if (R(57)) { help(); done_ = true; }
  }
};
