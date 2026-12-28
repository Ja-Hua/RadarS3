#pragma once
#include "Config.h"

enum class Phase { SEARCH, LOCK, TRACK, LOST };

// 目標追蹤器：負責掃描角度規劃、分群與狀態轉移
class TargetTracker {
public:
  Phase phase = Phase::SEARCH;
  int center = 0;      // 目標角度
  int range = 0;       // 目標距離，0 表示沒有目標
  int gate = 800;      // 有效距離上限

  void reset() {
    phase = Phase::SEARCH;
    center = range = lostCount = 0;
    direction = 1;
    planSweep();
  }

  int angle() const { return currentAngle; }

  void nextGate() { gate = gate == 800 ? 600 : gate == 600 ? 400 : 800; }

  const char* phaseName() const {
    switch (phase) {
      case Phase::SEARCH: return "SEARCH";
      case Phase::LOCK:   return "LOCK";
      case Phase::TRACK:  return "TRACK";
      default:            return "LOST";
    }
  }

  // 加入一個量測點。回傳 true 表示這一趟掃描結束。
  bool addSample(int mm, bool scanOnly) {
    updateCluster(mm);
    int endAngle = direction > 0 ? rightLimit : leftLimit;
    if (currentAngle != endAngle) {
      currentAngle = constrain(currentAngle + direction * step, leftLimit, rightLimit);
      return false;
    }
    finishCluster();
    direction = -direction;
    if (scanOnly) {
      phase = Phase::SEARCH;
      center = range = lostCount = 0;
    } else {
      updatePhase();
    }
    planSweep();
    return true;
  }

private:
  int direction = 1, step = 10;
  int leftLimit = -ANGLE_LIMIT, rightLimit = ANGLE_LIMIT;
  int currentAngle = -ANGLE_LIMIT;
  int lostCount = 0;

  // 目前這一群
  int clusterCount = 0, clusterFirst = 0, clusterLast = 0, clusterMin = 0;
  // 本趟最佳候選
  bool hasBest = false;
  int bestScore = 0, bestCenter = 0, bestRange = 0;

  void updateCluster(int mm) {
    bool valid = mm >= MIN_RANGE_MM && mm <= gate;
    if (!valid) { finishCluster(); return; }
    if (clusterCount > 0 && abs(mm - clusterMin) > CLUSTER_GAP_MM) finishCluster();
    if (clusterCount == 0) { clusterFirst = currentAngle; clusterMin = mm; }
    clusterLast = currentAngle;
    clusterMin = min(clusterMin, mm);
    clusterCount++;
  }

  void finishCluster() {
    if (clusterCount >= 2) {
      int c = (clusterFirst + clusterLast) / 2;
      int rangeDiff = abs(clusterMin - range);
      bool accept = phase == Phase::SEARCH || phase == Phase::LOST || rangeDiff <= MATCH_RANGE_MM;
      int score = phase == Phase::SEARCH ? clusterMin : abs(c - center) * 10 + rangeDiff;
      if (accept && (!hasBest || score < bestScore)) {
        hasBest = true;
        bestScore = score;
        bestCenter = c;
        bestRange = clusterMin;
      }
    }
    clusterCount = 0;
  }

  void updatePhase() {
    if (hasBest) {
      center = bestCenter;
      range = bestRange;
      lostCount = 0;
      phase = phase == Phase::SEARCH ? Phase::LOCK : Phase::TRACK;
      return;
    }
    if (phase == Phase::SEARCH) { center = range = 0; return; }
    lostCount++;
    range = 0;
    if (lostCount > 2) {
      phase = Phase::SEARCH;
      center = 0;
      lostCount = 0;
    } else {
      phase = Phase::LOST;
    }
  }

  void planSweep() {
    int width = 60;
    step = 10;
    if (phase == Phase::TRACK) { width = 20; step = 5; }
    else if (phase != Phase::SEARCH) { width = 35; step = 5; }
    leftLimit = max(-ANGLE_LIMIT, center - width);
    rightLimit = min(ANGLE_LIMIT, center + width);
    currentAngle = direction > 0 ? leftLimit : rightLimit;
    clusterCount = 0;
    hasBest = false;
  }
};
