#include <cassert>
#include <cstdio>
#include <cstdlib>
#include "RadarS3/Tracker.h"
Tracker t;
void sweep(int a,int d,int state,int width=14){
  int n=0;do {
    assert(t.pos>=-60 && t.pos<=60);++n;assert(n<=25);
  }while(!t.add(abs(t.pos-a)<=width?d:1200));
  printf("%s %d %d %d\n",t.label(),t.center,t.range,n);
  assert(t.phase==state);
}
int main(){
  t.reset();
  sweep(0,1200,0);sweep(0,400,0,1);sweep(0,400,1);
  sweep(5,400,2);assert(t.center==5);sweep(10,400,2);assert(t.center==10);
  sweep(10,-1,3);sweep(10,430,2);sweep(0,0,3);sweep(0,0,3);sweep(0,0,0);
  sweep(-50,500,1);sweep(-50,500,2);
  for(int i=0;i<100000;i++){
    if(i%719==0)t.reset();
    t.add(rand()%1600-2);
    assert(abs(t.pos)<=60 && abs(t.center)<=60 && t.range<=t.gate);
  }
  puts("PASS");
}
