#pragma once
// A2 擷取掃描距離（GRAFCET G2、G21、G22）
#include "Grafcet.h"
#include "Interfaces.h"
#include "DP_Servo.h"
#include "DP_Tof.h"
class A21Locate : public Grafcet {       // 定位掃描角度 [A21][R05][R06]
  ServoPwm pwm_;
  int lo_ = 0, hi_ = 0;                  // 馬達可能所在的角度範圍；到位後兩者相等
  int target_ = 0;
  uint32_t due_ = 0;
public:
  A21Locate() : Grafcet(210, 210) {}
  bool done() const { return X(213); }
  void release() { pwm_.off(); }
  void clock(bool start, int angle) {
    bool settled = (int32_t)(millis() - due_) >= 0;
    go("T210-211", S(210), S(211), start);
    go("T211-212", S(211), S(212), done_);
    go("T212-213", S(212), S(213), settled && start);
    go("T212-210", S(212), S(210), !start);
    go("T213-210", S(213), S(210), !start);
    commit();
    if (R(211)) {
      angle = constrain(angle, -ANGLE_MAX, ANGLE_MAX);
      pwm_.write(angle);
      due_ = millis() + SETTLE_BASE_MS + SETTLE_MS_PER_DEG * max(abs(angle - lo_), abs(angle - hi_));
      target_ = angle; lo_ = min(lo_, angle); hi_ = max(hi_, angle); done_ = true;
    }
    if (R(213)) lo_ = hi_ = target_;     // 只有真的到位才更新已知位置
  }
};
class A22Range : public Grafcet {        // 量測距離 [A22][R14]
  uint32_t t0_ = 0, poll_ = 0;
  bool ready_ = false;
public:
  A22Range() : Grafcet(220, 220) {}
  TofDriver tof;
  int mm = 0, timeouts = 0;
  bool done() const { return X(225); }
  bool fault() const { return timeouts >= MAX_TIMEOUTS; }
  void clock(bool start) {
    uint32_t now = millis();
    bool timeout = now - t0_ > RANGE_TIMEOUT_MS;
    go("T220-221", S(220), S(221), start);
    go("T221-222", S(221), S(222), done_);
    go("T222-223", S(222), S(223), ready_ && start);
    go("T222-224", S(222), S(224), timeout && !ready_ && start);
    go("T222-226", S(222), S(226), !start);
    go("T223-225", S(223), S(225), done_);
    go("T224-225", S(224), S(225), done_);
    go("T225-220", S(225), S(220), !start);
    go("T226-220", S(226), S(220), ready_ || timeout);
    commit();
    if (R(221)) { tof.startSingle(); t0_ = poll_ = millis(); ready_ = false; done_ = true; }
    if ((X(222) || X(226)) && !ready_ && now != poll_) { poll_ = now; ready_ = tof.dataReady(); }
    if (R(223)) { mm = tof.readMm(); timeouts = 0; done_ = true; }
    if (R(224)) { mm = -1; timeouts++; done_ = true; }
  }
};
class A2Acquire : public Grafcet {       // 擷取掃描距離 [A2]
  uint32_t due_ = 0;
  static int simulate(int angle, uint32_t now) {                                            // [A23][R16]
    int target = roundf(25 * sinf(now * 0.0003f));
    return now % 18000 < 14000 && abs(angle - target) <= 14 ? 420 : 1200;
  }
public:
  A2Acquire() : Grafcet(20, 20) {}
  Sample out{0, 0};
  bool done() const { return X(24); }
  void clock(bool start, bool sim, int angle, bool located, const A22Range& r) {
    uint32_t now = millis();
    go("T20-21", S(20), S(21), start && !sim);
    go("T20-23", S(20), S(23), start && sim);
    go("T21-22", S(21), S(22), located && start);
    go("T21-20", S(21), S(20), !start);
    go("T22-24", S(22), S(24), r.done() && start);
    go("T22-20", S(22), S(20), !start);
    go("T23-24", S(23), S(24), (int32_t)(now - due_) >= 0 && start);
    go("T23-20", S(23), S(20), !start);
    go("T24-20", S(24), S(20), !start);
    commit();
    if (R(23)) due_ = now + 60;
    if (R(24)) out = {angle, sim ? simulate(angle, now) : r.mm};
  }
};
