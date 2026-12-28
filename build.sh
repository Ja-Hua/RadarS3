#!/bin/bash
# 用法: build.sh <original|A_LLM|B_MIAT> <harness.cpp> <輸出檔> [額外旗標]
set -e; cd "$(dirname "$0")"; v=$1; h=$2; o=$3; shift 3
d=out/build_$(basename $v); rm -rf $d; mkdir -p $d; cp $v/RadarS3/* $d/
# 測試時開啟燈號與蜂鳴；unsigned long 換成 32 位元，與 ESP32 一致
sed -i -E 's/(LEDS *= *)false/\1true/; s/(BUZZ *= *)false/\1true/; s/unsigned long/uint32_t/g' $d/*
G=ext/Adafruit-GFX-Library/src
g++ -std=gnu++17 -O2 -w "$@" -DARDUINO=10819 -Isim -Iext/vl53l0x-arduino -I$G -I$d -include Arduino.h -o $o $h -x c++ $d/RadarS3.ino -x none sim/sim.cpp ext/vl53l0x-arduino/VL53L0X.cpp $G/Adafruit_GFX.cpp
