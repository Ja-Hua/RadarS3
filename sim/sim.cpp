#include "sim.h"
#include "Wire.h"
#include "SPI.h"
#include "Adafruit_ILI9341.h"
#include "XPT2046_Touchscreen.h"
Sim S; HardwareSerial Serial; TwoWire Wire; SPIClass SPI;
uint32_t millis(){S.adv(1);return (uint32_t)((S.t+S.t0)/1000);} uint32_t micros(){S.adv(1);return (uint32_t)(S.t+S.t0);}
void delay(uint32_t ms){S.adv((uint64_t)ms*1000);} void delayMicroseconds(uint32_t u){S.adv(u);} void yield(){}
void pinMode(int,int){} int digitalRead(int p){return S.gpio[p];}
void digitalWrite(int p,int v){v=!!v; if(S.gpio[p]!=v){S.gpio[p]=v;S.add(GPIO_CHG,p,v);}}
// ---- 序列埠（115200，128 byte FIFO）
size_t HardwareSerial::write(uint8_t c){ const double B=86.8; if(S.txFree<S.t)S.txFree=S.t; S.txFree+=(uint64_t)B; if(S.txFree-S.t>128*B)S.t=S.txFree-(uint64_t)(128*B);
  if(c=='\n'){S.add(SERIAL_LINE,0,0,S.line);S.line.clear();}else if(c!='\r')S.line+=(char)c; return 1;}
int HardwareSerial::available(){int n=0;for(size_t i=S.irx;i<S.rx.size()&&S.rx[i].first<=S.t;++i)++n;return n;}
int HardwareSerial::read(){return available()?(uint8_t)S.rx[S.irx++].second:-1;} int HardwareSerial::peek(){return available()?(uint8_t)S.rx[S.irx].second:-1;}
// ---- 伺服 PWM（SG90 約 0.1 s/60°）
double Sim::servo(){ double dt=(t-tServo)/1000.0, step=dt/1.67; tServo=t; if(pwm){ if(actDeg<cmdDeg)actDeg=std::min(cmdDeg,actDeg+step); else actDeg=std::max(cmdDeg,actDeg-step);} return actDeg; }
static void duty(uint32_t d){ if(!S.pwm)return; S.servo(); S.pulse=(int)lround(d*20000.0/16383); S.cmdDeg=(S.pulse-1500)/10.0; S.add(PWM_US,S.pulse); }
static void on(){ if(!S.pwm){S.servo();S.pwm=true;S.add(PWM_ON);} } static void off(){ if(S.pwm){S.servo();S.pwm=false;S.add(PWM_OFF);} }
double ledcSetup(uint8_t,uint32_t f,uint8_t){return f;} void ledcAttachPin(uint8_t,uint8_t){on();} void ledcDetachPin(uint8_t){off();}
bool ledcAttach(uint8_t,uint32_t,uint8_t){on();return true;} bool ledcDetach(uint8_t){off();return true;} bool ledcWrite(uint8_t,uint32_t d){duty(d);return true;}
// ---- VL53L0X 暫存器模型（分頁由 0xFF 選擇）
static uint8_t R[256][256]; static uint8_t page=0; static uint64_t doneAt=0; static bool busy=false,ready=false; static int range=0; static bool inited=false; static uint8_t ptr=0;
static void devInit(){ if(inited)return; inited=true; R[0][0xC0]=0xEE; R[1][0x91]=0x3C; R[7][0x92]=0x85; for(int i=0xB0;i<0xB6;i++)R[0][i]=0xFF; R[0][0x50]=6;R[0][0x70]=4;R[0][0xF8]=1; }
static void poll(){ if(busy&&!S.hang&&S.t>=doneAt){busy=false;ready=true;R[0][30]=range>>8;R[0][31]=range&255;} }
static void wr(uint8_t r,uint8_t v){ if(r==0xFF){page=v;return;}
  if(page==0&&r==0x00){ if(v&1){ bool cal=v!=1||(R[0][1]!=0xE8); if(cal||R[1][0x91]==0x3C){ busy=true;ready=false;doneAt=S.t+S.rangeUs;
        if(!cal){ if(S.onRange)S.onRange(S.nRange); S.add(RANGE_START,(int)lround(S.cmdDeg)); uint64_t keep=S.t; S.t+=S.rangeUs/2; double a=S.servo(); range=S.world(a,S.t,S.nRange++); S.t=keep; S.tServo=keep+S.rangeUs/2; } } } return; }
  if(page==0&&r==0x0B){ready=false;return;} R[page][r]=v; }
static uint8_t rd(uint8_t r){ poll(); if(page==0&&r==0x00)return 0; if(page==0&&r==0x13)return ready?0x44:0x40; if(page==7&&r==0x83)return 0x10; return R[page][r]; }
uint8_t TwoWire::endTransmission(bool){ devInit(); S.adv((uint64_t)((1+ntx)*9e6/hz+20)); if(addr!=0x29||!S.ack)return 2; if(ntx){ptr=tx[0];for(int i=1;i<ntx;i++)wr(ptr++,tx[i]);} return 0; }
uint8_t TwoWire::requestFrom(uint8_t a,uint8_t n){ devInit(); irx=nrx=0; S.adv((uint64_t)((1+n)*9e6/hz+20)); if(a!=0x29||!S.ack)return 0; for(int i=0;i<n;i++)rx[nrx++]=rd(ptr++); return n; }
// ---- TFT：每次設定視窗 11 byte，加上像素資料
void Adafruit_ILI9341::put(int x,int y,int w,int h,uint16_t c){ if(w<0){x+=w+1;w=-w;} if(h<0){y+=h+1;h=-h;} int x1=std::min(x+w,320),y1=std::min(y+h,240); x=std::max(x,0);y=std::max(y,0); if(x>=x1||y>=y1)return;
  static double frac=0; frac+=(11+2.0*(x1-x)*(y1-y))*8e6/hz; uint64_t u=(uint64_t)frac; frac-=u; S.adv(u);
  for(int j=y;j<y1;j++)for(int i=x;i<x1;i++)S.fb[j][i]=c; }
static const Touch* cur(){ for(auto&k:S.touches)if(S.t>=k.t0&&S.t<k.t1)return &k; return nullptr; }
bool XPT2046_Touchscreen::touched(){S.adv(40);return cur()!=nullptr;}
TS_Point XPT2046_Touchscreen::getPoint(){S.adv(40);auto k=cur(); return k?TS_Point(300+11*k->x,3700-13*k->y,1200):TS_Point(0,0,0);}
void Sim::runTo(double ms){ uint64_t e=(uint64_t)(ms*1000); while(t<e){uint64_t a=t; loop(); adv((uint64_t)loopCost); maxLoop=std::max(maxLoop,t-a);} }
void Sim::savePPM(const char*f){FILE*o=fopen(f,"wb");fprintf(o,"P6\n320 240\n255\n");for(auto&r:fb)for(uint16_t c:r){fputc((c>>11)*255/31,o);fputc(((c>>5)&63)*255/63,o);fputc((c&31)*255/31,o);}fclose(o);}
