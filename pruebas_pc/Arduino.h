#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <ctype.h>
#define ARDUINO 10819
typedef uint8_t byte;
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define A0 54
#define A1 55
#define A2 56
extern unsigned long T; extern int PINV[80]; extern int AN;
inline unsigned long millis(){return T;} inline unsigned long micros(){return T*1000UL;}
inline void pinMode(int,int){} inline void digitalWrite(int p,int v){PINV[p]=v;} inline int digitalRead(int p){return PINV[p];}
inline int analogRead(int){return AN;} inline void analogWrite(int p,int v){PINV[p]=v;}
inline void tone(int,unsigned){} inline void noTone(int){}
template<class T_> T_ constrain(T_ x,T_ a,T_ b){return x<a?a:x>b?b:x;}
inline char*dtostrf(double v,int w,int p,char*s){sprintf(s,"%*.*f",w,p,v);return s;}
struct Ser{void begin(long){}}; static Ser Serial;
