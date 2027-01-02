# ESPNode – Checkliste Inbetriebnahme-Test (`NODE_MATRIXUHR`, v2)

Prüfprotokoll für den Offline-Uhr-Betrieb mit bedingtem AP-Fallback (`AP` nur bei `wifi_ssid == ""`, kein `AP` bei gespeicherten Zugangsdaten und fehlendem Netz).

## 0. Vor dem Flashen prüfen

- [ ] `WIFI_OPTIONAL_RTC_CLOCK = 1` und `WIFI_NO_AP_FALLBACK = 1` in `Node_settings.h` unter `NODE_MATRIXUHR` gesetzt.
- [ ] `#ifndef`-Defaults in `config.h` stehen **hinter** `#include "Node_settings.h"`.
- [ ] `WIFI_RETRY_INTERVAL_MS = 120000UL` und `NTP_SYNC_INTERVAL_MS = 3600000UL` aktiv, `DO_TIMESYNC_ONLY` nicht gesetzt.
- [ ] `preferences.clear()` wird bei abweichender `MAGICNO` ausgeführt; Defaults (`wifi_ssid`, `wifi_pass`, `loop_alarmtime`) werden vor `store_prefs()` gesetzt.

## 1. Testfall A – Leere Zugangsdaten (Erststart / `MAGICNO`-Reset)

| Prüfschritt | Erwartetes Verhalten | Status |
| --- | --- | --- |
| `hasCredentials` | `wifi_ssid.length() == 0` erkannt | `[ ]` |
| AP-Start | `startAPMode()` öffnet AP `ESPNode` (`192.168.4.1`) + Captive-Portal | `[ ]` |
| Einrichtung | Nach Speichern von SSID/Passwort und Neustart verbindet der Node im STA-Modus | `[ ]` |

## 2. Testfall B – Zugangsdaten vorhanden, Router beim Booten an

| Prüfschritt | Erwartetes Verhalten | Status |
| --- | --- | --- |
| Erstverbindung & NTP | `do_wifi_con()` verbindet, `getNTPTime()` setzt gültige Zeit (`ntpSynced == true`) | `[ ]` |
| Webserver & Anzeige | `startStaWebServer()` startet `/ws` und `ElegantOTA`; `module1` zeigt korrekte Uhrzeit | `[ ]` |

## 3. Testfall C – Zugangsdaten vorhanden, Router beim Booten aus

| Prüfschritt | Erwartetes Verhalten | Status |
| --- | --- | --- |
| Kein Fallback-AP | `hasCredentials == true`, `startAPMode()` wird übersprungen, kein AP `ESPNode` | `[ ]` |
| Sofortiger Uhrstart | `isAPMode == false`, `module1` läuft sofort mit interner RTC (bzw. DS3231) an | `[ ]` |
| Reconnect-Takt | Alle `120 s` ein kurzer Scan-Check ohne sichtbare Display-Pause | `[ ]` |

## 4. Testfall D – Router später wieder einschalten

| Prüfschritt | Erwartetes Verhalten | Status |
| --- | --- | --- |
| Später Connect | Spätestens nach `120 s` verbindet `do_wifi_con()` automatisch | `[ ]` |
| Webserver & NTP | `startStaWebServer()` startet einmalig; `getNTPTime()` (und ggf. DS3231) gleicht Zeit ab | `[ ]` |
