// Einstellungsseite des Geräts (webpage.h) und ihre Schnittstelle.
//
//   GET  /api/config        Einstellungen: {"p":{"symbols":[Wert,min,max,Standard],…},
//                           "paused":0,"mode":0,"mod":0}  mode: siehe profiles.h, mod: davon abgewichen
//   POST /api/config        geänderte Felder, z. B. symbols=50&paused=1
//   POST /api/defaults      alles auf Standard, eigene Einstellungen, Sprache und Zeitzone bleiben
//   POST /api/preset        mode: Voreinstellung oder eigene Einstellungen (0) laden
//   POST /api/mine          aktuelles Aussehen als eigene Einstellungen speichern
//   GET  /api/backup        alle Einstellungen als Datei, ohne WLAN, Passwörter und Namen im Netz:
//                           {"app":"formelregen","v":"…","mode":0,"p":{…},"mine":{…}}
//   POST /api/restore       mode, Werte aus p, Werte aus mine mit vorangestelltem m_
//   POST /api/moment        Formel des Augenblicks jetzt zeigen
//   GET  /api/recent        since: Nummer; seitdem erschienene Formeln, neueste zuerst:
//                           {"seq":Nummer,"f":[[Index in formulas.h, vor so vielen s],…]}
//   POST /api/time          t: Uhrzeit des Browsers in ms, falls das Board keine aus dem Internet hat
//   GET  /api/status        WLAN, Bildrate, Speicher
//   GET  /api/scan          Netzsuche starten bzw. Ergebnis abholen
//   POST /api/wifi          ssid, pw: Netz speichern und verbinden
//   POST /api/wifi/delete   ssid
//   POST /api/appass        pw: Passwort des Setup-WLANs, leer = offen
#pragma once
#include "profiles.h"
#include "rain.h"

namespace web {
// onChange wird nach jeder Änderung aufgerufen (Drehung, Beleuchtung und Speichern macht der Sketch),
// mit param -1, wenn sich nur das Profil geändert hat
void begin(FormulaRain& rain, Profiles& profiles, void (*onChange)(int param));
void loop();
void setFps(float fps);
}
