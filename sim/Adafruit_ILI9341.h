#pragma once
#include "Adafruit_GFX.h"
#define ILI9341_TFTWIDTH 240
#define ILI9341_TFTHEIGHT 320
#define ILI9341_BLACK 0x0000
#define ILI9341_WHITE 0xFFFF
#define ILI9341_RED 0xF800
#define ILI9341_GREEN 0x07E0
#define ILI9341_BLUE 0x001F
#define ILI9341_CYAN 0x07FF
#define ILI9341_YELLOW 0xFFE0
#define ILI9341_ORANGE 0xFD20
#define ILI9341_DARKGREEN 0x03E0
#define ILI9341_DARKGREY 0x7BEF
#define ILI9341_LIGHTGREY 0xC618
#define ILI9341_NAVY 0x000F
class Adafruit_ILI9341:public Adafruit_GFX{ uint32_t hz=24000000; void put(int x,int y,int w,int h,uint16_t c); public:
  Adafruit_ILI9341(int,int,int=-1):Adafruit_GFX(240,320){} void begin(uint32_t f=0){if(f)hz=f;}
  void drawPixel(int16_t x,int16_t y,uint16_t c)override{put(x,y,1,1,c);} void writePixel(int16_t x,int16_t y,uint16_t c)override{put(x,y,1,1,c);}
  void fillRect(int16_t x,int16_t y,int16_t w,int16_t h,uint16_t c)override{put(x,y,w,h,c);} void writeFillRect(int16_t x,int16_t y,int16_t w,int16_t h,uint16_t c)override{put(x,y,w,h,c);}
  void drawFastVLine(int16_t x,int16_t y,int16_t h,uint16_t c)override{put(x,y,1,h,c);} void writeFastVLine(int16_t x,int16_t y,int16_t h,uint16_t c)override{put(x,y,1,h,c);}
  void drawFastHLine(int16_t x,int16_t y,int16_t w,uint16_t c)override{put(x,y,w,1,c);} void writeFastHLine(int16_t x,int16_t y,int16_t w,uint16_t c)override{put(x,y,w,1,c);}
  void fillScreen(uint16_t c)override{put(0,0,width(),height(),c);}
  uint16_t color565(uint8_t r,uint8_t g,uint8_t b){return ((r&0xF8)<<8)|((g&0xFC)<<3)|(b>>3);} };
