#pragma once
// A3 追蹤目標（GRAFCET G3、G31、G32、G33）
#include "Grafcet.h"
#include "Interfaces.h"
#include "Config.h"
class A31Cluster : public Grafcet {      // 分群有效讀值 [A31][R09]
  int count_ = 0, lo_ = 0, hi_ = 0, near_ = 0, best_ = 0;
  void add(const Sample& s) {
    if (!count_) { lo_ = s.angle; near_ = s.mm; }
    hi_ = s.angle; count_++; near_ = min(near_, s.mm);
  }
  void close(const Track& t) {
    if (count_ >= 2) {
      int c = (lo_ + hi_) / 2, dr = abs(near_ - t.range);
      int score = t.phase == SEARCH ? near_ : abs(c - t.center) * 10 + dr;
      bool match = t.phase == SEARCH || t.phase == LOST || dr <= MATCH_MM;
      if (match && (!out.found || score < best_)) { out = {true, c, near_}; best_ = score; }
    }
    count_ = 0;
  }
public:
  A31Cluster() : Grafcet(310, 310) {}
  Candidate out{false, 0, 0};
  void newPass() { count_ = 0; out = {false, 0, 0}; }
  bool done() const { return X(314); }
  void clock(bool start, const Sample& s, int gate, const Track& t, bool atEnd) {
    bool valid = s.mm >= VALID_MIN_MM && s.mm <= gate;
    bool split = count_ && abs(s.mm - near_) > SPLIT_MM;
    go("T310-312", S(310), S(312), start && valid && !split);
    go("T310-311", S(310), S(311), start && (!valid || split));
    go("T311-312", S(311), S(312), done_ && valid);
    go("T311-314", S(311), S(314), done_ && !valid);
    go("T312-313", S(312), S(313), done_ && atEnd);
    go("T312-314", S(312), S(314), done_ && !atEnd);
    go("T313-314", S(313), S(314), done_);
    go("T314-310", S(314), S(310), !start);
    commit();
    if (R(311) || R(313)) { close(t); done_ = true; }
    if (R(312)) { add(s); done_ = true; }
  }
};
class A32Phase : public Grafcet {        // 更新追蹤階段 [A32][R10]
  int misses_ = 0;
  bool prev_ = false;
public:
  A32Phase() : Grafcet(320, 321) {}
  Track out{SEARCH, 0, 0};
  static const char* label(Phase p) { static const char* n[] = {"SEARCH", "LOCK", "TRACK", "LOST"}; return n[p]; }
  void reset() { force(); misses_ = 0; out = {SEARCH, 0, 0}; }
  bool done() const { return prev_; }
  void clock(bool start, const Candidate& c, bool scanOnly) {
    bool pass = start && !prev_, found = c.found && !scanOnly;
    prev_ = start;
    go("T321-322", S(321), S(322), pass && found);
    go("T322-323", S(322), S(323), pass && found);
    go("T322-324", S(322), S(324), pass && !found);
    go("T323-324", S(323), S(324), pass && !found);
    go("T324-323", S(324), S(323), pass && found);
    go("T324-321", S(324), S(321), pass && !found && misses_ >= LOST_PASSES);
    commit();
    if (!pass) return;
    if (found) { out.center = c.angle; out.range = c.range; misses_ = 0; }
    else if (X(324)) { misses_++; out.range = 0; }
    else reset();
    out.phase = X(322) ? LOCK : X(323) ? TRACK : X(324) ? LOST : SEARCH;
  }
};
class A33Plan : public Grafcet {         // 規劃掃描視窗 [A33][R07][R08]
  void set(int center, int width, int step) {
    out.left = max(-ANGLE_MAX, center - width); out.right = min(ANGLE_MAX, center + width);
    out.step = step; out.pos = out.dir > 0 ? out.left : out.right; done_ = true;
  }
public:
  A33Plan() : Grafcet(330, 330) {}
  Window out{-60, 60, 10, -60, 1};
  bool done() const { return X(334); }
  bool atEnd() const { return out.pos == (out.dir > 0 ? out.right : out.left); }
  void advance() { out.pos = constrain(out.pos + out.dir * out.step, out.left, out.right); }
  void clock(bool start, const Track& t) {
    go("T330-331", S(330), S(331), start && t.phase == SEARCH);
    go("T330-332", S(330), S(332), start && t.phase == TRACK);
    go("T330-333", S(330), S(333), start && (t.phase == LOCK || t.phase == LOST));
    go("T331-334", S(331), S(334), done_);
    go("T332-334", S(332), S(334), done_);
    go("T333-334", S(333), S(334), done_);
    go("T334-330", S(334), S(330), !start);
    commit();
    if (R(331)) set(0, 60, 10);
    if (R(332)) set(t.center, 20, 5);
    if (R(333)) set(t.center, 35, 5);
  }
};
class A3Track : public Grafcet {         // 追蹤目標 [A3]
  A31Cluster a31; A32Phase a32; A33Plan a33;
public:
  A3Track() : Grafcet(30, 30) {}
  Row out{'r', {0, 0}, false, {SEARCH, 0, 0}, 800, false};
  bool done() const { return X(36); }
  int angle() const { return a33.out.pos; }
  const char* label() const { return A32Phase::label(out.t.phase); }
  void clock(bool start, bool resetReq, const Sample& s, int gate, char mode) {
    bool atEnd = a33.atEnd();
    go("T30-31", S(30), S(31), start && !resetReq);
    go("T30-35", S(30), S(35), start && resetReq);
    go("T31-32", S(31), S(32), a31.done() && !atEnd);
    go("T31-33", S(31), S(33), a31.done() && atEnd);
    go("T32-36", S(32), S(36), done_);
    go("T33-34", S(33), S(34), a32.done());
    go("T35-34", S(35), S(34), done_);
    go("T34-36", S(34), S(36), a33.done());
    go("T36-30", S(36), S(30), !start);
    commit();
    if (R(31)) out = {mode, s, false, a32.out, gate, true};
    if (R(32)) { a33.advance(); done_ = true; }
    if (R(33)) { a33.out.dir = -a33.out.dir; out.passEnd = true; }
    if (R(34)) { out.t = a32.out; a31.newPass(); }
    if (R(35)) { a32.reset(); a33.out.dir = 1; out = {mode, s, false, a32.out, gate, false}; done_ = true; }
    a31.clock(X(31), s, gate, a32.out, atEnd);
    a32.clock(X(33), a31.out, mode == 's');
    a33.clock(X(34), a32.out);
  }
};
