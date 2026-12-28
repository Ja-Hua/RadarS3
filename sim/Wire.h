#pragma once
#include "Arduino.h"
class TwoWire{ uint8_t addr=0,tx[64],rx[64]; int ntx=0,nrx=0,irx=0; uint32_t hz=100000; public:
  bool begin(int=0,int=0,uint32_t f=100000){hz=f?f:100000;return true;} void setClock(uint32_t f){hz=f;}
  void beginTransmission(uint8_t a){addr=a;ntx=0;} size_t write(uint8_t b){if(ntx<64)tx[ntx++]=b;return 1;}
  uint8_t endTransmission(bool=true); uint8_t requestFrom(uint8_t a,uint8_t n); int available(){return nrx-irx;} int read(){return irx<nrx?rx[irx++]:-1;} };
extern TwoWire Wire;
