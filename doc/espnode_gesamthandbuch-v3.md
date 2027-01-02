# ESPNode Gesamthandbuch (v3)

Gesamtdokumentation für Konfigurationsarchitektur (`config.h`, `Node_settings.h`), `Preferences`-Verwaltung mit `MAGICNO`, Boot-/WLAN-/AP-/Reconnect-Ablauf und den Offline-Uhr-Betrieb (`NODE_MATRIXUHR`).

---

## 1. Precompiler-Architektur (`config.h` und `Node_settings.h`)

* Node-spezifische Flags (`WIFI_OPTIONAL_RTC_CLOCK = 1`, `WIFI_NO_AP_FALLBACK = 1`, `WIFI_RETRY_INTERVAL_MS = 120000UL`, `NTP_SYNC_INTERVAL_MS = 3600000UL`) stehen in `Node_settings.h` unter `NODE_MATRIXUHR`.
* Globale `#ifndef`-Defaults stehen in `config.h` **direkt nach** `#include "Node_settings.h"`, damit alle anderen Nodes `0` erben.
* Für `0`/`1`-Wert-Flags wird immer `#if NAME` verwendet; reine Existenz-Schalter (`HAS_RTC`, `DEBUG_SERIAL`) werden mit `#ifdef NAME` bzw. `#if defined(NAME)` geprüft.

---

## 2. `Preferences` und `MAGICNO`-Factory-Reset

* `prefs_init()` initialisiert vor dem Lesen alle Laufzeitvariablen inkl. `magicno = MAGICNO`, `wifi_ssid = ""`, `wifi_pass = ""` und `loop_alarmtime = LOOP_ALARMTIME` auf ihre Firmware-Defaults.
* Stimmt `storedMagic` aus Namespace `"settings"` mit `MAGICNO` überein, schließt `prefs_init()` und ruft `load_prefs()` (read-only) auf.
* Weicht `storedMagic` ab, führt `prefs_init()` ein echtes `preferences.clear()` aus (entfernt Alt-Schlüssel), schließt den Namespace und schreibt über `store_prefs()` die Firmware-Defaults inkl. neuer `MAGICNO`.
* `do_mqtt` nutzt in `prefs_init()` und `load_prefs()` einheitlich `MQTT_ACTIVE`; `getString("wifi_ssid", "")` und `getString("wifi_pass", "")` geben explizit `""` als Fallback zurück.

---

## 3. Boot-, WLAN-Connect-, AP- und Reconnect-Prozess

| Zustand | `wifi_ssid.length()` | AP `ESPNode`? | Ablauf |
| --- | --- | --- | --- |
| Erststart / `MAGICNO`-Reset / 5 s `RESET_PIN` | `0` | **Ja** | `startAPMode()` öffnet AP `ESPNode` (`192.168.4.1`) + Captive-Portal |
| WLAN beim Booten erreichbar | `> 0` | Nein | `do_wifi_con()`, bis zu 10x `getNTPTime()`, optional DS3231-Sync, `startStaWebServer()` |
| WLAN beim Booten nicht erreichbar | `> 0` | **Nein** | Bei `WIFI_NO_AP_FALLBACK == 1` kein AP; `isAPMode = false`, `module1` läuft mit RTC |
| WLAN kehrt im Betrieb zurück | `> 0` | Nein | `wifiManager_loop()` verbindet alle `120 s`, ruft `startStaWebServer()` und `getNTPTime()` auf |

### Kernschutz in `startAPMode()`, `wifiManager_init()` und `wifiManager_loop()`

1. `startAPMode()` bricht bei `#if WIFI_NO_AP_FALLBACK` nur noch ab, wenn `wifi_ssid.length() > 0` gilt.
2. `wifiManager_init()` unterscheidet über `const bool hasCredentials = (wifi_ssid.length() > 0);` zwischen fehlenden Zugangsdaten (AP starten) und nicht erreichbarem Router (Offline-Uhr-Betrieb).
3. `wifiManager_loop()` startet Reconnect-Scans nur bei `wifi_ssid.length() > 0` im Takt `effectiveReconnectInterval` (`WIFI_RETRY_INTERVAL_MS = 120000UL`), startet den Webserver über `startStaWebServer()` genau einmal (`webServerStarted`) und sendet Modul-WebSocket-Updates im Uhr-Modus nur bei `WiFi.status() == WL_CONNECTED`.
