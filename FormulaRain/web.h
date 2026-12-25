// Einstellungsseite des Geräts (webpage.h) und ihre Schnittstelle.
//
//   GET  /api/config        Einstellungen: {"p":{"symbols":[Wert,min,max,Standard],…},"paused":0}
//   POST /api/config        geänderte Felder, z. B. symbols=50&paused=1
//   POST /api/defaults      Standardwerte
//   GET  /api/status        WLAN, Bildrate, Speicher
//   GET  /api/scan          Netzsuche starten bzw. Ergebnis abholen
//   POST /api/wifi          ssid, pw: Netz speichern und verbinden
//   POST /api/wifi/delete   ssid
//   POST /api/appass        pw: Passwort des Setup-WLANs, leer = offen
#pragma once
#include "rain.h"

namespace web {
// onChange wird nach jeder Änderung aufgerufen (Drehung, Beleuchtung und Speichern macht der Sketch)
void begin(FormulaRain& rain, void (*onChange)(int param));
void loop();
void setFps(float fps);
}
