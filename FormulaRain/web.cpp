#include "web.h"
#include <WebServer.h>
#include <sys/time.h>
#include <WiFi.h>
#include <Preferences.h>
#include "config.h"
#include "log.h"
#include "names.h"
#include "net.h"
#include "webpage.h"

namespace web {
namespace {
WebServer    server(80);
FormulaRain* rain = nullptr;
Profiles*    profiles = nullptr;
void       (*changed)(int) = nullptr;
float        fps = 0;
bool         reconnectPending = false;
uint32_t     reconnectAt = 0;
uint32_t     restartAt = 0;             // 0 = kein Neustart geplant
bool         eraseAll = false;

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
  json(j + "},\"paused\":" + (rain->paused() ? 1 : 0) + ",\"mode\":" + profiles->mode +
       ",\"mod\":" + (profiles->modified(*rain) ? 1 : 0) + "}");
}

void apply(int param, int value) {
  if (rain->get(param) == value) return;
  rain->set(param, value);
  changed(param);
}

void postPreset() {
  const int m = server.arg("mode").toInt();
  if (m < 0 || m >= MODE_COUNT) { server.send(400, "text/plain", "mode"); return; }
  profiles->mode = uint8_t(m);
  for (int k = 0; k < LOOK_COUNT; k++) apply(LOOK[k], profiles->value(m, k));
  changed(-1);
  sendConfig();
}

void postMine() {
  profiles->mode = MINE;
  for (int k = 0; k < LOOK_COUNT; k++) profiles->mine[k] = int16_t(rain->get(LOOK[k]));
  changed(-1);
  sendConfig();
}

void sendBackup() {
  String j = String("{\"app\":\"formelregen\",\"v\":\"" FIRMWARE_VERSION "\",\"mode\":") + profiles->mode + ",\"p\":{";
  for (int i = 0; i < PARAM_COUNT; i++) j += String(i ? ",\"" : "\"") + PARAMS[i].key + "\":" + rain->get(i);
  j += "},\"mine\":{";
  for (int k = 0; k < LOOK_COUNT; k++) j += String(k ? ",\"" : "\"") + PARAMS[LOOK[k]].key + "\":" + profiles->mine[k];
  json(j + "}}");
}

// Fehlende Werte (Datei einer älteren Version) bleiben, wie sie sind; unzulässige werden begrenzt
int clampParam(int i, const String& text) {
  return int(constrain(text.toInt(), long(PARAMS[i].min), long(PARAMS[i].max)));
}

void postRestore() {
  if (!server.hasArg("mode")) { result("badfile"); return; }
  logbook::add(rain->get(P_LANG) ? "Settings restored from a file" : "Einstellungen aus einer Datei geladen");
  profiles->mode = uint8_t(constrain(server.arg("mode").toInt(), 0L, long(MODE_COUNT - 1)));
  for (int i = 0; i < PARAM_COUNT; i++)
    if (server.hasArg(PARAMS[i].key)) apply(i, clampParam(i, server.arg(PARAMS[i].key)));
  for (int k = 0; k < LOOK_COUNT; k++) {
    const String key = String("m_") + PARAMS[LOOK[k]].key;
    if (server.hasArg(key)) profiles->mine[k] = int16_t(clampParam(LOOK[k], server.arg(key)));
  }
  changed(-1);
  sendConfig();
}

void sendRecent() {
  const uint32_t seq = rain->recentSeq(), since = strtoul(server.arg("since").c_str(), nullptr, 10);
  // since > seq: Das Board wurde neu gestartet, also alles schicken
  const uint32_t fresh = since > seq ? seq : seq - since;
  String j = String("{\"seq\":") + seq + ",\"f\":[";
  for (int k = 0; k < rain->recentCount() && uint32_t(k) < fresh; k++)
    j += String(k ? ",[" : "[") + rain->recentFormula(k) + ',' + rain->recentAgeMs(k) / 1000 + ']';
  json(j + "]}");
}

void postTime() {
  const double ms = server.arg("t").toDouble();
  if (ms > 1.7e12 && time(nullptr) < 1700000000) {   // Zeit aus dem Internet hat Vorrang
    timeval tv = {time_t(ms / 1000), 0};
    settimeofday(&tv, nullptr);
  }
  result("ok");
}

void postConfig() {
  for (int i = 0; i < PARAM_COUNT; i++) {
    if (!server.hasArg(PARAMS[i].key)) continue;
    const long v = server.arg(PARAMS[i].key).toInt();
    apply(i, int(constrain(v, long(PARAMS[i].min), long(PARAMS[i].max))));
  }
  if (server.hasArg("paused")) rain->setPaused(server.arg("paused") == "1");
  sendConfig();
}

void postDefaults() {
  logbook::add("Einstellungen auf Standard zurückgesetzt");
  profiles->mode = STANDARD;             // zuerst, damit die eigenen Einstellungen unberührt bleiben
  for (int i = 0; i < PARAM_COUNT; i++) if (i != P_LANG && i != P_ZONE) apply(i, PARAMS[i].def);
  changed(-1);
  sendConfig();
}

void sendStatus() {
  const bool on = net::online();
  char clock[6] = "";
  const time_t t = time(nullptr);
  tm local;
  if (t > 1700000000 && localtime_r(&t, &local)) strftime(clock, sizeof(clock), "%H:%M", &local);
  String j = "{" + names::json() + ",\"online\":" + (on ? 1 : 0) + ",\"ssid\":" + quote(on ? WiFi.SSID() : String()) +
             ",\"ip\":\"" + (on ? WiFi.localIP().toString() : String()) + "\",\"rssi\":" + (on ? WiFi.RSSI() : 0) +
             ",\"ap\":" + (net::apOn() ? 1 : 0) + ",\"appass\":" + (net::apPass().length() ? 1 : 0) +
             ",\"fps\":" + String(fps, 1) + ",\"heap\":" + ESP.getFreeHeap() / 1024 + ",\"up\":" + millis() / 1000 +
             ",\"v\":\"" FIRMWARE_VERSION "\",\"time\":\"" + clock + "\",\"nets\":[";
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

void begin(FormulaRain& r, Profiles& p, void (*onChange)(int)) {
  rain     = &r;
  profiles = &p;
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
  server.on("/api/preset", HTTP_POST, postPreset);
  server.on("/api/mine", HTTP_POST, postMine);
  server.on("/api/backup", HTTP_GET, sendBackup);
  server.on("/api/restore", HTTP_POST, postRestore);
  server.on("/api/moment", HTTP_POST, [] { rain->showMoment(); result("ok"); });
  server.on("/api/recent", HTTP_GET, sendRecent);
  server.on("/api/time", HTTP_POST, postTime);
  server.on("/api/status", HTTP_GET, sendStatus);
  server.on("/api/log", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "text/plain; charset=utf-8", logbook::text());
  });
  server.on("/api/restart", HTTP_POST, [] { result("ok"); restartAt = (millis() + 800) | 1; });
  server.on("/api/reset", HTTP_POST, [] { result("ok"); eraseAll = true; restartAt = (millis() + 800) | 1; });
  server.on("/api/scan", HTTP_GET, sendScan);
  server.on("/api/wifi", HTTP_POST, postWifi);
  server.on("/api/wifi/delete", HTTP_POST, postWifiDelete);
  server.on("/api/appass", HTTP_POST, [] { result(net::setApPass(server.arg("pw")) ? "ok" : "invalid"); });
  server.on("/api/host", HTTP_POST, [] { result(names::set(server.arg("name")) ? "ok" : "badname"); });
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
  if (restartAt && int32_t(millis() - restartAt) >= 0) {
    if (eraseAll) {
      Preferences p;
      p.begin("fr-set");
      p.clear();
      p.end();
      net::erase();
      names::erase();
    }
    ESP.restart();
  }
  if (reconnectPending && int32_t(millis() - reconnectAt) >= 0) {
    reconnectPending = false;
    net::reconnect();
  }
}

void setFps(float f) { fps = f; }
}  // namespace web
