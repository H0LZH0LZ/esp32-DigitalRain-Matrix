#pragma once
#include "Arduino.h"
extern "C" { const char* nvs_get(const char*); void nvs_put(const char*,const char*); void nvs_del(const char*); }
struct Preferences{bool begin(const char*,bool=false){return true;}void end(){}uint8_t getUChar(const char*k,int d){const char*v=nvs_get(k);return v?atoi(v):d;}String getString(const char*k,const char*d){const char*v=nvs_get(k);return v?v:d;}
void putUChar(const char*k,int v){nvs_put(k,std::to_string(v).c_str());}void putString(const char*k,const String&v){nvs_put(k,v.c_str());}void remove(const char*k){nvs_del(k);}void clear(){nvs_del("n");nvs_del("base");}};
