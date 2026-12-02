#pragma once
extern char KEY;
#define makeKeymap(x) ((char*)x)
struct Keypad{Keypad(char*,byte*,byte*,int,int){} char getKey(){char k=KEY;KEY=0;return k;}};
