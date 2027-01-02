# ESPNode – Kurzreferenz Precompiler-Flags (v1)

Kompakter Spickzettel für `config.h`, `Node_settings.h`, `setup()`/`loop()` und `wifimanager.cpp`.

## 1. WLAN-, Uhr- und Zeit-Flags

| Flag | Default / Ort | Wirkung |
| --- | --- | --- |
| `WIFI_OPTIONAL_RTC_CLOCK` | `0` (`config.h` nach `Node_settings.h`) | Bei `1`: Offline-Uhr-Modus, `TZ` sofort setzen, Abbruch in `do_wifi_con()` bei `!foundBest`, 5-s-NTP-Timeout, Webserver-Start erst bei erstem Connect |
| `WIFI_NO_AP_FALLBACK` | `0` (`config.h` nach `Node_settings.h`) | Bei `1`: `startAPMode()` kehrt sofort zurück (`isAPMode` bleibt `false`, kein AP `ESPNode`) |
| `WIFI_RETRY_INTERVAL_MS` | `120000UL` (`config.h`) | Prüfintervall bei getrenntem WLAN im Uhr-Modus (ersetzt `wifiReconnectInterval = 30000UL`) |
| `NTP_SYNC_INTERVAL_MS` | `3600000UL` (`config.h`) | Zielintervall für NTP- und optionalen DS3231-Abgleich |
| `NTP_SERVER` | global, per `undef` überschreibbar | NTP-Host für `configTzTime()` / `configTime()` (z. B. `"th.pool.ntp.org"` für Thailand) |
| `TZ_INFO` | global, per `undef` überschreibbar | POSIX-Zeitzone (z. B. `"WIB-7"` für UTC+7 Thailand ohne Sommerzeit oder `"CET-1CEST-2,M3.5.0/02:00:00,M10.5.0/03:00:00"` für MEZ/MESZ) |
| `DO_TIMESYNC_ONLY` | aus | Schaltet WLAN nach dem NTP-Sync per `WiFi.mode(WIFI_OFF)` wieder aus (**nicht** zusammen mit `NODE_MATRIXUHR` setzen) |
| `HAS_RTC` | aus (`Node_settings.h`) | Aktiviert optionalen externen DS3231 (Zeitübernahme beim Start, Rückschreiben nach NTP) |

## 2. Node-Identität, Module und Funk/MQTT

| Flag | Ort | Wirkung |
| --- | --- | --- |
| `HOSTNAME` / `HOST_DISCRIPTION` | `Node_settings.h` | Gerätename (DHCP/mDNS-Hostname) und Titel im WebSocket-Init (`titel1`, `titel2`); dient zugleich als Schutz vor doppelter Node-Definition |
| `MAGICNO` | `Node_settings.h` | Node-Kennung für gespeicherte Konfiguration |
| `MODULE1` … `MODULE6` | `Node_settings.h` | Aktiviert `MODULEx_BEGIN_STATEMENT` in `setup()`, `modulex.loop(now)` in `loop()` sowie WebSocket-`html_init` / `html_info` / `html_update` |
| `MQTT` / `MQTT_ENABLED` | Node-Konfiguration | Aktiviert `mqtt_loop(now)` sowie MQTT-Felder in Sysinfo und WebSocket-Init |
| `RF24GW` / `RF24GW_ENABLED` | Node-Konfiguration | Aktiviert `rf24gw_loop()` sowie RF24-Pin-/Kanalinfos in Sysinfo und WebSocket-Init |

## 3. Hardware, Display, Reset und Plattform

| Flag | Ort | Wirkung |
| --- | --- | --- |
| `ESP32` / `ESP8266` | Build-Target (`platformio.ini`) | Steuert WLAN-API, `configTzTime()` vs. `configTime()`, Heap-/Reset-Abfragen und Verschlüsselungstypen im Scan |
| `CONFIG_IDF_TARGET_ESP32C3` | Build-Target | Aktiviert `applyC3CoolSettings()` (80 MHz CPU, BLE-Speicher freigeben) und `WIFI_POWER_8_5dBm` |
| `USE_DISPLAY` | `Node_settings.h` | Aktiviert Display-Prüfung und GC9A01A-Pinanzeige in `prozess_sysinfo()` |
| `USE_DISPLAY_GC9A01A` / `USE_DISPLAY_ST7796` | `Node_settings.h` | Wählt den TFT-Treiber in `setup()` (`TFT_CS`, `TFT_DC`, `TFT_RST`, `TFT_ROTATION`) |
| `USE_BOOTMESSAGE` | `Node_settings.h` | Aktiviert Boot-Statusmeldungen auf dem Display |
| `USE_RESET_PIN` / `RESET_PIN` | `Node_settings.h` | Taster (`INPUT_PULLUP`): ab `5 s` WLAN-Reset (`wifi_ssid`/`wifi_pass` löschen), ab `10 s` Factory-Reset (`preferences.clear()`) + Neustart |
| `LEDMATRIX_CLK`, `LEDMATRIX_DIN`, `LEDMATRIX_CS`, `LEDMATRIX_DEVICES_X`, `LEDMATRIX_DEVICES_Y` | `Node_settings.h` | SPI-Pins und Kachelanzahl für `USE_ACTOR_LEDMATRIX` / `USE_MATRIX_UHR` |

## 4. Debug- und Log-Flags

| Flag | Ort | Wirkung |
| --- | --- | --- |
| `DEBUG_SERIAL` | `Node_settings.h` | Serielle Diagnose (`115200` Baud) in `setup()`, Heartbeat, `do_wifi_con()`, `wifiManager_init()` und Reset-Taster |
| `DEBUG_SERIAL_WEB` | `Node_settings.h` | Serielle Meldungen für AP-Start, WLAN-Scans und WebSocket-Clients |
| `DEBUG_SERIAL_MODULE` | `Node_settings.h` | Serielle Debug-Ausgaben innerhalb der Module |
| `DO_LOG_SYSTEM`, `DO_LOG_WEB`, `DO_LOG_MODULE` | `Node_settings.h` | Voreinstellungen für die Log-Kategorien im Node |

**Reihenfolge-Regel:** Die `#ifndef`-Defaults für `WIFI_OPTIONAL_RTC_CLOCK`, `WIFI_NO_AP_FALLBACK`, `WIFI_RETRY_INTERVAL_MS` und `NTP_SYNC_INTERVAL_MS` müssen in `config.h` **hinter** `#include "Node_settings.h"` stehen, sonst überschreibt der Default die Node-Einstellung.
