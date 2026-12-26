#pragma once
#include "Arduino.h"
extern "C" { uint32_t sim_ip(); }
#define WL_CONNECTED 3
struct W{int status(){return sim_ip()?3:0;}IPAddress localIP(){return sim_ip();}void setHostname(const char*){}}; static W WiFi;
