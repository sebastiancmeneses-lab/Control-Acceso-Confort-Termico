#pragma once
extern uint8_t EE[4096];
struct E{template<class T_>void get(int a,T_&v){memcpy(&v,EE+a,sizeof v);} template<class T_>void put(int a,const T_&v){memcpy(EE+a,&v,sizeof v);}}; static E EEPROM;
