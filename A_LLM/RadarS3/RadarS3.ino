// RadarS3 重新設計版（純 LLM 生成）
#include "Config.h"
#include "TargetTracker.h"
#include "Hardware.h"
#include "Screen.h"

enum class Mode { IDLE, HOLD, RANGE_TEST, ALARM_TEST, CALIBRATE, SCAN, TRACK, DEMO };

ServoDriver servo;
RangeSensor sensor;
AlertOutput alertOut;
TargetTracker tracker;
Screen screen;
TouchCalibration calib;

Mode mode = Mode::IDLE;
bool waitingSample = false;
unsigned long sampleAt = 0, modeStart = 0, nextRangeAt = 0;
unsigned long lastTouchPoll = 0, lastTapAt = 0;
bool touchDown = false;
int calibStep = 0;
const int CAL_X[3] = {24, 295, 24}, CAL_Y[3] = {24, 24, 215};

void printHelp() {
  Serial.println("0 stop | i range | c center | l h -/+30 | [ ] -/+60 | t LCD | k calibrate | d demo | s scan | r track | g gate | b alarm");
}

char modeChar() { return mode == Mode::SCAN ? 's' : mode == Mode::DEMO ? 'd' : 'r'; }
bool isSweeping() { return mode == Mode::SCAN || mode == Mode::TRACK || mode == Mode::DEMO; }

void stopAll() {
  mode = Mode::IDLE;
  waitingSample = false;
  servo.detach();
  alertOut.set(AlertOutput::OFF);
}

void startSweep(Mode m) {
  screen.open();
  screen.drawBase();
  if (m != Mode::DEMO && !sensor.begin()) {
    screen.message("CHECK SENSOR", C_RED);
    return;
  }
  sensor.timeouts = 0;
  tracker.reset();
  mode = m;
  waitingSample = false;
  if (m != Mode::DEMO) alertOut.set(AlertOutput::GREEN);
  Serial.println("ms,mode,angle_cmd_deg,raw_mm,pass_end,phase,center_deg,range_mm,gate_mm");
}

void changeGate() {
  tracker.nextGate();
  Serial.printf("gate_mm=%d\n", tracker.gate);
  if (isSweeping()) {
    tracker.reset();
    waitingSample = false;
    if (mode != Mode::DEMO) alertOut.set(AlertOutput::GREEN);
    screen.drawBase();
  } else if (screen.isOpen() && mode != Mode::CALIBRATE) {
    char text[16];
    snprintf(text, sizeof(text), "GATE %d cm", tracker.gate / 10);
    screen.message(text, C_GREEN);
  }
}

void hold(int angle) {
  servo.moveTo(angle);
  mode = Mode::HOLD;
  Serial.printf("command_deg=%d\n", angle);
}

void handleCommand(char c) {
  if (c == '\n' || c == '\r' || c == ' ') return;
  if (c == 'g') { changeGate(); return; }
  stopAll();
  switch (c) {
    case '0':
      if (screen.isOpen()) { screen.drawBase(); screen.message("STOPPED", C_YELLOW); }
      Serial.println("STOPPED");
      break;
    case 'c': hold(0); break;
    case 'l': hold(-30); break;
    case 'h': hold(30); break;
    case '[': hold(-60); break;
    case ']': hold(60); break;
    case 'i':
      if (sensor.begin()) { mode = Mode::RANGE_TEST; nextRangeAt = millis(); }
      break;
    case 'b': mode = Mode::ALARM_TEST; modeStart = millis(); break;
    case 't':
      screen.open();
      screen.drawBase();
      screen.message("DISPLAY TEST", C_GREEN);
      screen.testDot();
      break;
    case 'k':
      screen.open();
      calib.valid = false;
      calibStep = 0;
      mode = Mode::CALIBRATE;
      screen.drawCross(CAL_X[0], CAL_Y[0]);
      break;
    case 's': startSweep(Mode::SCAN); break;
    case 'r': startSweep(Mode::TRACK); break;
    case 'd': startSweep(Mode::DEMO); break;
    default: printHelp();
  }
}

void handleTouch() {
  if (millis() - lastTouchPoll < 25) return;
  lastTouchPoll = millis();
  int rx, ry;
  if (!screen.rawTouch(rx, ry)) { touchDown = false; return; }
  if (touchDown || millis() - lastTapAt < 300) return;
  touchDown = true;
  lastTapAt = millis();
  if (mode == Mode::CALIBRATE) {
    calib.setPoint(calibStep++, rx, ry);
    if (calibStep < 3) { screen.drawCross(CAL_X[calibStep], CAL_Y[calibStep]); return; }
    bool ok = calib.finish();
    mode = Mode::IDLE;
    screen.drawBase();
    screen.message(ok ? "CALIBRATION OK" : "RETRY: SEND K", C_YELLOW);
    return;
  }
  if (!calib.valid) return;
  int x, y;
  calib.toScreen(rx, ry, x, y);
  if (y < 200 || y > 245 || x < 0 || x >= 320) return;
  handleCommand(x < 107 ? 'r' : x < 214 ? '0' : 'g');
}

int demoDistance(int angle) {
  unsigned long t = millis();
  int target = roundf(25 * sinf(t * 0.0003f));
  bool visible = t % 18000 < 14000;
  return visible && abs(angle - target) <= 14 ? 420 : 1200;
}

void updateAlert() {
  if (tracker.range == 0) alertOut.set(AlertOutput::GREEN);
  else if (tracker.range <= ALERT_MM) alertOut.set(AlertOutput::RED);
  else alertOut.set(AlertOutput::YELLOW);
}

void sweepTick() {
  int angle = tracker.angle();
  if (!waitingSample) {
    if (mode == Mode::DEMO) sampleAt = millis() + 60;
    else servo.moveTo(angle);
    waitingSample = true;
    return;
  }
  bool ready = mode == Mode::DEMO ? (int32_t)(millis() - sampleAt) >= 0 : servo.ready();
  if (!ready) return;
  waitingSample = false;

  int mm = mode == Mode::DEMO ? demoDistance(angle) : sensor.read();
  bool passEnd = tracker.addSample(mm, mode == Mode::SCAN);
  Serial.printf("%lu,%c,%d,%d,%d,%s,%d,%d,%d\n", millis(), modeChar(), angle, mm, passEnd,
                tracker.phaseName(), tracker.center, tracker.range, tracker.gate);
  if (sensor.timeouts >= MAX_TIMEOUTS) {
    sensor.invalidate();
    stopAll();
    screen.message("SENSOR TIMEOUT", C_RED);
    Serial.println("SENSOR TIMEOUT: stopped after 3 failures");
    return;
  }
  if (passEnd && mode != Mode::DEMO) updateAlert();
  screen.update(angle, mm, tracker, modeChar());
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_TFT_CS, OUTPUT);
  digitalWrite(PIN_TFT_CS, HIGH);
  pinMode(PIN_TOUCH_CS, OUTPUT);
  digitalWrite(PIN_TOUCH_CS, HIGH);
  alertOut.begin();
  Wire.begin(PIN_SDA, PIN_SCL, 100000);
  calib.load();
  delay(300);
  Serial.println("RadarS3 READY");
  printHelp();
  if (AUTO_BOOT != '0') handleCommand(AUTO_BOOT);
}

void loop() {
  if (Serial.available()) handleCommand(Serial.read());
  handleTouch();
  if (isSweeping()) sweepTick();
  else if (mode == Mode::RANGE_TEST) {
    if ((int32_t)(millis() - nextRangeAt) >= 0) {
      Serial.printf("mm=%d\n", sensor.read());
      nextRangeAt = millis() + 200;
    }
  } else if (mode == Mode::ALARM_TEST) {
    unsigned long dt = millis() - modeStart;
    if (dt >= 2400) stopAll();
    else alertOut.set((AlertOutput::Level)(1 + dt / 800));
  } else delay(1);
}
