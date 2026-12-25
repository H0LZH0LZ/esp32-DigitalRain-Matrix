#include "web.h"
#include <WebServer.h>
#include <WiFi.h>
#include "config.h"
#include "net.h"
#include "webpage.h"

namespace web {
namespace {
WebServer    server(80);
FormulaRain* rain = nullptr;
void       (*changed)(int) = nullptr;
float        fps = 0;
bool         reconnectPending = false;
uint32_t     reconnectAt = 0;

String quote(const String& s) {
  String o = "\"";
  for (size_t i = 0; i < s.length(); i++) {
    const char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (uint8_t(c) < 0x20) { char b[8]; snprintf(b, sizeof(b), "\\u%04x", c); o += b; }
    else o += c;
  }
  return o + '"';
}

void json(const String& s) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", s);
}
void result(const char* code) { json(String("{\"r\":\"") + code + "\"}"); }   // Text dazu hat die Seite

void sendConfig() {
  String j = "{\"p\":{";
  for (int i = 0; i < PARAM_COUNT; i++) {
    const ParamInfo& p = PARAMS[i];
    if (i) j += ',';
    j += String('"') + p.key + "\":[" + rain->get(i) + ',' + p.min + ',' + p.max + ',' + p.def + ']';
  }
  json(j + "},\"paused\":" + (rain->paused() ? 1 : 0) + "}");
}

void postConfig() {
  for (int i = 0; i < PARAM_COUNT; i++) {
    if (!server.hasArg(PARAMS[i].key)) continue;
    const int before = rain->get(i);
    rain->set(i, server.arg(PARAMS[i].key).toInt());
    if (rain->get(i) != before) changed(i);
  }
  if (server.hasArg("paused")) rain->setPaused(server.arg("paused") == "1");
  sendConfig();
}

void postDefaults() {
  for (int i = 0; i < PARAM_COUNT; i++) {
    if (rain->get(i) == PARAMS[i].def) continue;
    rain->set(i, PARAMS[i].def);
    changed(i);
  }
  sendConfig();
}

void sendStatus() {
  const bool on = net::online();
  String j = String("{\"online\":") + (on ? 1 : 0) + ",\"ssid\":" + quote(on ? WiFi.SSID() : String()) +
             ",\"ip\":\"" + (on ? WiFi.localIP().toString() : String()) + "\",\"rssi\":" + (on ? WiFi.RSSI() : 0) +
             ",\"ap\":" + (net::apOn() ? 1 : 0) + ",\"appass\":" + (net::apPass().length() ? 1 : 0) +
             ",\"fps\":" + String(fps, 1) + ",\"heap\":" + ESP.getFreeHeap() / 1024 + ",\"up\":" + millis() / 1000 +
             ",\"v\":\"" FIRMWARE_VERSION "\",\"nets\":[";
  for (int i = 0; i < net::count(); i++) j += (i ? "," : "") + quote(net::ssid(i));
  json(j + "]}");
}

// Erster Aufruf startet die Suche, weitere (mit ?poll) holen das Ergebnis ab
void sendScan() {
  if (!server.hasArg("poll")) net::startScan();
  if (net::scanning()) { json("{\"running\":1}"); return; }
  String j = "{\"running\":0,\"networks\":[";
  for (int i = 0; i < net::foundCount(); i++) {
    const net::Found& f = net::found(i);
    j += String(i ? "," : "") + "{\"ssid\":" + quote(f.ssid) + ",\"rssi\":" + f.rssi + ",\"open\":" + (f.open ? 1 : 0) + "}";
  }
  json(j + "]}");
}

void reconnectSoon() { reconnectPending = true; reconnectAt = millis() + 500; }   // erst antworten

void postWifi() {
  String ssid = server.arg("ssid");
  ssid.trim();
  if (!net::validNet(ssid, server.arg("pw"))) { result("invalid"); return; }
  if (!net::add(ssid, server.arg("pw"))) { result("full"); return; }
  result("ok");
  reconnectSoon();
}

void postWifiDelete() {
  const String ssid = server.arg("ssid");
  const bool current = net::online() && WiFi.SSID() == ssid;
  if (!net::remove(ssid)) { result("notfound"); return; }
  result("ok");
  if (current) reconnectSoon();
}
}  // namespace

void begin(FormulaRain& r, void (*onChange)(int)) {
  rain    = &r;
  changed = onChange;
  server.on("/", HTTP_GET, [] {
    server.sendHeader("Content-Encoding", "gzip");
    server.sendHeader("Cache-Control", "no-cache");
    server.send_P(200, "text/html; charset=utf-8", reinterpret_cast<const char*>(PAGE_GZ), PAGE_GZ_LEN);
  });
  server.on("/font.woff2", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "max-age=31536000");
    server.send_P(200, "font/woff2", reinterpret_cast<const char*>(FONT_WOFF2), FONT_WOFF2_LEN);
  });
  server.on("/api/config", HTTP_GET, sendConfig);
  server.on("/api/config", HTTP_POST, postConfig);
  server.on("/api/defaults", HTTP_POST, postDefaults);
  server.on("/api/status", HTTP_GET, sendStatus);
  server.on("/api/scan", HTTP_GET, sendScan);
  server.on("/api/wifi", HTTP_POST, postWifi);
  server.on("/api/wifi/delete", HTTP_POST, postWifiDelete);
  server.on("/api/appass", HTTP_POST, [] { result(net::setApPass(server.arg("pw")) ? "ok" : "invalid"); });
  server.onNotFound([] {
    if (!net::apOn()) { server.send(404, "text/plain", "404"); return; }
    // Setup-WLAN: das Handy fragt fremde Adressen ab und öffnet dann von selbst diese Seite
    server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");
    server.send(302, "text/plain", "");
  });
  server.begin();
}

void loop() {
  server.handleClient();
  if (reconnectPending && int32_t(millis() - reconnectAt) >= 0) {
    reconnectPending = false;
    net::reconnect();
  }
}

void setFps(float f) { fps = f; }
}  // namespace web
