// Formelregen – der Matrix-Effekt mit Formeln der Elektrotechnik, für das LILYGO T-Display-S3
// (ESP32-S3, 1,9"-Display 170x320).
//
//   formulas.h     die Formeln            settings.h  Einstellungen (Grenzen, Standardwerte)
//   symbols.h      die Schaltzeichen      web.cpp     Einstellungsseite
//   rain.h/.cpp    Animation, Zeichnen    net.cpp     WLAN
//   moment.cpp     große Formel, Uhrzeit   profiles.h  Voreinstellungen
//   intro.cpp      Einschalt-Animation    original.cpp Original-Layout
//
// BOOT kurz: drehen       · lang: WLAN-Info anzeigen, Setup-WLAN öffnen
// KEY  kurz: Pause/weiter · lang: Tempo · 2 s halten: Formel des Augenblicks
#include <Preferences.h>
#include <WiFi.h>
#include <esp_random.h>
#include "lgfx_config.h"
#include "config.h"
#include "button.h"
#include "log.h"
#include "names.h"
#include "net.h"
#include "profiles.h"
#include "rain.h"
#include "web.h"
#include "zones.h"

static LGFX        lcd;
static FormulaRain rain;
static Profiles    profiles;
static Preferences prefs;
static Button      bootButton(board::BTN_BOOT);
static Button      keyButton(board::BTN_KEY);
static uint16_t*   frame = nullptr;     // ein Bild, RGB565 in der Bytefolge des Displays
static uint32_t    unsaved = 0;         // geänderte Einstellungen, ein Bit je Param
static bool        profileUnsaved = false;
static uint32_t    changedAt = 0;
static bool        infoOn = false;
static uint32_t    infoSince = 0;
static String      infoText;            // was gerade auf dem Display steht

static String mineKey(int k) { return String("m_") + PARAMS[LOOK[k]].key; }

static void onSettingChanged(int param) {
  changedAt = millis();
  if (param < 0) { profileUnsaved = true; return; }
  if (profiles.note(param, rain.get(param))) profileUnsaved = true;
  if (param == P_ROTATION) {
    lcd.setRotation(rain.get(P_ROTATION));
    rain.resize(lcd.width(), lcd.height());
    infoText = "";                      // Info im neuen Format zeichnen
  } else if (param == P_LANG) {
    net::setEnglish(rain.get(P_LANG));
    infoText = "";
  } else if (param == P_ZONE) {
    setenv("TZ", ZONES[rain.get(P_ZONE)].rule, 1);
    tzset();
  } else if (param == P_BACKLIGHT) {
    lcd.setBrightness(255 * rain.get(P_BACKLIGHT) / 100);
  }
  unsaved |= 1u << param;
}

static void change(int param, int value) {
  rain.set(param, value);
  onSettingChanged(param);
}

// Erst speichern, wenn 1,5 s Ruhe ist: beim Schieben eines Reglers kommen viele Werte
static void saveSettings(uint32_t now) {
  if ((!unsaved && !profileUnsaved) || now - changedAt < 1500) return;
  for (int i = 0; i < PARAM_COUNT; i++)
    if (unsaved >> i & 1) prefs.putShort(PARAMS[i].key, rain.get(i));
  unsaved = 0;
  if (!profileUnsaved) return;
  profileUnsaved = false;
  prefs.putUChar("mode", profiles.mode);
  for (int k = 0; k < LOOK_COUNT; k++) prefs.putShort(mineKey(k).c_str(), profiles.mine[k]);
}

// Uhrzeit für den Regen
static void updateTime(uint32_t now) {
  static uint32_t last = 0;
  if (now - last < 100) return;         // öfter als nötig, damit die Sekunden gleichmäßig springen
  last = now;
  const time_t t = time(nullptr);
  tm local;
  if (t > 1700000000 && localtime_r(&t, &local)) rain.setTime(local.tm_hour, local.tm_min, local.tm_sec);
}

static void nextSpeed() {
  if (rain.get(P_ORIGINAL)) return;     // Original-Layout: festes Tempo
  const int s = rain.get(P_SPEED);
  change(P_SPEED, s < 100 ? 100 : s < 180 ? 180 : 55);
}

static void showInfo(uint32_t now) {
  infoOn = true;
  infoSince = now;
  infoText = "";
}

static void drawInfo() {
  const bool en = rain.get(P_LANG);
  String t;
  if (net::online()) t += String(en ? "Home network" : "Heimnetz") + "\n>" + WiFi.SSID() + "\n>" + names::host() + ".local\n>" + WiFi.localIP().toString() + "\n";
  if (net::apOn())   t += String(en ? "Setup Wi-Fi\n>" : "Setup-WLAN\n>") + AP_NAME + "\n>" + WiFi.softAPIP().toString() + "\n" +
                          (net::apPass().length() ? String(en ? "Password" : "Passwort") + "\n>" + net::apPass() + "\n"
                                                  : String(en ? "no password\n" : "ohne Passwort\n"));
  if (!t.length())   t = en ? "Connecting ...\n" : "Verbinde ...\n";
  if (t == infoText) return;            // nur bei Änderungen neu zeichnen
  infoText = t;
  lcd.fillScreen(TFT_BLACK);
  lcd.setTextWrap(true);
  lcd.setFont(&fonts::DejaVu18);
  lcd.setTextColor(TFT_WHITE);
  lcd.setCursor(0, 4);
  lcd.println(en ? "Formula Rain " FIRMWARE_VERSION : "Formelregen " FIRMWARE_VERSION);
  lcd.setFont(&fonts::DejaVu12);
  for (int a = 0, b; (b = t.indexOf('\n', a)) >= 0; a = b + 1) {
    const bool value = t[a] == '>';     // Werte grün, Überschriften weiß
    lcd.setTextColor(value ? lcd.color565(0, 255, 80) : TFT_WHITE);
    lcd.println(t.substring(a + value, b));
  }
}

static void buttons(uint32_t now) {
  switch (bootButton.poll(now)) {
    case ButtonEvent::Short:
      if (infoOn) infoOn = false;       // erst die Info schließen
      else change(P_ROTATION, (rain.get(P_ROTATION) + 1) & 3);
      break;
    case ButtonEvent::Long:
    case ButtonEvent::VeryLong:
      net::openAp(now);
      showInfo(now);
      break;
    default: break;
  }
  switch (keyButton.poll(now)) {
    case ButtonEvent::Short:    rain.setPaused(!rain.paused()); break;
    case ButtonEvent::Long:     nextSpeed(); break;
    case ButtonEvent::VeryLong: rain.showMoment(); break;
    default: break;
  }
}

void setup() {
  Serial.begin(115200);
  logbook::begin();
  pinMode(board::LCD_POWER, OUTPUT);    // Display-Versorgung einschalten
  digitalWrite(board::LCD_POWER, HIGH);

  prefs.begin("fr-set");
  for (int i = 0; i < PARAM_COUNT; i++) rain.set(i, prefs.getShort(PARAMS[i].key, PARAMS[i].def));
  // Nach einem Update von einer älteren Version gilt das bisher Eingestellte als eigene Einstellung
  profiles.mode = prefs.getUChar("mode", MINE) % MODE_COUNT;
  for (int k = 0; k < LOOK_COUNT; k++) profiles.mine[k] = prefs.getShort(mineKey(k).c_str(), rain.get(LOOK[k]));

  lcd.init();
  lcd.setRotation(rain.get(P_ROTATION));
  lcd.fillScreen(TFT_BLACK);
  lcd.setBrightness(255 * rain.get(P_BACKLIGHT) / 100);

  // 110 KB im internen, DMA-fähigen RAM, vor dem WLAN reserviert
  frame = static_cast<uint16_t*>(heap_caps_malloc(size_t(lcd.width()) * lcd.height() * 2, MALLOC_CAP_DMA));
  if (!frame) Serial.println(rain.get(P_LANG) ? "ERROR: no memory for the picture" : "FEHLER: kein Speicher fuer das Bild");
  rain.begin(lcd.width(), lcd.height(), esp_random(), true);
  if (rain.get(P_INTRO)) rain.playIntro();

  bootButton.begin();
  keyButton.begin();
  const bool en = rain.get(P_LANG);
  net::setEnglish(en);
  logbook::add(en ? "Formula Rain " FIRMWARE_VERSION " started" : "Formelregen " FIRMWARE_VERSION " gestartet");
  net::begin();
  configTzTime(ZONES[rain.get(P_ZONE)].rule, "pool.ntp.org", "time.google.com");
  web::begin(rain, profiles, onSettingChanged);
}

void loop() {
  const uint32_t now = millis();
  buttons(now);
  net::loop(now);
  web::loop();
  saveSettings(now);
  updateTime(now);

  static uint32_t lastFrame = 0;
  if (!frame || now - lastFrame < FRAME_MS) { delay(1); return; }
  lastFrame = now;
  rain.update(now);
  static bool greeted = false;
  if (!greeted && !rain.introOn()) {     // neu eingerichtet: zeigen, wie man das Board erreicht
    greeted = true;
    if (!net::count()) showInfo(now);
  }
  if (infoOn && now - infoSince > INFO_MS) infoOn = false;
  if (infoOn) {
    drawInfo();
  } else {
    rain.render(frame);
    lcd.pushImage(0, 0, lcd.width(), lcd.height(), reinterpret_cast<const lgfx::swap565_t*>(frame));
  }

  static uint32_t frames = 0, since = 0;
  frames++;
  if (now - since >= 5000) {
    web::setFps(frames * 1000.0f / (now - since));
    frames = 0;
    since  = now;
  }
}
