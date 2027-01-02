# ESPNode: Optionaler Offline-Uhr-Betrieb ohne Fallback-AP (`NODE_MATRIXUHR`)

Diese Dokumentation beschreibt den Umbau für Nodes, die **nur bei verfügbarem gespeichertem WLAN** verbinden, regelmäßig per NTP synchronisieren und bei fehlendem WLAN **ohne Access Point (`ESPNode`)** mit der internen RTC (oder optional einem externen DS3231 über `#define HAS_RTC`) weiterlaufen. Alle übrigen Nodes behalten über Precompiler-Defaults ihr unverändertes Standardverhalten.

---

## 1. Precompiler-Steuerung in `Node_settings.h` und `config.h`

### 1.1 Aktivierung im Node-Block (`Node_settings.h`)

Die neuen Flags werden ausschließlich im Block `NODE_MATRIXUHR` gesetzt. Die bestehenden Makronamen `TZ_INFO`, `NTP_SERVER` und `HAS_RTC` bleiben erhalten.

```cpp
#if defined(NODE_MATRIXUHR)
#ifndef HOSTNAME

#undef TZ_INFO
#undef NTP_SERVER
#define TZ_INFO                  "CET-1CEST-2,M3.5.0/02:00:00,M10.5.0/03:00:00"
#define NTP_SERVER               "th.pool.ntp.org"

// Spezielles WLAN-/Uhr-Verhalten nur fuer diesen Node
#define WIFI_OPTIONAL_RTC_CLOCK  1
#define WIFI_NO_AP_FALLBACK      1
#define WIFI_RETRY_INTERVAL_MS   120000UL   // alle 2 Minuten pruefen
#define NTP_SYNC_INTERVAL_MS     3600000UL  // jede Stunde NTP-Abgleich

#define MAGICNO                  12

#define DEBUG_SERIAL_MODULE
#define DEBUG_SERIAL_WEB
#define LEDMATRIX_CLK            4
#define LEDMATRIX_DIN            5
#define LEDMATRIX_CS             6
#define LEDMATRIX_DEVICES_X      4
#define LEDMATRIX_DEVICES_Y      1
//#define HAS_RTC                // einkommentieren, falls externer DS3231 angeschlossen ist
#define USE_ACTOR_LEDMATRIX
#define USE_MATRIX_UHR

#define HOSTNAME                 "Matrixuhr"
#define HOST_DISCRIPTION         "Eine Matrixuhr"

#include "actor_matrix_uhr.h"
#define MODULE1_DEFINITION       Actor_Matrix_Uhr module1;
#define MODULE1_BEGIN_STATEMENT  module1.begin("display", "Anzeige", true, true, true, "Helligkeit", "intensity", 10);

#define DO_LOG_WEB               true
#define DO_LOG_MODULE            true
#define DO_LOG_SYSTEM            true

#else
#error "ERROR: Doppelte Node Definition: Es darf nur ein Node definiert werden!"
#endif
#endif //NODE_MATRIXUHR
```

### 1.2 Globale Defaults in `config.h` (nach `#include "Node_settings.h"`)

Wichtig ist die Position **unterhalb** von `#include "Node_settings.h"`, damit Node-spezifische Werte Vorrang haben und alle anderen Nodes automatisch `0` erben:

```cpp
#include "Node_settings.h"

#ifndef WIFI_OPTIONAL_RTC_CLOCK
#define WIFI_OPTIONAL_RTC_CLOCK  0
#endif // WIFI_OPTIONAL_RTC_CLOCK

#ifndef WIFI_NO_AP_FALLBACK
#define WIFI_NO_AP_FALLBACK      0
#endif // WIFI_NO_AP_FALLBACK

#ifndef WIFI_RETRY_INTERVAL_MS
#define WIFI_RETRY_INTERVAL_MS   120000UL
#endif // WIFI_RETRY_INTERVAL_MS

#ifndef NTP_SYNC_INTERVAL_MS
#define NTP_SYNC_INTERVAL_MS     3600000UL
#endif // NTP_SYNC_INTERVAL_MS
```

| Direktive | Default | Wert bei `NODE_MATRIXUHR` | Wirkung |
| --- | --- | --- | --- |
| `WIFI_OPTIONAL_RTC_CLOCK` | `0` | `1` | Aktiviert Offline-Uhr-Modus, 2-Minuten-Takt, Schnellabbruch bei `!foundBest` und spätes Starten des Webservers |
| `WIFI_NO_AP_FALLBACK` | `0` | `1` | Unterbindet `startAPMode()` (`isAPMode` bleibt `false`, kein AP `ESPNode`) |
| `WIFI_RETRY_INTERVAL_MS` | `120000UL` | `120000UL` | Prüfintervall bei getrenntem WLAN (ersetzt `wifiReconnectInterval = 30000UL`) |
| `NTP_SYNC_INTERVAL_MS` | `3600000UL` | `3600000UL` | Zielintervall für NTP- und optionalen DS3231-Abgleich |
| `HAS_RTC` | aus | optional | Aktiviert Übernahme beim Start und Rückschreiben nach NTP für externen DS3231 |

Hinweis: `DO_TIMESYNC_ONLY` darf für `NODE_MATRIXUHR` **nicht** definiert sein, weil jener Zweig WLAN nach dem Sync per `WiFi.mode(WIFI_OFF)` wieder abschaltet.

---

## 2. Boot- sowie WLAN-Connect- und Reconnect-Prozess

### 2.1 Vergleich: Standard-Node vs. `NODE_MATRIXUHR`

| Phase | Standard-Node (`0`) | `NODE_MATRIXUHR` (`1`) |
| --- | --- | --- |
| Start in `setup()` | `delay(1000)` -> `prefs_init()` -> `wifiManager_init()` | Identisch; zusätzlich setzt `wifiManager_init()` sofort `TZ` (und optional `HAS_RTC`) |
| Erstverbindung | `do_wifi_con()` scannt (ESP32), probiert `WiFi.begin(...)` bis zu `40 * 500 ms` | Bricht auf ESP32 bei `!foundBest` sofort ohne `WiFi.begin(...)` und ohne 20-s-Wartezeit ab |
| WLAN beim Booten da | `ntpSynced = getNTPTime()` (bis zu 10 Versuche), danach Webserver + WS + ElegantOTA | Identisch; zusätzlich optional `syncExternalRtcFromSystemTime()` |
| WLAN beim Booten weg | `startAPMode()` spannt AP `ESPNode` (`192.168.4.1`) + Captive-Portal auf; Module starten nicht (`if (!isAPMode)`) | `isAPMode` bleibt `false`, kein AP; Module (`module1`) starten sofort mit interner RTC |
| Reconnect in `wifiManager_loop()` | Alle `wifiReconnectInterval` (`30000 ms`) Aufruf von `do_wifi_con()` | Alle `WIFI_RETRY_INTERVAL_MS` (`120000 ms`) Aufruf von `do_wifi_con()` |
| Nach spätem Reconnect | Webserver lief bereits (oder Node war im AP-Modus) | `startStaWebServer()` startet WS, Static-Files und ElegantOTA genau einmal (`webServerStarted`) |
| Laufender NTP-Sync | Wenn `!ntpSynced` oder `nowMs - ntpLastCheckTime >= ntpCheckInterval` (`3600000 ms`) | Identisch, Timeout in `getNTPTime()` auf `5000 ms` begrenzt, `timeSyncedFlag` korrigiert |
| WebSocket-Module-Updates | `sendWsMessage(myjson)` bei gesetztem `html_update_set` | `html_update_set` wird immer geleert; `sendWsMessage(myjson)` läuft nur bei `WL_CONNECTED` |

### 2.2 Zeitlicher Ablauf beim Booten

1. `setup()` initialisiert ggf. C3-Stromsparoptionen (`applyC3CoolSettings()`), serielle Konsole und Display.
2. Das Pflicht-`delay(1000)` vor `prefs_init()` bleibt unverändert erhalten, damit `Preferences` sauber gelesen werden (`wifi_ssid`, `wifi_pass`).
3. `wifiManager_init()` setzt `isAPMode = false`, konfiguriert `RESET_PIN` (falls aktiv) und mountet `LittleFS`.
4. Im Uhr-Modus (`WIFI_OPTIONAL_RTC_CLOCK == 1`) werden `setenv("TZ", TZ_INFO, 1)` und `tzset()` sofort ausgeführt; bei `#ifdef HAS_RTC` wird eine gültige DS3231-UTC-Zeit direkt per `settimeofday(...)` übernommen.
5. Ist `wifi_ssid.length() > 0`, ruft `wifiManager_init()` `do_wifi_con()` auf.
6. **Zweig A (`connected == true`):** `wifiStarted = true`, bis zu 10 Versuche `getNTPTime()`, danach `startStaWebServer()` (WebSocket `/ws`, `LittleFS`-Dateien, `ElegantOTA`, `httpServer.begin()`).
7. **Zweig B (`connected == false`):** Bei `WIFI_NO_AP_FALLBACK == 1` wird `startAPMode()` übersprungen; `isAPMode` bleibt `false`, `wifiStarted = false`, und `wifiLastReconnectTry = millis()` startet das 2-Minuten-Intervall.
8. Zurück in `setup()` läuft `if (!isAPMode)` in beiden Zweigen durch und initialisiert `MODULE1_BEGIN_STATEMENT` (`module1.begin(...)`).

### 2.3 Ablauf in `loop()` und `wifiManager_loop(time_t now)`

1. `loop()` aktualisiert bei jedem Durchlauf `time(&now)` und `localtime_r(&now, &timeinfo)` aus der internen System-/RTC-Uhr und ruft `wifiManager_loop(now)` auf.
2. `wifiManager_loop(now)` bereinigt jede Minute WebSocket-Clients (`ws.cleanupClients()`), verarbeitet optionale `wifiScanRequested`-Aufträge, prüft `checkResetButton(nowMs)` und bedient `ElegantOTA.loop()`.
3. Ist `WiFi.status() != WL_CONNECTED`, wird `ntpSynced = false` gesetzt. Sobald `nowMs - wifiLastReconnectTry >= effectiveReconnectInterval` (`120000 ms`) erreicht ist, wird `wifiLastReconnectTry = nowMs` aktualisiert und `do_wifi_con()` ausgeführt.
4. Findet `do_wifi_con()` das gespeicherte Netz nicht (`!foundBest` auf ESP32), kehrt es unmittelbar mit `false` zurück – die Uhr läuft ohne merkbare Pause weiter.
5. Ist das Netz wieder erreichbar und `do_wifi_con()` liefert `true`, setzt der Code `wifiStarted = true`, ruft `startStaWebServer()` auf (einmaliger Start dank `webServerStarted`), synchronisiert per `getNTPTime()` und aktualisiert bei `#ifdef HAS_RTC` den DS3231.
6. Besteht WLAN dauerhaft (`WiFi.status() == WL_CONNECTED`), wird `getNTPTime()` bei `!ntpSynced` oder nach Ablauf von `ntpCheckInterval` erneut aufgerufen.

---

## 3. Anpassungen in `wifimanager.cpp`

### 3.1 `do_wifi_con()`

```cpp
bool do_wifi_con(void) {
  bool retval = false;

#ifdef ESP8266
  WiFi.persistent(false);
  WiFi.scanDelete();
  WiFi.softAPdisconnect(true);
  WiFi.disconnect(false);
  delay(100);
  WiFi.mode(WIFI_STA);
#if WIFI_OPTIONAL_RTC_CLOCK
  WiFi.setAutoReconnect(false);
#else
  WiFi.setAutoReconnect(true);
#endif
  WiFi.hostname(HOSTNAME);
  WiFi.begin(wifi_ssid.c_str(), wifi_pass.c_str());
#elif defined(ESP32)
  WiFi.persistent(false);
  WiFi.scanDelete();
  WiFi.softAPdisconnect(true);
  WiFi.disconnect(false, false);
  delay(100);

  WiFi.mode(WIFI_AP);
  WiFi.setHostname(HOSTNAME);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
#if WIFI_OPTIONAL_RTC_CLOCK
  WiFi.setAutoReconnect(false);
#else
  WiFi.setAutoReconnect(true);
#endif

#if defined(CONFIG_IDF_TARGET_ESP32C3)
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
#endif

  int numberOfNetworks = WiFi.scanNetworks();
  int32_t rssi_max = -999;
  int32_t bestChannel = 0;
  uint8_t bestBssid[6] = {0};
  bool foundBest = false;

  for (int i = 0; i < numberOfNetworks; i++) {
    if (WiFi.SSID(i) == wifi_ssid) {
      if (WiFi.RSSI(i) > rssi_max) {
        rssi_max = WiFi.RSSI(i);
        bestChannel = WiFi.channel(i);
        const uint8_t *bssidPtr = WiFi.BSSID(i);
        if (bssidPtr != nullptr) {
          memcpy(bestBssid, bssidPtr, 6);
          foundBest = true;
        }
      }
    }
  }
  WiFi.scanDelete();

#if WIFI_OPTIONAL_RTC_CLOCK
  if (!foundBest) {
    return false;
  }
#endif

  if (foundBest) {
    WiFi.begin(wifi_ssid.c_str(), wifi_pass.c_str(), bestChannel, bestBssid);
  } else {
    WiFi.begin(wifi_ssid.c_str(), wifi_pass.c_str());
  }

#if defined(CONFIG_IDF_TARGET_ESP32C3)
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
#endif
#endif

  unsigned int i = 0;
  while ((WiFi.status() != WL_CONNECTED) && (i < 40)) {
    delay(500);
    i++;
#if defined(DEBUG_SERIAL)
    Serial.print(".");
#endif
  }
#if defined(DEBUG_SERIAL)
  Serial.println();
  if (WiFi.status() != WL_CONNECTED) {
    Serial.print("WiFi.status() = ");
    Serial.println(WiFi.status());
  }
#endif

  if (WiFi.status() == WL_CONNECTED) {
#if defined(CONFIG_IDF_TARGET_ESP32C3)
    applyC3CoolSettings();
#endif
    retval = true;
  } else {
#if !WIFI_OPTIONAL_RTC_CLOCK
    write2log(LOG_SYSTEM, 1, " ERROR WiFi not connected!");
    write2log(LOG_SYSTEM, 2, "Tested SSID: ", wifi_ssid.c_str());
#endif
    retval = false;
  }
  return retval;
}
```

### 3.2 `startAPMode()` und `getNTPTime()`

```cpp
void startAPMode() {
#if WIFI_NO_AP_FALLBACK
  isAPMode = false;
  return;
#endif
  if (isAPMode) return;
  // ... bestehende AP-Implementierung bleibt unveraendert ...
}

bool getNTPTime() {
#ifdef ESP32
  configTzTime(TZ_INFO, ntp_server);
#else
  configTime(TZ_INFO, ntp_server);
#endif
#if WIFI_OPTIONAL_RTC_CLOCK
  const uint32_t ntpTimeoutMs = 5000UL;
#else
  const uint32_t ntpTimeoutMs = 30000UL;
#endif
  uint32_t start = millis();
  do {
    time(&now);
    localtime_r(&now, &timeinfo);
    delay(10);
  } while (((millis() - start) <= ntpTimeoutMs) && (timeinfo.tm_year < (2016 - 1900)));

  if (timeinfo.tm_year <= (2016 - 1900)) {
    timeSyncedFlag = false;
    return false;
  }
  timeSyncedFlag = true;
  return true;
}
```

### 3.3 `startStaWebServer()` und `wifiManager_init()`

```cpp
static void startStaWebServer() {
  if (webServerStarted) {
    return;
  }
  initWebSocket();
  write2log(LOG_WEB, 1, "initWebsocket ok");
  httpServer.serveStatic("/", LittleFS, "/").setDefaultFile("index.html").setCacheControl("max-age=3600");
  write2log(LOG_WEB, 1, "Webserver static files ok");
  ElegantOTA.begin(&httpServer);
  write2log(LOG_WEB, 1, "Webserver ElegantOTA ok");
  httpServer.begin();
  webServerStarted = true;
  write2log(LOG_WEB, 1, "Webserver .begin() ok");
}
```

In `wifiManager_init()` wird vor `do_wifi_con()` bei `WIFI_OPTIONAL_RTC_CLOCK == 1` die Zeitzone gesetzt, im Erfolgsfall `startStaWebServer()` aufgerufen und im Fehlerfall bei `WIFI_NO_AP_FALLBACK == 1` ohne `startAPMode()` fortgefahren (`isAPMode = false; wifiStarted = false; wifiLastReconnectTry = millis();`).

### 3.4 Kernänderungen in `wifiManager_loop(time_t now)`

```cpp
#if WIFI_OPTIONAL_RTC_CLOCK
  const unsigned long effectiveReconnectInterval = WIFI_RETRY_INTERVAL_MS;
#else
  const unsigned long effectiveReconnectInterval = wifiReconnectInterval;
#endif

  if (WiFi.status() != WL_CONNECTED) {
    ntpSynced = false;
    if (nowMs - wifiLastReconnectTry >= effectiveReconnectInterval) {
      wifiLastReconnectTry = nowMs;
      if (do_wifi_con()) {
#if WIFI_OPTIONAL_RTC_CLOCK
        wifiStarted = true;
        startStaWebServer();
#endif
        ntpSynced = getNTPTime();
        if (ntpSynced) {
          ntpLastCheckTime = nowMs;
#if WIFI_OPTIONAL_RTC_CLOCK && defined(HAS_RTC)
          syncExternalRtcFromSystemTime();
#endif
        }
      }
    }
  } else if (!ntpSynced || (nowMs - ntpLastCheckTime >= ntpCheckInterval)) {
    ntpSynced = getNTPTime();
    ntpLastCheckTime = nowMs;
#if WIFI_OPTIONAL_RTC_CLOCK && defined(HAS_RTC)
    if (ntpSynced) {
      syncExternalRtcFromSystemTime();
    }
#endif
  }
```

Am Ende von `wifiManager_loop()` wird `sendWsMessage(myjson)` im Uhr-Modus mit `if (WiFi.status() == WL_CONNECTED)` geklammert.

---

## 4. Verhalten in `setup()` / `loop()` und Checkliste

* `setup()` und `loop()` behalten ihre Originalaufrufe (`wifiManager_init()` und `wifiManager_loop(now)`).
* Falls auf einem Uhr-Node zusätzlich `MQTT` oder `RF24GW` aktiviert ist, werden `mqtt_loop(now)` und `rf24gw_loop()` mit `if (WiFi.status() == WL_CONNECTED)` geklammert.
* In der stündlichen Statuszeile in `loop()` kann bei getrenntem WLAN `Wifi: offline` statt leerer SSID-/Kanalangaben geloggt werden.
* Die interne ESP-RTC läuft über Soft-Resets und im Dauerbetrieb weiter; bei komplettem Stromausfall erhält erst ein externer DS3231 (`#define HAS_RTC`) die Uhrzeit.
* **Prüfliste vor dem Flashen:**
  * `TZ_INFO` in `NODE_MATRIXUHR` prüfen (`"CET-1CEST-2,M3.5.0/02:00:00,M10.5.0/03:00:00"` vs. `"WIB-7"` für UTC+7).
  * `DO_TIMESYNC_ONLY` ist nicht gesetzt.
  * Defaults in `config.h` stehen **nach** `#include "Node_settings.h"`.
  * Test 1: Router an -> Node verbindet, synct NTP, startet Webserver (`/ws` und ElegantOTA erreichbar).
  * Test 2: Router aus beim Booten -> kein AP `ESPNode`, `module1` läuft sofort an, alle 2 Minuten kurzer Reconnect-Check.
  * Test 3: Router später wieder einschalten -> Verbindung innerhalb von maximal 2 Minuten, NTP-Sync und Webserver starten automatisch.
