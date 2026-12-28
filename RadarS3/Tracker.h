#pragma once
#include <stdint.h>
// Signed command bearing in degrees. Positive is screen right.
struct Tracker {
  enum Phase { SEARCH, LOCK, TRACK, LOST };
  Phase phase=SEARCH;
  int center=0, range=0, left=-60, right=60, step=10, dir=1, pos=-60;
  int gate=800, misses=0, count=0, lo=0, hi=0, nearest=9999;
  int best=9999, mid=0, mm=0;
  static int lim(int x){return x < -60 ? -60 : x>60 ? 60 : x;}
  const char* label() const {
    return phase==SEARCH?"SEARCH":phase==LOCK?"LOCK":phase==TRACK?"TRACK":"LOST";
  }
  void plan(int width){
    left=lim(center-width); right=lim(center+width);
    step=phase==SEARCH?10:5;
    pos=dir>0?left:right;
    count=0; nearest=best=9999;
  }
  void reset(){phase=SEARCH; dir=1; center=range=misses=0; plan(60);}
  void closeGroup(){
    if(count>=2){
      int c=(lo+hi)/2;
      int diff=c-center; if(diff<0)diff=-diff;
      int dr=nearest-range; if(dr<0)dr=-dr;
      int score=phase==SEARCH?nearest:diff*10+dr;
      if(score<best && (phase==SEARCH || phase==LOST || dr<=250)){
        mid=c; mm=nearest; best=score;
      }
    }
    count=0; nearest=9999;
  }
  // Return true on a completed pass. A missing sample breaks a cluster.
  bool add(int d){
    if(d>=100 && d<=gate){
      if(count && (d>nearest+150 || d<nearest-150))closeGroup();
      if(!count)lo=pos;
      hi=pos; ++count; if(d<nearest)nearest=d;
    }else closeGroup();
    if(pos!=(dir>0?right:left)){pos=lim(pos+dir*step);
      if(pos>right)pos=right;
      if(pos<left)pos=left;
      return false;
    }
    closeGroup(); dir=-dir;
    if(best<9999){
      center=lim(mid); range=mm; misses=0;
      phase=phase==SEARCH?LOCK:TRACK;
    }else if(phase!=SEARCH && ++misses<=2){phase=LOST; range=0;}
    else {phase=SEARCH; center=range=misses=0;}
    plan(phase==SEARCH?60:phase==TRACK?20:35);
    return true;
  }
};
