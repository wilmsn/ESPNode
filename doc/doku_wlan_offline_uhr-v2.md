# ESPNode: Optionaler Offline-Uhr-Betrieb mit bedingtem AP-Fallback (`NODE_MATRIXUHR`, v2)

Diese Dokumentation beschreibt den finalen Umbau für Nodes mit `WIFI_OPTIONAL_RTC_CLOCK = 1` und `WIFI_NO_AP_FALLBACK = 1`:

* **Keine WLAN-Zugangsdaten gespeichert (`wifi_ssid.length() == 0`):** Der Node spannt immer den Access Point `ESPNode` (`192.168.4.1`) mit Captive-Portal auf (Erstinbetriebnahme, nach `MAGICNO`-Factory-Reset oder nach `RESET_PIN`-WLAN-Reset).
* **WLAN-Zugangsdaten gespeichert (`wifi_ssid.length() > 0`), aber Netz nicht in Reichweite:** Es wird **kein** Access Point aufgespannt; `isAPMode` bleibt `false`, die Uhr startet sofort mit interner RTC (oder optional DS3231 über `#define HAS_RTC`) und prüft alle 2 Minuten auf das bekannte WLAN.

---

## 1. Precompiler-Steuerung in `Node_settings.h` und `config.h`

```cpp
// In Node_settings.h unter #if defined(NODE_MATRIXUHR)
#define WIFI_OPTIONAL_RTC_CLOCK  1
#define WIFI_NO_AP_FALLBACK      1
#define WIFI_RETRY_INTERVAL_MS   120000UL   // alle 2 Minuten pruefen
#define NTP_SYNC_INTERVAL_MS     3600000UL  // jede Stunde NTP-Abgleich
```

```cpp
// In config.h direkt NACH #include "Node_settings.h"
#ifndef WIFI_OPTIONAL_RTC_CLOCK
#define WIFI_OPTIONAL_RTC_CLOCK  0
#endif
#ifndef WIFI_NO_AP_FALLBACK
#define WIFI_NO_AP_FALLBACK      0
#endif
#ifndef WIFI_RETRY_INTERVAL_MS
#define WIFI_RETRY_INTERVAL_MS   120000UL
#endif
#ifndef NTP_SYNC_INTERVAL_MS
#define NTP_SYNC_INTERVAL_MS     3600000UL
#endif
```

---

## 2. Boot-, WLAN-Connect-, AP- und Reconnect-Logik

| Situation beim Booten / im Betrieb | `wifi_ssid.length()` | AP `ESPNode`? | Verhalten |
| --- | --- | --- | --- |
| Frischer Flash / nach `MAGICNO`-Reset / 5 s `RESET_PIN` | `0` | **Ja** | `startAPMode()` öffnet AP + Captive-Portal zur Einrichtung |
| Router beim Booten erreichbar | `> 0` | Nein | STA-Connect, NTP-Sync, `startStaWebServer()`, `module1` startet |
| Router beim Booten aus / außer Reichweite | `> 0` | **Nein** | `isAPMode = false`, `module1` startet sofort mit RTC, Scan alle `120 s` |
| Router später wieder eingeschaltet | `> 0` | Nein | Connect nach max. `120 s`, `startStaWebServer()`, NTP- (und ggf. RTC-)Sync |

---

## 3. Finale Funktionen in `wifimanager.cpp`

### 3.1 `startAPMode()` und `getNTPTime()`

```cpp
void startAPMode() {
#if WIFI_NO_AP_FALLBACK
  if (wifi_ssid.length() > 0) {
    isAPMode = false;
    return;
  }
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

### 3.2 `startStaWebServer()` und `wifiManager_init()`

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

void wifiManager_init() {
  isAPMode = false;
  if (webServerStarted) return;
#ifdef USE_RESET_PIN
  resetPressStart = 0;
  resetHold4seconds = 0;
  pinMode(resetButtonPin, INPUT_PULLUP);
#endif
  if (!LittleFS.begin()) {
    write2log(LOG_CRITICAL, 1, "FEHLER: LittleFS konnte nicht gemountet werden!");
    ESP.restart();
  }
#if WIFI_OPTIONAL_RTC_CLOCK
  setenv("TZ", TZ_INFO, 1);
  tzset();
  #ifdef HAS_RTC
    initExternalRtcToSystemTime();
  #endif
#endif

  const bool hasCredentials = (wifi_ssid.length() > 0);
  bool connected = hasCredentials ? do_wifi_con() : false;

  if (connected) {
    isAPMode = false;
    wifiStarted = true;
    unsigned char i = 0;
    do {
      ntpSynced = getNTPTime();
      delay(100);
      i++;
    } while (!ntpSynced && i < 10);
    if (ntpSynced) {
      ntpLastCheckTime = millis();
#if WIFI_OPTIONAL_RTC_CLOCK && defined(HAS_RTC)
      syncExternalRtcFromSystemTime();
#endif
    }
    startStaWebServer();
  } else {
#if WIFI_NO_AP_FALLBACK
    if (hasCredentials) {
      isAPMode = false;
      wifiStarted = false;
      wifiLastReconnectTry = millis();
    } else {
      startAPMode();
    }
#else
    startAPMode();
#endif
  }
}
```

### 3.3 Reconnect und WebSocket-Schutz in `wifiManager_loop(time_t now)`

* Reconnect läuft nur bei `wifi_ssid.length() > 0 && (nowMs - wifiLastReconnectTry >= effectiveReconnectInterval)`.
* Nach erfolgreichem späterem `do_wifi_con()` werden `wifiStarted = true`, `startStaWebServer()`, `getNTPTime()` und optional `syncExternalRtcFromSystemTime()` ausgeführt.
* `sendWsMessage(myjson)` für Modul-Updates wird unter `#if WIFI_OPTIONAL_RTC_CLOCK` nur bei `WiFi.status() == WL_CONNECTED` aufgerufen.
