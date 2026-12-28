#include "../sim/sim.h"
#include <sys/wait.h>
#include <unistd.h>
#include <regex>
using namespace std;
static uint32_t H(uint32_t x){x^=x>>16;x*=0x45d9f3b;x^=x>>16;x*=0x45d9f3b;return x^(x>>16);}
static double pct(vector<double> v,double p){sort(v.begin(),v.end());return v[min(v.size()-1,(size_t)(p*v.size()))];}
static auto T0=[](double a,uint64_t,long){return fabs(a)<=14?400:1200;};
static void equiv(){ // 200 個情境，情境由量測序號決定，與執行速度無關
  for(int k=0;k<200;k++){ if(fork()){wait(0);continue;} uint32_t s=H(k*7919+13); int nt=s%4; struct Q{int a,w,d,n0,n1;} q[3]; for(int i=0;i<nt;i++){uint32_t h=H(s+i*31+1);q[i]={(int)(h%121)-60,3+(int)(h/121%22),120+(int)(h/3000%980),(int)(H(h)%120),0};q[i].n1=q[i].n0+20+H(h+5)%250;}
    S.world=[=](double a,uint64_t,long n){uint32_t h=H(s^(n*2654435761u));if(h%37==0)return 8190;int d=1200;for(int i=0;i<nt;i++)if(n>=q[i].n0&&n<q[i].n1&&abs((int)lround(a)-q[i].a)<=q[i].w)d=min(d,q[i].d);return d==1200?d:d+(int)(h%41)-20;};
    setup();S.runTo(1000);for(uint32_t i=0;i<H(s+99)%3;i++)S.send(1050+i*20,"g");S.send(1200,H(s+7)%4==0?"s":"r");S.runTo(35000);
    static const regex re("^\\d+,([srd],.*)$");smatch m;int n=0;printf("#%d\n",k);for(auto&l:S.log)if(l.e==SERIAL_LINE&&regex_match(l.s,m,re)&&n++<220)printf("%s\n",m[1].str().c_str());fflush(stdout);_exit(0);} }
static void latency(bool hang){ S.world=T0;setup();S.runTo(1000);srand(3);vector<double> v; for(int i=0;i<300;i++){ double t=S.t/1000.0+50; S.hang=false;S.onRange=nullptr;S.send(t,"r"); double e=t+3000+(rand()%6000000)/1000.0; 
    double sent=e; size_t n0=S.log.size();
    if(hang){ static uint64_t at;at=0;S.runTo(e);S.onRange=[](long){if(!at){S.hang=true;at=S.t;}}; while(!at)S.runTo(S.t/1000.0+0.01); sent=at/1000.0+(rand()%140000)/1000.0; }
    S.send(sent,"0"); S.runTo(max(sent,S.t/1000.0)+800); for(size_t j=n0;j<S.log.size();j++)if(S.log[j].e==PWM_OFF&&S.log[j].t/1000.0>=sent-0.01){v.push_back(S.log[j].t/1000.0-sent);break;} }
  printf("stop_%s n=%zu median=%.1f p95=%.1f max=%.1f\n",hang?"hang":"normal",v.size(),pct(v,.5),pct(v,.95),pct(v,1)); }
static void passes(){ S.world=T0;setup();S.runTo(1000);S.send(1050,"r");S.runTo(4000);S.maxLoop=0;S.runTo(64000);printf("max_loop=%.1f\n",S.maxLoop/1000.0);
  auto med=[](int need){vector<double> v;double last=-1;int n=0;for(auto&l:S.log)if(l.e==SERIAL_LINE&&isdigit(l.s[0])&&l.s.find(',')!=string::npos){n++;size_t p=0;for(int i=0;i<4;i++)p=l.s.find(',',p)+1;if(l.s[p]=='1'){if(last>0&&n==need)v.push_back(l.t/1000.0-last);last=l.t/1000.0;n=0;}}return pct(v,.5);};
  printf("track_pass=%.0f\n",med(9)); S.log.clear();S.world=[](double,uint64_t,long){return 1200;};S.runTo(130000);printf("search_pass=%.0f\n",med(13)); }
static void angle(){ // 事後補充：量測開始時，馬達實際角度與命令角的差
  srand(7);S.world=T0;setup();S.runTo(1000);static double worst=0;static int bad=0,tot=0;S.onRange=[](long){if(!S.pwm)return;double e=fabs(S.servo()-S.cmdDeg);tot++;if(e>1)bad++;worst=max(worst,e);};const char*K="0clh[]srsrsrg";double t=1100;while(t<1200000){char s[2]={K[rand()%13],0};S.send(t,s);t+=rand()%1500;}S.runTo(1201000);printf("angle_err n=%d bad=%d worst=%.1f\n",tot,bad,worst); }
static void shot(const char*f){ S.world=[](double a,uint64_t,long){return fabs(a-20)<=14?600:1200;};setup();S.runTo(1000);S.send(1050,"r");S.runTo(9000);S.savePPM(f); }
int main(int c,char**v){string m=v[1];if(m=="equiv")equiv();if(m=="lat"){latency(false);}if(m=="hang")latency(true);if(m=="pass")passes();if(m=="angle")angle();if(m=="shot")shot(v[2]);}
