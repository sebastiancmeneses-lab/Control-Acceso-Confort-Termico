#pragma once
#define DHT11 11
#define DHT22 22
extern float TEMP,HUM;
struct DHT{DHT(int,int){} void begin(){} float readTemperature(){return TEMP;} float readHumidity(){return HUM;}};
