// 使用手冊對照測試：校正參數、開機自動啟動、畫面方向標示、測試黃點、待機時 GATE 顯示
#include "../sim/sim.h"
#include <sys/wait.h>
#include <unistd.h>
static int lit(int x0,int y0,int x1,int y1){int n=0;for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++)n+=S.fb[y][x]!=0;return n;}
static bool rows(){for(auto&l:S.log)if(l.e==SERIAL_LINE&&l.s.find(",r,")!=std::string::npos)return true;return false;}
int main(int c,char**v){std::string m=v[1];bool ok=true;
 if(m=="cal"){setup();S.runTo(1000);const char*k="chl[]";int e[5]={1520,1280,1760,2000,1040};for(int i=0;i<5;i++){char s[2]={k[i],0};S.send(1100+i*1000,s);S.runTo(1900+i*1000);ok&=abs(S.pulse-e[i])<=2;}}
 if(m=="boot"){S.world=[](double a,uint64_t,long){return fabs(a)<=14?400:1200;};setup();S.runTo(6000);ok&=S.pwm&&rows();}
 if(m=="screen"){setup();S.runTo(1000);S.send(1100,"t");S.runTo(2000);bool lr=lit(4,34,14,48)>15&&lit(301,34,311,48)>15,dot=S.fb[106][160]==0xFFE0;
   uint16_t a[24][320];memcpy(a,S.fb,sizeof(a));S.send(2100,"g");S.runTo(3000);int d=0;for(int y=0;y<24;y++)for(int x=0;x<320;x++)d+=a[y][x]!=S.fb[y][x];bool g=d>50&&lit(0,0,320,24)>100;printf("L/R %s  測試黃點 %s  待機 GATE 顯示 %s\n",lr?"PASS":"FAIL",dot?"PASS":"FAIL",g?"PASS":"FAIL");ok=lr&&dot&&g;}
 if(m!="screen")printf("%s %s\n",m.c_str(),ok?"PASS":"FAIL");return !ok;}
