// 模擬世界：VL53L0X 暫存器模型、SG90 角度模型、TFT 畫面、序列埠與 GPIO 紀錄
#pragma once
#include "Arduino.h"
#include <vector>
#include <functional>
enum Ev{ SERIAL_LINE, PWM_ON, PWM_OFF, PWM_US, RANGE_START, GPIO_CHG };
struct Log{ uint64_t t; Ev e; int a,b; std::string s; };
struct Touch{ uint64_t t0,t1; int x,y; };
struct Sim{
  uint64_t t=0, t0=0;               // 虛擬時間 us；t0 = 起始偏移（測 millis 溢位用）
  double loopCost=10;               // 每次 loop() 固定成本 us（假設值）
  bool ack=true, hang=false;        // I2C 有無回應、量測是否卡住
  uint32_t rangeUs=33000;           // 單次量測時間
  std::function<int(double ang,uint64_t us,long n)> world=[](double,uint64_t,long){return 1200;};
  std::function<void(long n)> onRange;     // 第 n 次量測開始時的掛勾
  long nRange=0;
  std::vector<Log> log; std::string line;
  std::vector<std::pair<uint64_t,char>> rx; size_t irx=0;
  std::vector<Touch> touches;
  bool pwm=false; double cmdDeg=0, actDeg=0; int pulse=0; uint64_t tServo=0;
  int gpio[64]={0}; uint16_t fb[240][320]={{0}}; uint64_t txFree=0;
  uint64_t maxLoop=0;
  void add(Ev e,int a=0,int b=0,const std::string&s=""){log.push_back({t,e,a,b,s});}
  void adv(uint64_t us){t+=us;}
  void send(double ms,const char*s){for(;*s;++s)rx.push_back({(uint64_t)(ms*1000),*s});}
  double servo();                   // 目前實際角度
  void runTo(double ms);            // 執行 loop() 直到指定時間
  void savePPM(const char*f);
};
extern Sim S;
