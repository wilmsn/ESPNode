# ESPNode – Checkliste Inbetriebnahme-Test (`NODE_MATRIXUHR`, v1)

Kompaktes Prüfprotokoll für den Offline-Uhr-Betrieb mit `WIFI_OPTIONAL_RTC_CLOCK = 1` und `WIFI_NO_AP_FALLBACK = 1`.

## 0. Vor dem Flashen prüfen

- [ ] `WIFI_OPTIONAL_RTC_CLOCK = 1` und `WIFI_NO_AP_FALLBACK = 1` in `Node_settings.h` unter `NODE_MATRIXUHR` gesetzt.
- [ ] `#ifndef`-Defaults in `config.h` stehen **hinter** `#include "Node_settings.h"`.
- [ ] `WIFI_RETRY_INTERVAL_MS = 120000UL` und `NTP_SYNC_INTERVAL_MS = 3600000UL` aktiv.
- [ ] `DO_TIMESYNC_ONLY` ist **nicht** definiert.
- [ ] `TZ_INFO` passt zum Einsatzort (z. B. `"WIB-7"` für UTC+7 Thailand ohne Sommerzeit oder `"CET-1CEST-2,M3.5.0/02:00:00,M10.5.0/03:00:00"` für MEZ/MESZ) und `NTP_SERVER` ist erreichbar (`"th.pool.ntp.org"`).
- [ ] Optional bei angeschlossenem DS3231: `#define HAS_RTC` aktiv.

## 1. Testfall A – Router beim Booten eingeschaltet

| Prüfschritt | Erwartetes Verhalten | Status |
| --- | --- | --- |
| Boot & `prefs_init()` | Nach `delay(1000)` werden `wifi_ssid` und `wifi_pass` korrekt gelesen | `[ ]` |
| Erstverbindung | `do_wifi_con()` findet SSID (`foundBest == true`) und verbindet im STA-Modus | `[ ]` |
| NTP-Abgleich | `getNTPTime()` setzt gültige Lokalzeit (`tm_year >= 2016`), `ntpSynced == true` | `[ ]` |
| Webserver & OTA | `startStaWebServer()` startet einmalig; Weboberfläche, `/ws` und `ElegantOTA` antworten | `[ ]` |
| Anzeige | `module1` startet sofort und zeigt die korrekte Uhrzeit | `[ ]` |

## 2. Testfall B – Router beim Booten ausgeschaltet

| Prüfschritt | Erwartetes Verhalten | Status |
| --- | --- | --- |
| Scan-Schnellabbruch | `do_wifi_con()` bricht bei `!foundBest` direkt ohne 20-s-Wartezeit ab | `[ ]` |
| Kein Fallback-AP | `startAPMode()` kehrt sofort zurück; kein WLAN `ESPNode` (`192.168.4.1`) sichtbar | `[ ]` |
| Modulstart | `isAPMode` bleibt `false`; `module1` läuft sofort mit interner RTC (bzw. DS3231) an | `[ ]` |
| Zyklischer Reconnect | Alle `120 s` erfolgt genau ein kurzer Scan-Check ohne sichtbare Display-Pause | `[ ]` |

## 3. Testfall C – Router später wieder einschalten

| Prüfschritt | Erwartetes Verhalten | Status |
| --- | --- | --- |
| Automatischer Connect | Spätestens nach `120 s` verbindet `do_wifi_con()` automatisch mit dem Router | `[ ]` |
| Nachgelagerter Webserver | `startStaWebServer()` startet WebSocket `/ws`, Static-Files und `ElegantOTA` genau einmal | `[ ]` |
| Nach-Synchronisation | `getNTPTime()` korrigiert die Systemzeit (und bei `HAS_RTC` den DS3231) | `[ ]` |
| Dauerbetrieb | Verbindung bleibt bestehen; stündlicher NTP-Abgleich läuft über `ntpCheckInterval` | `[ ]` |
