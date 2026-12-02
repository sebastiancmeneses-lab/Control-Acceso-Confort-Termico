#pragma once
extern char LCD[2][17]; extern int ROW;
struct LiquidCrystal{LiquidCrystal(int,int,int,int,int,int){} void begin(int,int){} void setCursor(int,int r){ROW=r;} void print(const char*s){strncpy(LCD[ROW],s,16);}};
