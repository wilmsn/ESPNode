#include "common.h"
#include "json_cmd_decoder.h"
#include <algorithm>
#include <vector>

// Konfiguration
static const char* apSSID = "ESPNode";
static const unsigned long checkInterval = 120000; // Alle 2 Minuten (120.000 ms)

// Zeitmanagement
/// @brief Der NTP Server
//const char* ntp_server = NTP_SERVER;
/// @brief TimeZone Info
//const char* tz_info = TZ_INFO;
// NTP & Zeitzone (Deutschland inkl. Sommer-/Winterzeit)
//static const char* ntpServer = "de.pool.ntp.org";
//static const char* timeZone  = "CET-1CEST,M3.5.0,M10.5.0/3";
const char* ntp_server = NTP_SERVER;

// Interne Objekte & Statusvariablen

/// @brief Create AsyncWebServer object on port 80
AsyncWebServer httpServer(80);
/// @brief Ein Server für die Websockets
AsyncWebSocket ws("/ws");

DNSServer dnsServer;

// WiFi
String wifi_ssid;
String wifi_pass;
String tz_info = TZ_INFO;

bool timeSyncedFlag = false;
bool wifiStarted = false;
bool isAPMode = false;
bool webServerStarted = false;
bool ntpSynced = false;
volatile bool wifiScanRequested = false;

unsigned long wifiLastReconnectTry = 0;
const unsigned long wifiReconnectInterval = 30000UL;   // 30 Sekunden
unsigned long ntpLastCheckTime = 0;
const unsigned long ntpCheckInterval = 3600000UL;      // 1 Stunde
unsigned long wsLastCleanUpTime = 0;
const unsigned long wsCleanUpInterval = 60000UL;       // 1 Minute

#ifdef USE_RESET_PIN
static const int resetButtonPin = RESET_PIN;
bool resetPressed = false;
unsigned long resetPressStart = 0;
const unsigned long resetHold4wifiReset = 5000UL;      // 5 Sekunden
const unsigned long resetHold4factoryReset = 10000UL;  // 10 Sekunden
unsigned long resetHold4seconds = 0;
#endif

void checkResetButton(unsigned long nowMs) {
#ifdef USE_RESET_PIN
  if (digitalRead(RESET_PIN) == LOW) {
    if (!resetPressed) {
      resetPressed = true;
      resetPressStart = nowMs;
      resetHold4seconds = 0;
#ifdef DEBUG_SERIAL
      Serial.println("Reset-Button gedrückt");
#endif
    }

    unsigned long heldMs = nowMs - resetPressStart;
    unsigned long heldSec = heldMs / 1000UL;

    if (heldMs >= resetHold4factoryReset) {
 //     digitalWrite(LED_BUILTIN,  HIGH);
    } else if (heldMs >= resetHold4wifiReset) {
      bool ledState = ((heldMs / 250UL) % 2UL) == 0UL;
 //     digitalWrite(LED_BUILTIN, ledState ? HIGH : LOW);
    }

    if (heldMs >= resetHold4wifiReset && resetHold4seconds != heldSec) {
      resetHold4seconds = heldSec;
#ifdef DEBUG_SERIAL
      Serial.print("Reset-Button (GPIO "); Serial.print(RESET_PIN); Serial.print(") gedrückt seit: ");
      Serial.print(resetHold4seconds);
      Serial.println(" Sekunden");
      if (heldMs >= resetHold4factoryReset) {
        Serial.println("Factory Reset bereit...");
      } else {
        Serial.println("WLAN-Reset bereit...");
      }
#endif
    }
  } else if (resetPressed) {
    unsigned long heldMs = nowMs - resetPressStart;
//    digitalWrite(LED_BUILTIN, LED_OFF);

    if (heldMs >= resetHold4factoryReset) {
#ifdef DEBUG_SERIAL
      Serial.println("Reset-Button lang gedrückt: Factory Reset ...");
#endif
#ifdef USE_BOOTMESSAGE
      bootMessage(2, "Restarting", true);
#endif
      preferences.begin("settings", false);
      preferences.clear();
      preferences.end();
#ifdef ESP8266
      WiFi.disconnect(false);
#else
      WiFi.mode(WIFI_STA);
      WiFi.disconnect(false, true);
#endif
      rebootflag = true;
    } else if (heldMs >= resetHold4wifiReset) {
#ifdef DEBUG_SERIAL
      Serial.println("Reset-Button mittel gedrückt: lösche WLAN-Daten und starte neu...");
#endif
#ifdef USE_BOOTMESSAGE
      bootMessage(2, "WiFi Reset", true);
#endif
      preferences.begin("settings", false);
      preferences.remove("wifi_ssid");
      preferences.remove("wifi_pass");
      preferences.end();
#ifdef ESP8266
      WiFi.disconnect(false);
#else
      WiFi.mode(WIFI_STA);
      WiFi.disconnect(false, true);
#endif
      rebootflag = true;
    }

    resetPressed = false;
    resetPressStart = 0;
    resetHold4seconds = 0;
  }
#endif
}
#if defined(CONFIG_IDF_TARGET_ESP32C3)

void applyC3CoolSettings() {
  static bool btReleased = false;

  setCpuFrequencyMhz(80);
  if (WiFi.getMode() != WIFI_MODE_NULL) {
    WiFi.setSleep(true);
    esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
  }

  if (!btReleased) {
    esp_bt_controller_status_t st = esp_bt_controller_get_status();
    if (st == ESP_BT_CONTROLLER_STATUS_ENABLED) {
      esp_bt_controller_disable();
      st = esp_bt_controller_get_status();
    }
    if (st == ESP_BT_CONTROLLER_STATUS_INITED) {
      esp_bt_controller_deinit();
    }
    esp_bt_controller_mem_release(ESP_BT_MODE_BLE);
    btReleased = true;
  }
}
#endif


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

  // Wichtig fuer ESP32 / ESP32-S3 / ESP32-C3, sonst wird der Hostname nicht gesetzt!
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

  // ... Give ESP up to 20 seconds to connect to station.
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

void initWebSocket() {
  ws.onEvent(ws_onEvent);
  httpServer.addHandler(&ws);
}

void sendWsMessage(String& myMsg) {
  ws.textAll(myMsg);
  write2log(LOG_WEB,1,myMsg.c_str());
}

void sendApPage(AsyncWebServerRequest *request) {
  if (LittleFS.exists("/ap.html.gz")) {
    AsyncWebServerResponse *response = request->beginResponse(LittleFS, "/ap.html.gz", "text/html");
    response->addHeader("Content-Encoding", "gzip");
    request->send(response);
  } else if (LittleFS.exists("/ap.html")) {
    request->send(LittleFS, "/ap.html", "text/html");
  } else {
    request->send(500, "text/plain", "Fehler: /ap.html(.gz) nicht im LittleFS gefunden!");
  }
}

void startAPMode() {
#if WIFI_NO_AP_FALLBACK
  if (wifi_ssid.length() > 0) {
    isAPMode = false;
    return;
  }
#endif
  if (isAPMode) return;
#ifdef DEBUG_SERIAL_WEB
  Serial.println("Starte AP & Captive Portal...");
#endif

#ifdef ESP8266
  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);
  WiFi.disconnect(false);
  delay(100);
  WiFi.mode(WIFI_AP_STA);
#else
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP_STA);
  WiFi.setAutoReconnect(false);
  WiFi.disconnect(false, false);
  WiFi.setSleep(false);
  delay(100);
#endif

  bool apOk = WiFi.softAP(apSSID, nullptr, 1, 0, 4);
  delay(100);

  IPAddress apIP(192, 168, 4, 1);
  bool cfgOk = WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));

#if defined(CONFIG_IDF_TARGET_ESP32C3)
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
#endif

  dnsServer.start(53, "*", WiFi.softAPIP());
  isAPMode = true;
  Serial.printf("AP gestartet (ok=%d, cfg=%d, ch=%d, ssid='%s'). IP: %s\n",
                apOk,
                cfgOk,
                WiFi.channel(),
                String(apSSID).c_str(),
                WiFi.softAPIP().toString().c_str());

  initWebSocket();
  Serial.println("#1 Init Websocket");
  write2log(LOG_WEB, 1, "initWebsocket ok");

  httpServer.on("/", HTTP_GET, sendApPage);
  httpServer.on("/ap.html", HTTP_GET, sendApPage);
  httpServer.serveStatic("/", LittleFS, "/");
  httpServer.onNotFound([](AsyncWebServerRequest *request) {
    request->redirect("http://" + WiFi.softAPIP().toString() + "/");
  });

  httpServer.begin();
  Serial.println("#2 Webserver started");
  webServerStarted = true;
}

bool getNTPTime() {
#ifdef ESP32
  configTzTime(tz_info.c_str(), ntp_server);
#else
  configTime(tz_info.c_str(), ntp_server);
#endif
  // Zeitzone einstellen https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv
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

void prozess_wifiscan() {
#if defined(DEBUG_SERIAL_WEB)
  Serial.println("wifiscan vorgemerkt");
#endif
  wifiScanRequested = true;
}

#include <algorithm>
#include <vector>

void prozess_wifishow(size_t maxNetworks, bool deduplicateSsid) {
  String myjson;
  int numberOfNetworks = WiFi.scanComplete();
  if (numberOfNetworks == -1) {
    myjson = String("{\"wifi_network\":\"Scan not finished\"}");
    Serial.println(myjson);
    sendWsMessage(myjson);
    return;
  }
  if (numberOfNetworks == -2) {
    myjson = String("{\"wifi_network\":\"Scan not started\"}");
    Serial.println(myjson);
    sendWsMessage(myjson);
    return;
  }

  std::vector<int> indices;
  indices.reserve(numberOfNetworks);
  for (int i = 0; i < numberOfNetworks; i++) {
    if (WiFi.SSID(i).length() == 0) continue;
    indices.push_back(i);
  }

  // Absteigend nach RSSI sortieren (-42 dBm ist staerker als -78 dBm)
  std::sort(indices.begin(), indices.end(), [](int a, int b) {
    return WiFi.RSSI(a) > WiFi.RSSI(b);
  });

  myjson.reserve(512);
  myjson = "{\"wifi_networks\":[";

  size_t added = 0;
  std::vector<String> seenSsids;
  for (int i : indices) {
    if (added >= maxNetworks) break;

    String ssid = WiFi.SSID(i);
    if (deduplicateSsid) {
      bool alreadySeen = false;
      for (const auto& s : seenSsids) {
        if (s == ssid) {
          alreadySeen = true;
          break;
        }
      }
      if (alreadySeen) continue;
      seenSsids.push_back(ssid);
    }

    if (added > 0) myjson += ',';
    myjson += '"';
    myjson += sanitizeJsonSsid(ssid);
    myjson += ' ';
    myjson += WiFi.BSSIDstr(i);
    myjson += ", Ch:";
    myjson += String(WiFi.channel(i));
    myjson += " (";
    myjson += String(WiFi.RSSI(i));
    myjson += " dBm ";
#ifdef ESP32
    switch (WiFi.encryptionType(i)) {
      case WIFI_AUTH_OPEN:            myjson += "open"; break;
      case WIFI_AUTH_WEP:             myjson += "WEP"; break;
      case WIFI_AUTH_WPA_PSK:         myjson += "WPA PSK"; break;
      case WIFI_AUTH_WPA2_PSK:        myjson += "WPA2 PSK"; break;
      case WIFI_AUTH_WPA_WPA2_PSK:    myjson += "WPA WPA2 PSK"; break;
      case WIFI_AUTH_WPA2_ENTERPRISE: myjson += "WPA2 Enterprise"; break;
      case WIFI_AUTH_WPA3_PSK:        myjson += "WPA3 PSK"; break;
      case WIFI_AUTH_WPA2_WPA3_PSK:   myjson += "WPA2 WPA3 PSK"; break;
      case WIFI_AUTH_WAPI_PSK:        myjson += "WAPI PSK"; break;
      default:                        myjson += "unknown"; break;
    }
#elif defined(ESP8266)
    switch (WiFi.encryptionType(i)) {
      case ENC_TYPE_NONE: myjson += "open"; break;
      case ENC_TYPE_WEP:  myjson += "WEP"; break;
      case ENC_TYPE_TKIP: myjson += "WPA PSK"; break;
      case ENC_TYPE_CCMP: myjson += "WPA2 PSK"; break;
      case ENC_TYPE_AUTO: myjson += "WPA/WPA2 auto"; break;
      default:            myjson += "unknown"; break;
    }
#endif
    myjson += ")\"";
    added++;
  }
  myjson += "]}";

  Serial.println(myjson);
  sendWsMessage(myjson);
  WiFi.scanDelete();
}

String sanitizeJsonSsid(const String &in) {
  String out;
  for (size_t i = 0; i < in.length(); i++) {
    uint8_t c = (uint8_t)in[i];
    if (c == '"' || c == '\\') {
      out += '\\';
      out += (char)c;
    } else if (c >= 0x20 && c <= 0x7E) {
      out += (char)c;
    } else {
      out += '?';
    }
  }
  return out;
}

void prozess_wifishow() {
  String myjson;
  int numberOfNetworks = WiFi.scanComplete();
  if (numberOfNetworks == -1) {
    myjson = String("{\"wifi_network\":\"Scan not finished\"}");
    Serial.println(myjson);
    sendWsMessage(myjson);
    return;
  }
  if (numberOfNetworks == -2) {
    myjson = String("{\"wifi_network\":\"Scan not started\"}");
    Serial.println(myjson);
    sendWsMessage(myjson);
    return;
  }

  myjson = "{\"wifi_networks\":[";
  for (int i = 0; i < numberOfNetworks; i++) {
    if (i > 0) myjson += ",";
    myjson += "\"";
    myjson += sanitizeJsonSsid(WiFi.SSID(i));
    myjson += " ";
    myjson += WiFi.BSSIDstr(i);
    myjson += ", Ch:";
    myjson += String(WiFi.channel(i));
    myjson += " (";
    myjson += String(WiFi.RSSI(i));
    myjson += " dBm ";
#ifdef ESP32
    switch (WiFi.encryptionType(i)) {
      case WIFI_AUTH_OPEN:            myjson += "open"; break;
      case WIFI_AUTH_WEP:             myjson += "WEP"; break;
      case WIFI_AUTH_WPA_PSK:         myjson += "WPA PSK"; break;
      case WIFI_AUTH_WPA2_PSK:        myjson += "WPA2 PSK"; break;
      case WIFI_AUTH_WPA_WPA2_PSK:    myjson += "WPA WPA2 PSK"; break;
      case WIFI_AUTH_WPA2_ENTERPRISE: myjson += "WPA2 Enterprise"; break;
      case WIFI_AUTH_WPA3_PSK:        myjson += "WPA3 PSK"; break;
      case WIFI_AUTH_WPA2_WPA3_PSK:   myjson += "WPA2 WPA3 PSK"; break;
      case WIFI_AUTH_WAPI_PSK:        myjson += "WAPI PSK"; break;
      default:                        myjson += "unknown"; break;
    }
#endif
    myjson += ")\"";
  }
  myjson += "]}";

  Serial.println(myjson);
  sendWsMessage(myjson);
  WiFi.scanDelete();
}

void prozess_sysinfo() {
  String myjson;
  bool setComma = false;
// Daten für Sysinfo
// Teil 1
      uint32_t free;
      uint32_t max;
      uint8_t frag;
#ifdef ESP8266      
      FSInfo fs_info;
      LittleFS.info(fs_info);
      uint32_t file_system_size = fs_info.totalBytes;
#endif
 #ifdef ESP32
      free = ESP.getFreeHeap();
      max = ESP.getMaxAllocHeap();
#else
      ESP.getHeapStats(&free, &max, &frag);
#endif
      myjson = String("{") +
               String("\"tab_head_host\":\"Host\"") + 
#ifdef ESP32
               String(",\"tab_line1_host\":\"Hostname:#") + String(HOSTNAME) + String("\"") +
               String(",\"tab_line2_host\":\"Platform:#") + String(ESP.getChipModel()) + String("\"") +
               String(",\"tab_line3_host\":\"Cores:#") + String(ESP.getChipCores()) + String("\"") +
               String(",\"tab_line4_host\":\"PSRamSize:#") + String((float)ESP.getPsramSize()/1024.0) + String(" KB\"") +
               String(",\"tab_line5_host\":\"PsRamFree:#") + String((float)ESP.getFreePsram()/1024.0) + String(" KB\"") +
#else
               String(",\"tab_line1_host\":\"Hostname:#") + WiFi.hostname() + String("\"") +
               String(",\"tab_line2_host\":\"Platform:#ESP8266\"") +
               String(",\"tab_line3_host\":\"Cores:#1\"") +
#endif
               String(",\"tab_line6_host\":\"CpuFreq:#") + String((int)(F_CPU / 1000000)) + String(" Mhz\"") +
               String(",\"tab_line7_host\":\"FlashSize:#") + String((int)(ESP.getFlashChipSize()/1024/1024)) + String(" MB \"") +
               String(",\"tab_line8_host\":\"FlashFreq:#") + String((int)(ESP.getFlashChipSpeed() / 1000000)) + String(" Mhz\"") +
               String(",\"tab_line9_host\":\"Sketchsize:#") + String(ESP.getSketchSize() / 1024.0) + String(" kB\"") +
               String(",\"tab_line10_host\":\"Heap_free:#") + String((float)free / 1024.0) + String(" kB\"") +
               String(",\"tab_line11_host\":\"Heap_max:#") + String((float)max / 1024.0) + String(" kB\"") +
#ifdef ESP8266
               String(",\"tab_line12_host\":\"Heap_frag:#") + String((float)frag / 1024.0) + String("%\"") +
               String(",\"tab_line13_host\":\"LittleFS size:#") + String(file_system_size/1024) + String(" kB\"") + 
#endif
               String(",\"tab_line14_host\":\"ResetReason:#");
#ifdef ESP32
               String resetreason;
               getResetReason(resetreason);
               myjson += resetreason +
#else
               myjson += ESP.getResetReason() + 
#endif
               String("\"") + 
#ifdef ESP8266
               String(",\"tab_line15_host\":\"BootMode:#") + String(ESP.getBootMode()) + String("\"") +
               String(",\"tab_line16_host\":\"Vcc:#") + String(ESP.getVcc() / 1000.0) + String(" V\"") +
#endif
               String(",\"tab_line17_host\":\"Uptime:#") + String(uptime.uptimestr()) + String("\"") +
#ifdef ESP32
               String(",\"tab_line20_host\":\"MBTemp:#") + String(temperatureRead()) + String(" °C\"") +
#endif
               String("}");
      Serial.println(myjson);
      sendWsMessage(myjson);

// Teil 2
      myjson = String("{") +
               String("\"tab_head_network\":\"Network\"") + 
               String(",\"tab_line1_network\":\"IP:#") + WiFi.localIP().toString() + String("\"") +
               String(",\"tab_line2_network\":\"Mask:#") + WiFi.subnetMask().toString() + String("\"") +
               String(",\"tab_line3_network\":\"MAC:#") + WiFi.macAddress() + String("\"") +
               String(",\"tab_line4_network\":\"GW-IP:#") + WiFi.gatewayIP().toString() + String("\"") +
               String(",\"tab_line5_network\":\"DNS-IP:#") + WiFi.dnsIP().toString() + String("\"") +
               String(",\"tab_line6_network\":\"SSID:#") + WiFi.SSID() + String("<br>(") + String(rssi) + String(" dBm / ") + String(rssi_quality) + String(" %)\"") +
               String(",\"tab_line7_network\":\"Channel:#") + String(WiFi.channel()) + String("\"") +
               String(",\"tab_line8_network\":\"BSSID:#") + WiFi.BSSIDstr() + String("\"") +

               String(",\"tab_head_buildsys\":\"Build System\"") + 
#ifdef ESP32
               String(",\"tab_line1_buildsys\":\"CoreVer:#") + String(ESP_ARDUINO_VERSION_MAJOR) + String(".") + String(ESP_ARDUINO_VERSION_MINOR) + String(".") + String(ESP_ARDUINO_VERSION_PATCH) + String("\"") +
#else
               String(",\"tab_line1_buildsys\":\"CoreVer:#") + String(ESP.getCoreVersion()) + String("\"") +
#endif
               String(",\"tab_line2_buildsys\":\"SdkVer:#") + String(ESP.getSdkVersion()) + String("\"") +
               String(",\"tab_line3_buildsys\":\"IdeVer:#") + String(ARDUINO) + String("\"") +
               String(",\"tab_line4_buildsys\":\"SW:#") + String(SWVERSION) + String(" (") + String(__DATE__) + String(")\"") +
               String(",\"tab_line5_buildsys\":\"HTML\"") +
               String("}");
      Serial.println(myjson);
      sendWsMessage(myjson);
// Teil 3
      myjson = "{";
#if defined(MQTT_ENABLED)
      myjson += String("\"mqttserver\":\"") + mqtt_server + String("\"") +
                String(",\"mqttclient\":\"") + mqtt_client + String("\"") +
                String(",\"mqtttopicp2\":\"") + mqtt_topic_part2 + String("\"");
#endif
#if defined(RF24GW_ENABLED)
      if (myjson.length() > 10) myjson += String(",");
      myjson += String("\"tab_head_rf24gw\":\"RF24 Gateway\"") +
                String(",\"tab_line1_rf24gw\":\"RF24HUB-Server:#") + rf24gw_hub_server + String("\"") +
                String(",\"tab_line2_rf24gw\":\"RF24HUB-Port:#") + String(rf24gw_hub_port) + String("\"") +
                String(",\"tab_line3_rf24gw\":\"RF24GW-Port:#") + String(rf24gw_gw_port) + String("\"") +
                String(",\"tab_line4_rf24gw\":\"RF24GW-No:#") + String(rf24gw_gw_no) + String("\"") +
                String(",\"tab_head_nrf24l01\":\"Modul Nrf24L01\"") +
                String(",\"tab_line1_nrf24l01\":\"MOSI:#GPIO: ") + String(RF24_RADIO_MOSI_PIN) + String("\"") +
                String(",\"tab_line2_nrf24l01\":\"MISO:#GPIO: ") + String(RF24_RADIO_MISO_PIN) + String("\"") +
                String(",\"tab_line3_nrf24l01\":\"SCK:#GPIO: ") + String(RF24_RADIO_SCK_PIN) + String("\"") +
                String(",\"tab_line4_nrf24l01\":\"CE:#GPIO: ") + String(RF24_RADIO_CE_PIN) + String("\"") +
                String(",\"tab_line5_nrf24l01\":\"CSN:#GPIO: ") + String(RF24_RADIO_CSN_PIN) + String("\"") +
                String(",\"tab_line6_nrf24l01\":\"Channel:# ") + String(RF24_CHANNEL) + String("\"") +
                String(",\"tab_line7_nrf24l01\":\"Speed:# ") + String(RF24_SPEED_STR) + String("\"");
#endif
#ifdef USE_DISPLAY
      if (myjson.length() > 10) myjson += String(",");    
      myjson += String("\"tab_head_display\":\"Display: GC9A01A\"") +
                String(",\"tab_line1_display\":\"SCK:#GPIO: ") + String(TFT_SCK)+ String("\"") +
                String(",\"tab_line2_display\":\"MOSI:#GPIO: ") + String(TFT_MOSI)+ String("\"") +
                String(",\"tab_line3_display\":\"CS:#GPIO: ") + String(TFT_CS)+ String("\"") +
                String(",\"tab_line4_display\":\"DC:#GPIO: ") + String(TFT_DC)+ String("\"") +
                String(",\"tab_line5_display\":\"RST:#GPIO: ") + String(TFT_RST)+ String("\"");
#endif
#if defined(MQTT_ENABLED) || defined(RF24GW_ENABLED) || defined(USE_DISPLAY)
      myjson += String("}");
      sendWsMessage(myjson);
#endif
      myjson = String("{");
#ifdef MODULE1
      if (module1.html_info_set) {
        module1.html_info(myjson);
        setComma = true;
      }
#ifdef MODULE2
      if (module2.html_info_set) {
        if (setComma) {
          myjson += String(",");
          setComma = false;
        }
        module2.html_info(myjson);
        setComma = true;
      }
#ifdef MODULE3
      if (module3.html_info_set) {
        if (setComma) {
          myjson += String(",");
          setComma = false;
        }
        module3.html_info(myjson);
        setComma = true;
      }
#ifdef MODULE4
      if (module4.html_info_set) {
        if (setComma) {
          myjson += String(",");
          setComma = false;
        }
        module4.html_info(myjson);
        setComma = true;
      }
#ifdef MODULE5
      if (module5.html_info_set) {
        if (setComma) {
          myjson += String(",");
          setComma = false;
        }
        module5.html_info(myjson);
        setComma = true;
      }
#ifdef MODULE6
      if (module6.html_info_set) {
        if (setComma) {
          myjson += String(",");
          setComma = false;
        }
        module6.html_info(myjson);
        setComma = true;
      }
#endif
#endif
#endif
#endif
#endif
#endif
  myjson += String("}");
  sendWsMessage(myjson);
}

void handleWebSocketMessage(void *arg, uint8_t *data, size_t len) {
  AwsFrameInfo *info = (AwsFrameInfo *)arg;
  if (!(info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT)) return;

  data[len] = 0;
  String mycmd = (char *)data;
  mycmd.trim();

  if (mycmd.startsWith("{")) {
    espnode_json::decodeJsonCommands(
        mycmd.c_str(),
        mycmd.length(),
        [](const char *cmd, const char *val) {
          if (cmd && cmd[0] != '\0') {
            dispatchWsCmd(String(cmd), String(val ? val : ""));
          }
        });
    return;
  }

  int pos1 = mycmd.indexOf(":");
  int pos2 = mycmd.indexOf("=");
  int pos = (pos2 > 0) ? pos2 : pos1;
  if (pos > 0) {
    dispatchWsCmd(mycmd.substring(0, pos), mycmd.substring(pos + 1));
  }
}

void handleWebSocketInit(void *arg, uint8_t *data, size_t len) {
  String myjson;
  bool setComma = false;
  myjson = String("{\"titel1\":\"") + String(HOSTNAME) + String("\"") +
           String(",\"wifi_ssid\":\"") + wifi_ssid + String("\"") +
           String(",\"wifi_pass\":\"") + wifi_pass + String("\"") +
           String(",\"set_tz_info\":\"") + tz_info + String("\"");
#if defined(HOST_DISCRIPTION)
  myjson += String(",\"titel2\":\"") + String(HOST_DISCRIPTION) + String("\"");
#endif
#if defined(MQTT_ENABLED)
      myjson += String(",\"set_mqtt_enable\":1") +
                String(",\"set_mqtt_active\":") + String(do_mqtt? "1": "0") +
                String(",\"set_mqttserver\":\"") + mqtt_server +
                String("\",\"set_mqttclient\":\"") + mqtt_client +
                String("\",\"set_mqtttopicp2\":\"") + mqtt_topic_part2 + String("\"");
#else
  myjson += String(",\"set_mqtt_enable\":0");
#endif
// Setzen der Logging Flags 
#if defined(RF24GW_ENABLED)
      myjson += String(",\"log_rf24\":") + String(do_log_rf24? "1": "0");
#endif
#if defined(MQTT_ENABLED)
      myjson += String(",\"log_mqtt\":") + String(do_log_mqtt? "1": "0");
#endif
  myjson += String(",\"log_module\":") + String(do_log_module?"1":"0") +
            String(",\"log_system\":") + String(do_log_system?"1":"0") +
            String(",\"log_critical\":") + String(do_log_critical?"1":"0") +
            String(",\"log_web\":") + String(do_log_web?"1":"0");
// RF24 Gateway
#if defined(RF24GW_ENABLED)
  myjson += String(",\"set_rf24gw_enable\":1") +
            String(",\"set_rf24gw_active\":") + String(do_rf24gw?"1":"0") +
            String(",\"set_RF24HUB-Server\":\"") + rf24gw_hub_server + String("\"") +
            String(",\"set_RF24HUB-Port\":\"") + String(rf24gw_hub_port) + String("\"") +
            String(",\"set_RF24GW-Port\":\"") + String(rf24gw_gw_port) + String("\"") +
            String(",\"set_RF24GW-No\":\"") + String(rf24gw_gw_no) + String("\"");
#else      
  myjson += String(",\"set_rf24gw_enable\":0");
#endif
  myjson += String("}");
  sendWsMessage(myjson);
  myjson = String("{");
#ifdef MODULE1
  if ( module1.html_init_set) {
    module1.html_init(myjson);
    setComma = true;
  }
#ifdef MODULE2
  if ( setComma) {
    myjson += String(",");
    setComma = false;
  }
  if ( module2.html_init_set) {
    module2.html_init(myjson) ;
    setComma = true;
  }
#ifdef MODULE3
  if ( setComma) {
    myjson += String(",");
    setComma = false;
  }
  if ( module3.html_init_set) {
    module3.html_init(myjson);
    setComma = true;
  }
#ifdef MODULE4
  if ( setComma) {
    myjson += String(",");
    setComma = false;
  }
  if ( module4.html_init_set) {
    module4.html_init(myjson);
    setComma = true;
  }
#ifdef MODULE5
  if ( setComma) {
    myjson += String(",");
    setComma = false;
  }
  if ( module5.html_init_set) {
    module5.html_init(myjson);
    setComma = true;
  }
#ifdef MODULE6
  if ( setComma) {
    myjson += String(",");
    setComma = false;
  }
  if ( module6.html_init_set) {
    module6.html_init(myjson);
    setComma = true;
  }
#endif  //module6
#endif  //Module5
#endif  //Module4
#endif  //Module3
#endif  //Module2
#endif  //module1
  myjson += String("}");
  sendWsMessage(myjson);
}

void ws_onEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type,
                void *arg, uint8_t *data, size_t len) {
  switch (type) {
    case WS_EVT_CONNECT:
#ifdef DEBUG_SERIAL_WEB
      Serial.printf("WebSocket client #%u connected from %s\n", client->id(),
                    client->remoteIP().toString().c_str());
#endif
      handleWebSocketInit(arg, data, len);
    break;  //    case WS_EVT_CONNECT
    case WS_EVT_DISCONNECT:
//      Serial.printf("WebSocket client #%u disconnected\n", client->id());
    break;
    case WS_EVT_DATA:
      handleWebSocketMessage(arg, data, len);
    break;
    case WS_EVT_PONG:
    case WS_EVT_ERROR:
    default:
    break;
  }
}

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
#ifdef DEBUG_SERIAL
  Serial.print("WiFi SSID: ");
  Serial.println(wifi_ssid);
  Serial.print("WiFi PASS: ");
  Serial.println(wifi_pass);
#endif
#ifdef USE_RESET_PIN
  resetPressStart = 0;
  resetHold4seconds = 0;
#endif
  isAPMode = false;
  if (webServerStarted) {
#ifdef DEBUG_SERIAL
    Serial.println("Error: Webserver already started!?!");
#endif
    return;
  }
#ifdef USE_RESET_PIN
  pinMode(resetButtonPin, INPUT_PULLUP);
#endif
  if (!LittleFS.begin()) {
    write2log(LOG_CRITICAL, 1, "FEHLER: LittleFS konnte nicht gemountet werden!");
    ESP.restart();
  }

#if WIFI_OPTIONAL_RTC_CLOCK
  // Zeitzone sofort aktivieren, damit die interne RTC auch ohne WLAN korrekt rechnet
  setenv("TZ", tz_info.c_str(), 1);
  tzset();
  #ifdef HAS_RTC
    initExternalRtcToSystemTime();
  #endif
#endif

  const bool hasCredentials = (wifi_ssid.length() > 0);
  bool connected = false;
  if (hasCredentials) {
#ifdef DEBUG_SERIAL
    Serial.print("Connecting WiFi ... ");
#endif
    connected = do_wifi_con();
  }

  if (connected) {
    isAPMode = false;
    wifiStarted = true;
#ifdef DEBUG_SERIAL
    Serial.println(" Connected");
    Serial.print("Verbunden! IP: ");
    Serial.println(WiFi.localIP());
#endif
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
#ifdef DEBUG_SERIAL
      Serial.println("Setup Time finished, Time: " + String(timeinfo.tm_hour) + ":" + String(timeinfo.tm_min));
#endif
    }
    startStaWebServer();
  } else {
#if WIFI_NO_AP_FALLBACK
    if (hasCredentials) {
      isAPMode = false;
      wifiStarted = false;
      wifiLastReconnectTry = millis();
  #ifdef DEBUG_SERIAL
      Serial.println("WLAN-Daten vorhanden, Netz nicht erreichbar - laeuft ohne AP mit RTC weiter.");
  #endif
    } else {
  #ifdef DEBUG_SERIAL
      Serial.println("Keine WLAN-Zugangsdaten vorhanden, starte AP-Modus...");
  #endif
      startAPMode();
    }
#else
  #ifdef DEBUG_SERIAL
    Serial.println("Kein WLAN verbunden, starte AP-Modus...");
  #endif
    startAPMode();
#endif
  }
}

void wifiManager_loop(time_t now) {
  (void)now;
  unsigned long nowMs = millis();

#if WIFI_OPTIONAL_RTC_CLOCK
  const unsigned long effectiveReconnectInterval = WIFI_RETRY_INTERVAL_MS;
#else
  const unsigned long effectiveReconnectInterval = wifiReconnectInterval;
#endif

  if (nowMs - wsLastCleanUpTime >= wsCleanUpInterval) {
    wsLastCleanUpTime = nowMs;
    ws.cleanupClients();
  }

  if (wifiScanRequested) {
    wifiScanRequested = false;
    if (WiFi.getMode() == WIFI_OFF) {
      WiFi.mode(WIFI_STA);
    } else if (isAPMode) {
#ifdef ESP8266
      WiFi.persistent(false);
      WiFi.setAutoReconnect(false);
      WiFi.disconnect(false);
      delay(100);
      WiFi.mode(WIFI_AP_STA);
#else
      WiFi.mode(WIFI_AP_STA);
      WiFi.setAutoReconnect(false);
      WiFi.disconnect(false, false);
      delay(50);
#endif
    }
    WiFi.scanDelete();
    int res = WiFi.scanNetworks(true, false);
#if defined(DEBUG_SERIAL_WEB)
    Serial.print("Starte wifiscan im loop, res=");
    Serial.println(res);
#endif
    if (res == WIFI_SCAN_FAILED) {
      String myjson = String("{\"wifi_network\":\"Scan failed\"}");
      Serial.println(myjson);
      sendWsMessage(myjson);
    }
  }

  if (isAPMode) {
    dnsServer.processNextRequest();
    return;
  }

  checkResetButton(nowMs);
  ElegantOTA.loop();

  if (WiFi.status() != WL_CONNECTED) {
    ntpSynced = false;
#ifdef DO_TIMESYNC_ONLY
    if (wifi_ssid.length() > 0 && (nowMs - ntpLastCheckTime >= ntpCheckInterval)) {
      ntpLastCheckTime = nowMs;
      if (do_wifi_con()) {
        ntpSynced = getNTPTime();
      }
#ifdef ESP8266
      WiFi.disconnect(false);
#else
      WiFi.mode(WIFI_STA);
      WiFi.disconnect(false, true);
#endif
      WiFi.mode(WIFI_OFF);
    }
#else
    if (wifi_ssid.length() > 0 && (nowMs - wifiLastReconnectTry >= effectiveReconnectInterval)) {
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
#endif
  } else if (!ntpSynced || (nowMs - ntpLastCheckTime >= ntpCheckInterval)) {
    ntpSynced = getNTPTime();
    ntpLastCheckTime = nowMs;
#if WIFI_OPTIONAL_RTC_CLOCK && defined(HAS_RTC)
    if (ntpSynced) {
      syncExternalRtcFromSystemTime();
    }
#endif
  }

#ifdef MODULE1
  if ( module1.html_update_set
#ifdef MODULE2
         || module2.html_update_set
#ifdef MODULE3
         || module3.html_update_set
#ifdef MODULE4
         || module4.html_update_set
#ifdef MODULE5
         || module5.html_update_set
#ifdef MODULE6
         || module6.html_update_set
#endif  //Module6
#endif  //Module5
#endif  //Module4
#endif  //Module3
#endif  //Module2
         ) {
    String myjson = String("{");
    bool setComma = false;
    if ( module1.html_update_set) {
      module1.html_update(myjson);
      module1.html_update_set = false;
      setComma = true;
    }
#ifdef MODULE2
    if ( module2.html_update_set) {
      if ( setComma) {
        myjson += String(",");
        setComma = false;
      }
      module2.html_update(myjson);
      module2.html_update_set = false;
      setComma = true;
    }
#ifdef MODULE3
    if ( module3.html_update_set) {
      if ( setComma) {
        myjson += String(",");
        setComma = false;
      }
      module3.html_update(myjson);
      module3.html_update_set = false;
      setComma = true;
    }
#ifdef MODULE4
    if ( module4.html_update_set) {
      if ( setComma) {
        myjson += String(",");
        setComma = false;
      }
      module4.html_update(myjson);
      module4.html_update_set = false;
      setComma = true;
    }
#ifdef MODULE5
    if ( module5.html_update_set) {
      if ( setComma) {
        myjson += String(",");
        setComma = false;
      }
      module5.html_update(myjson);
      module5.html_update_set = false;
      setComma = true;
    }
#ifdef MODULE6
    if ( module6.html_update_set) {
      if ( setComma) {
        myjson += String(",");
        setComma = false;
      }
      module6.html_update(myjson);
      module6.html_update_set = false;
      setComma = true;
    }
#endif  //module6
#endif  //Module5
#endif  //Module4
#endif  //Module3
#endif  //Module2
    myjson += String("}");
#if WIFI_OPTIONAL_RTC_CLOCK
    if (WiFi.status() == WL_CONNECTED) {
      sendWsMessage(myjson);
    }
#else
    sendWsMessage(myjson);
#endif
  }
#endif  //module1
}
