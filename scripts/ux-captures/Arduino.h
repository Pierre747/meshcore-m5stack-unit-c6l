#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#define PROGMEM
#define pgm_read_byte(a) (*(const uint8_t*)(a))
#define pgm_read_word(a) (*(const uint16_t*)(a))
#define pgm_read_dword(a) (*(const uint32_t*)(a))
#define pgm_read_ptr(a) (*(void* const*)(a))
typedef bool boolean;
typedef uint8_t byte;
extern uint32_t g_millis;
inline uint32_t millis(){return g_millis;}
inline void delay(uint32_t){}
#include "Print.h"
using std::min; using std::max;
#include <algorithm>
#ifndef _swap_int16_t
#endif
class __FlashStringHelper;
#include <string>
struct String { std::string s; String(const char*c=""):s(c){} size_t length()const{return s.size();} const char* c_str()const{return s.c_str();} };
#define radians(d) ((d)*0.017453292519943295)
#define DEG_TO_RAD 0.017453292519943295
