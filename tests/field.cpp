// 使用手冊第 13 節期末驗收表的模擬版（距離精度與誤報需要實機，不在這裡估）
#include "../sim/sim.h"
#include <sys/wait.h>
#include <unistd.h>
using namespace std;
struct R{double ms;int a,end;string ph;int c,r;};
static vector<R> rows(){vector<R> v;for(auto&l:S.log)if(l.e==SERIAL_LINE&&isdigit(l.s[0])&&count(l.s.begin(),l.s.end(),',')==8){vector<string> f;size_t p=0;for(int i=0;i<9;i++){size_t q=l.s.find(',',p);f.push_back(l.s.substr(p,q-p));p=q+1;}v.push_back({stod(f[0]),stoi(f[2]),stoi(f[4]),f[5],stoi(f[6]),stoi(f[7])});}return v;}
static double med(vector<double> v){sort(v.begin(),v.end());size_t n=v.size();return n?n%2?v[n/2]:(v[n/2-1]+v[n/2])/2:-1;}
int main(){
 for(int t:{-30,0,30}){if(!fork()){S.world=[=](double a,uint64_t,long){return fabs(a-t)<=14?400:1200;};setup();S.runTo(1000);S.send(1100,"r");S.runTo(30000);double mae=0,mx=0;int n=0;for(auto&r:rows())if(r.end&&r.ph=="TRACK"&&n<10){double e=fabs(r.c-t);mae+=e;mx=max(mx,e);n++;}printf("角度 %+d: n=%d MAE=%.1f max=%.1f\n",t,n,mae/n,mx);fflush(stdout);_exit(0);}wait(0);}
 for(char m:{'s','r'}){if(!fork()){S.world=[](double a,uint64_t,long){return fabs(a)<=14?400:1200;};setup();S.runTo(1000);char s[2]={m,0};S.send(1100,s);S.runTo(31100);vector<double> d;double last=-1;int pts=0;vector<double> pp;for(auto&r:rows()){pts++;if(r.end){if(last>0){d.push_back((r.ms-last)/1000);pp.push_back(pts);}last=r.ms;pts=0;}}double q=med(d);printf("更新率 %c: 每趟 %.0f 點 中位 %.3f s %.2f Hz n=%zu\n",m,med(pp),q,1/q,d.size());fflush(stdout);_exit(0);}wait(0);}
 {S.world=[](double a,uint64_t t,long){double x=t/1e6-10;bool gone=x>=0&&fmod(x,12)<3;return !gone&&fabs(a)<=14?400:1200;};setup();S.runTo(1000);S.send(1100,"r");S.runTo(70000);vector<double> d;double lost=-1;string prev;for(auto&r:rows())if(r.end){if(r.ph=="LOST"&&prev!="LOST"&&lost<0)lost=r.ms;if(r.ph=="TRACK"&&lost>0){d.push_back((r.ms-lost)/1000);lost=-1;}prev=r.ph;}printf("遮擋 3 s x5: n=%zu 中位 %.2f s 最長 %.2f s\n",d.size(),med(d),*max_element(d.begin(),d.end()));}
}
