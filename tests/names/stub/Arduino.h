#pragma once
#include <string>
#include <cstring>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <strings.h>
#include <arpa/inet.h>
using std::min;
struct String { std::string s; String(){} String(const char*c):s(c){} String(int v):s(std::to_string(v)){} 
 size_t length()const{return s.size();} char operator[](size_t i)const{return s[i];} const char*c_str()const{return s.c_str();}
 void trim(){while(s.size()&&s.back()==' ')s.pop_back();while(s.size()&&s[0]==' ')s.erase(0,1);} void toLowerCase(){for(char&c:s)c=tolower(c);}
 bool operator==(const String&o)const{return s==o.s;} String&operator+=(const String&o){s+=o.s;return*this;} };
inline String operator+(String a,const String&b){a+=b;return a;}
extern "C" { uint32_t sim_ms(); void sim_delay(uint32_t); uint32_t esp_random(); void sim_task(void(*)(void*)); }
#define millis sim_ms
#define vTaskDelay sim_delay
#define pdMS_TO_TICKS(x) (x)
typedef int portMUX_TYPE;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(m) (void)(m)
#define portEXIT_CRITICAL(m) (void)(m)
#define xTaskCreatePinnedToCore(f,...) sim_task(f)
struct Ser{template<class...A>void printf(const char*f,A...a){}}; static Ser Serial;
struct IPAddress{uint32_t v;IPAddress(uint32_t x=0):v(x){}operator uint32_t()const{return v;}String toString()const{char b[20];snprintf(b,20,"%u.%u.%u.%u",v&255,v>>8&255,v>>16&255,v>>24);return b;}};
