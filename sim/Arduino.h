// 桌機模擬用的 Arduino API（虛擬時鐘，單位微秒）
#pragma once
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <cmath>
#include <string>
#include <algorithm>
#include "pgmspace.h"
#ifndef ARDUINO
#define ARDUINO 10819
#endif
#ifndef ESP32
#define ESP32 1
#endif
#ifndef ESP_ARDUINO_VERSION_MAJOR
#define ESP_ARDUINO_VERSION_MAJOR 2
#endif
typedef bool boolean; typedef uint8_t byte;
#define HIGH 1
#define LOW 0
#define OUTPUT 3
#define INPUT 1
#define INPUT_PULLUP 5
#define DEG_TO_RAD 0.017453292519943295f
#define RAD_TO_DEG 57.29577951308232f
#define PI 3.14159265358979f
#define radians(d) ((d)*DEG_TO_RAD)
#define degrees(r) ((r)*RAD_TO_DEG)
#define F(x) (reinterpret_cast<const __FlashStringHelper*>(x))
#define IRAM_ATTR
class __FlashStringHelper;
template<class T,class L,class H> T constrain(T v,L lo,H hi){return v<(T)lo?(T)lo:v>(T)hi?(T)hi:v;}
using std::min; using std::max; using std::abs;
inline long map(long x,long a,long b,long c,long d){return (x-a)*(d-c)/(b-a)+c;}
uint32_t millis(); uint32_t micros(); void delay(uint32_t); void delayMicroseconds(uint32_t); void yield();
void pinMode(int,int); void digitalWrite(int,int); int digitalRead(int);
double ledcSetup(uint8_t ch,uint32_t f,uint8_t bits); void ledcAttachPin(uint8_t pin,uint8_t ch); void ledcDetachPin(uint8_t pin);
bool ledcAttach(uint8_t pin,uint32_t f,uint8_t bits); bool ledcDetach(uint8_t pin); bool ledcWrite(uint8_t chOrPin,uint32_t duty);
class String{ std::string s; public: String(const char*c=""):s(c){} String(int v):s(std::to_string(v)){}
  const char* c_str()const{return s.c_str();} size_t length()const{return s.size();}
  String operator+(const String&o)const{return String((s+o.s).c_str());} };
class Print{ public: virtual size_t write(uint8_t)=0; virtual ~Print(){}
  size_t write(const char*s){size_t n=0;while(*s)n+=write((uint8_t)*s++);return n;}
  size_t print(const char*s){return write(s);} size_t print(const String&s){return write(s.c_str());}
  size_t print(const __FlashStringHelper*s){return write((const char*)s);}
  size_t print(char c){return write((uint8_t)c);} 
  size_t print(int v){return write(std::to_string(v).c_str());} size_t print(unsigned v){return write(std::to_string(v).c_str());}
  size_t print(long v){return write(std::to_string(v).c_str());} size_t print(unsigned long v){return write(std::to_string(v).c_str());}
  size_t print(double v,int d=2){char b[40];snprintf(b,40,"%.*f",d,v);return write(b);}
  size_t println(){return write("\r\n");}
  template<class T> size_t println(const T&v){size_t n=print(v);return n+println();}
  size_t printf(const char*f,...){ std::string g; for(const char*p=f;*p;++p){ if(p[0]=='l'&&p[1]=='u'&&p>f&&(p[-1]=='%'||isdigit(p[-1])))continue; g+=*p; }
    char b[512]; va_list a; va_start(a,f); vsnprintf(b,512,g.c_str(),a); va_end(a); return write(b);} };
class HardwareSerial:public Print{ public: void begin(unsigned long){} int available(); int read(); int peek(); void flush(){} void setTimeout(int){}
  using Print::write; size_t write(uint8_t) override; operator bool()const{return true;} };
extern HardwareSerial Serial;
void setup(); void loop();
