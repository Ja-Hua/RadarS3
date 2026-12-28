#pragma once
#include "Arduino.h"
struct TS_Point{int16_t x=0,y=0,z=0; TS_Point(){} TS_Point(int16_t a,int16_t b,int16_t c):x(a),y(b),z(c){}};
class XPT2046_Touchscreen{ public: XPT2046_Touchscreen(uint8_t,uint8_t=255){} bool begin(){return true;} void setRotation(uint8_t){} bool touched(); TS_Point getPoint(); };
