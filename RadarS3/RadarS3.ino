// RadarS3 | ESP32-S3 Dev Module, UART 115200
// Install Pololu VL53L0X, Adafruit ILI9341 + GFX + BusIO, XPT2046_Touchscreen.
#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <VL53L0X.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <XPT2046_Touchscreen.h>
#include <Preferences.h>
#include "Tracker.h"
#include "Lab.h"
void setup(){ labBegin(); }
void loop(){ labTick(); }
