#pragma once
// GRAFCET 執行核心：每次 loop() 為一拍。先用舊狀態判斷全部轉移，再同時更新，最後執行 Action。
#include <Arduino.h>
#ifdef GTRACE
void gTrace(const char* id);
#else
inline void gTrace(const char*) {}
#endif
class Grafcet {
public:
  Grafcet(int base, int init) : base_(base), init_(init), x_(S(init)) {}
  bool X(int n) const { return x_ & S(n); }            // 狀態 n 是否 active（Token 位置）
protected:
  uint16_t S(int n) const { return 1u << (n - base_); }
  bool R(int n) const { return rise_ & S(n); }         // 狀態 n 是否這一拍剛啟動
  void go(const char* id, uint16_t from, uint16_t to, bool cond) {
    if (!cond || (x_ & from) != from || (off_ & from)) return;
    gTrace(id);
    off_ |= from; on_ |= to;
  }
  void commit() {
    x_ = (x_ & ~off_) | on_;
    rise_ = on_;
    if (on_) done_ = false;
    off_ = on_ = 0;
  }
  void force() { x_ = S(init_); rise_ = off_ = on_ = 0; done_ = false; } // 強制回初始狀態
  bool done_ = false;                                  // 目前狀態的 Action 完成旗標
private:
  int base_, init_;
  uint16_t x_, rise_ = 0, off_ = 0, on_ = 0;
};
