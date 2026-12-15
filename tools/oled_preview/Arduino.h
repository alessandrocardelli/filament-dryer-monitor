#pragma once
// Host-only compatibility for Ui.h and its headers. No GPIO, I2C, timers,
// Arduino runtime or heater control. All graphics use upstream U8g2.
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cmath>
#include <algorithm>
using std::min;
using std::max;
#ifndef PROGMEM
#define PROGMEM
#endif
inline uint8_t pgm_read_byte(const uint8_t *p) { return *p; }
