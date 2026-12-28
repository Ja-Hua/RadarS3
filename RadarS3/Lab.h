#pragma once
// User settings. Test with servo horn removed first.
constexpr int SERVO_PIN=18, PULSE_CENTER=1500, US_PER_DEG=10, SIGN=1;
constexpr int BASE_MS=35, MS_PER_DEG=3;
constexpr bool LEDS=false, BUZZ=false;
constexpr int GREEN_PIN=4, YELLOW_PIN=7, RED_PIN=15, BEEP_PIN=17;
constexpr int BEEP_ON=LOW; // active-low 3.3V module
constexpr int TFT_CS_PIN=10, TOUCH_CS_PIN=16;
constexpr char AUTO_BOOT='0'; // change to 'r' only after bench tests
Adafruit_ILI9341 lcd(TFT_CS_PIN,9,8);
XPT2046_Touchscreen panel(TOUCH_CS_PIN);
VL53L0X sensor;
Tracker tr;
Preferences prefs;
bool screen=false, sensorOK=false, pwm=false, pending=false, calibrated=false;
char mode='0';
int mapR[13]={};
int lastAngle=0, calN=-1, lastRay=999, lastDot=999, lastR=0, errors=0;
int coeff[6]={};
unsigned long due=0, lastKey=0, lastTap=0;
bool pressed=false;
constexpr uint16_t GRID=0x02a6, MINT=0x07f0, SKY=0x07ff, GOLD=0xffe0, REDC=0xf800;
void outputs(int level){
  if(LEDS){ digitalWrite(GREEN_PIN,level==1); digitalWrite(YELLOW_PIN,level==2); digitalWrite(RED_PIN,level==3); }
  if(BUZZ)digitalWrite(BEEP_PIN,level==3?BEEP_ON:!BEEP_ON);
}
void stopLab(){
  mode='0';pending=false;calN=-1;outputs(0);
  if(pwm){
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcDetach(SERVO_PIN);
#else
    ledcDetachPin(SERVO_PIN);
#endif
    pwm=false;
  }
  pinMode(SERVO_PIN,OUTPUT);digitalWrite(SERVO_PIN,LOW);
}
void moveTo(int a){
  if(!pwm){
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    if(!ledcAttach(SERVO_PIN,50,14)){Serial.println("PWM ERROR");stopLab();return;}
#else
    ledcSetup(0,50,14);ledcAttachPin(SERVO_PIN,0);
#endif
    pwm=true;
  }
  int us=constrain(PULSE_CENTER+SIGN*a*US_PER_DEG,900,2100);
  uint32_t duty=(us*16383UL+10000)/20000;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(SERVO_PIN,duty);
#else
  ledcWrite(0,duty);
#endif
  due=millis()+BASE_MS+abs(a-lastAngle)*MS_PER_DEG;
  lastAngle=a;
}
bool startSensor(){
  if(sensorOK)return true;
  Wire.beginTransmission(0x29);
  if(Wire.endTransmission()!=0){Serial.println("NO ACK 0x29: check 3V3 GND SDA5 SCL6");return false;}
  sensor.setTimeout(150);
  sensorOK=sensor.init();
  Serial.println(sensorOK?"0x29 OK":"INIT FAILED: power cycle");
  return sensorOK;
}
int measure(){
  int d=sensor.readRangeSingleMillimeters();
  if(sensor.timeoutOccurred()){++errors;return -1;}
  errors=0;
  return d>0 && d<8190?d:0;
}
void textAt(int x,int y,const char *s,uint16_t col,int size=2){
  lcd.setTextSize(size);lcd.setTextColor(col,0);lcd.setCursor(x,y);lcd.print(s);
}
void openLCD(){
  if(screen)return;
  SPI.begin(12,13,11,10);lcd.begin(16000000);lcd.setRotation(1);
  lcd.setTextWrap(false);lcd.fillScreen(0);panel.begin();panel.setRotation(1);screen=true;
}
int px(int a,int r){return 160+roundf(r*sinf(a*DEG_TO_RAD));}
int py(int a,int r){return 180-roundf(r*cosf(a*DEG_TO_RAD));}
void ray(int a,uint16_t c){lcd.drawLine(160,180,px(a,148),py(a,148),c);}
void grid(){
  for(int a=-60;a<=60;a+=30)ray(a,GRID);
  for(int r=37;r<=148;r+=37)for(int a=-60;a<60;a+=4)
    lcd.drawLine(px(a,r),py(a,r),px(a+4,r),py(a+4,r),GRID);
  lcd.fillCircle(160,180,3,0xffff);
}
void buttons(){
  lcd.fillRect(0,200,104,40,0x022c);lcd.fillRect(108,200,104,40,0x2985);
  lcd.fillRect(216,200,104,40,0x022c);
  textAt(28,212,"RUN",0xffff);textAt(136,212,"STOP",0xffff);textAt(222,212,"GATE cm",0xffff);
}
void base(){
  lcd.fillScreen(0);lastRay=lastDot=999;grid();buttons();
  textAt(4,34,"L",MINT);textAt(301,34,"R",MINT);
  textAt(4,184,"RINGS 25/50/75/100 cm",0xffff,1);
}
void drawScan(int a){
  if(lastRay!=999)ray(lastRay,0);
  if(lastDot!=999)lcd.fillCircle(px(lastDot,lastR),py(lastDot,lastR),5,0);
  grid();
  if(mode=='s')for(int i=0;i<13;i++)if(mapR[i])lcd.fillCircle(px(i*10-60,mapR[i]),py(i*10-60,mapR[i]),3,GOLD);
  ray(a,tr.phase==Tracker::SEARCH?MINT:SKY);lastRay=a;
  lastDot=999;
  char msg[28];
  if(tr.range){
    lastDot=tr.center;lastR=tr.range*148/1000;
    lcd.fillCircle(px(lastDot,lastR),py(lastDot,lastR),5,tr.range<=250?REDC:GOLD);
    snprintf(msg,sizeof(msg),"%-6s %+3d DEG %3d cm  ",tr.label(),tr.center,tr.range/10);
  }else snprintf(msg,sizeof(msg),"%-6s  --- DEG  -- cm  ",tr.label());
  textAt(4,5,msg,SKY);
  snprintf(msg,sizeof(msg),"GATE %d cm ",tr.gate/10);textAt(234,184,msg,GOLD,1);
}
void calMark(){
  lcd.fillScreen(0);textAt(58,108,"TAP + THEN RELEASE",SKY);
  int x=calN==1?295:24,y=calN==2?215:24;
  lcd.drawFastHLine(x-10,y,21,GOLD);lcd.drawFastVLine(x,y-10,21,GOLD);
}
long detCal(){return (coeff[2]-coeff[0])*(coeff[5]-coeff[1])-(coeff[4]-coeff[0])*(coeff[3]-coeff[1]);}
void cmd(char c){
  if(c=='\n'||c=='\r'||c==' ')return;
  if(c=='g'){
    tr.gate=tr.gate==800?600:tr.gate==600?400:800;
    Serial.printf("gate_mm=%d\n",tr.gate);
    if(mode=='r'||mode=='s'||mode=='d'){tr.reset();pending=false;outputs(1);base();drawScan(0);}
    else if(screen && calN<0){base();char buf[24];snprintf(buf,sizeof(buf),"GATE %d cm",tr.gate/10);textAt(4,5,buf,MINT);}
    return;
  }
  stopLab();errors=0;
  if(c=='0'){if(screen){base();textAt(4,5,"STOPPED",GOLD);}Serial.println("STOPPED");return;}
  if(c=='i'){if(startSensor()){mode=c;due=millis();}return;}
  if(c=='c'||c=='l'||c=='h'||c=='['||c==']'){
    int a=c=='l'?-30:c=='h'?30:c=='['?-60:c==']'?60:0;
    moveTo(a);Serial.printf("command_deg=%d\n",a);return;
  }
  if(c=='b'){mode=c;due=millis();return;}
  if(c=='t'||c=='k'||c=='r'||c=='d'||c=='s'){
    openLCD();
    if(c=='k'){calN=0;calibrated=false;calMark();return;}
    base();
    if(c=='t'){textAt(4,5,"DISPLAY TEST",MINT);lcd.fillCircle(160,106,5,GOLD);return;}
    if(c!='d'&&!startSensor()){textAt(4,5,"CHECK TOF",REDC);return;}
    memset(mapR,0,sizeof(mapR));tr.reset();mode=c;outputs(1);due=millis();
    Serial.println("ms,mode,angle_cmd_deg,raw_mm,pass_end,phase,center_deg,range_mm,gate_mm");
    return;
  }
  Serial.println("0 stop | i ToF | c center | l h +/-30 | [ ] +/-60 | t LCD | k calibrate | d demo | s scan | r track | g gate | b alarm");
}
void touchTick(){
  if(!screen || !panel.touched()){pressed=false;return;}
  if(pressed||millis()-lastTap<300)return;
  TS_Point p=panel.getPoint();if(p.z<200)return;
  pressed=true;lastTap=millis();
  if(calN>=0){
    coeff[2*calN]=p.x;coeff[2*calN+1]=p.y;
    if(++calN<3){calMark();return;}
    calN=-1;calibrated=abs(detCal())>1000000;
    if(calibrated)prefs.putBytes("xy",coeff,sizeof(coeff));
    base();textAt(4,5,calibrated?"CAL OK":"RETRY K",GOLD);return;
  }
  if(!calibrated)return;
  long u=p.x-coeff[0],v=p.y-coeff[1];float det=detCal();
  int x=24+271.0f*(u*(coeff[5]-coeff[1])-v*(coeff[4]-coeff[0]))/det;
  int y=24+191.0f*(v*(coeff[2]-coeff[0])-u*(coeff[3]-coeff[1]))/det;
  if(mode=='d' && x<106)return;
  if(y>=200 && y<245 && x>=0 && x<320)cmd(x<106?'r':x<214?'0':'g');
}
void labBegin(){
  Serial.begin(115200);
  pinMode(TFT_CS_PIN,OUTPUT);digitalWrite(TFT_CS_PIN,HIGH);
  pinMode(TOUCH_CS_PIN,OUTPUT);digitalWrite(TOUCH_CS_PIN,HIGH);
  if(LEDS){pinMode(GREEN_PIN,OUTPUT);pinMode(YELLOW_PIN,OUTPUT);pinMode(RED_PIN,OUTPUT);}
  if(BUZZ)pinMode(BEEP_PIN,OUTPUT);
  Wire.begin(5,6,100000);prefs.begin("radar",false);
  if(prefs.getBytesLength("xy")==sizeof(coeff)){prefs.getBytes("xy",coeff,sizeof(coeff));calibrated=abs(detCal())>1000000;}
  delay(350);Serial.println("RadarS3 READY 115200");cmd('?');if(AUTO_BOOT=='r')cmd('r');
}
void labTick(){
  if(Serial.available())cmd(Serial.read());
  if(millis()-lastKey>=25){lastKey=millis();touchTick();}
  if(mode=='0'){delay(1);return;}
  if(mode=='b'){unsigned long dt=millis()-due;if(dt>=2400)cmd('0');else outputs(1+dt/800);return;}
  if(mode=='i'){
    if((int32_t)(millis()-due)>=0){int d=measure();Serial.printf("mm=%d\n",d);due=millis()+200;}
    return;
  }
  if(!pending){
    if(mode=='d')due=millis()+60;
    else moveTo(tr.pos);
    pending=true;return;
  }
  if((int32_t)(millis()-due)<0)return;
  pending=false;
  int a=tr.pos;unsigned long now=millis();
  int target=roundf(25*sinf(now*0.00030f));
  int d=mode=='d'?((now%18000<14000 && abs(a-target)<=14)?420:1200):measure();
  if(errors>=3){sensorOK=false;cmd('0');textAt(4,5,"TOF TIMEOUT",REDC);Serial.println("3 TIMEOUTS");return;}
  bool endPass=tr.add(d);
  if(mode=='s' && endPass){tr.phase=Tracker::SEARCH;tr.center=tr.range=0;tr.plan(60);}
  Serial.printf("%lu,%c,%d,%d,%d,%s,%d,%d,%d\n",millis(),mode,a,d,endPass,tr.label(),tr.center,tr.range,tr.gate);
  if(endPass && mode!='d')outputs(tr.range>0 && tr.range<=250?3:tr.range?2:1);
  if(mode=='s'){
    int &r=mapR[(a+60)/10];
    if(r)lcd.fillCircle(px(a,r),py(a,r),3,0);
    r=d>=100 && d<=1000?d*148/1000:0;
  }
  drawScan(a);
  if(mode=='d')textAt(265,6,"SIM",GOLD);
}

