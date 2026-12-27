#include "common.h"

// Konfiguration
static const char* apSSID = "ESPNode";
static const unsigned long checkInterval = 120000; // Alle 2 Minuten (120.000 ms)
static const int resetButtonPin = 0;               // GPIO 0 (BOOT-Taster)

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

bool wifiStarted = false;
bool isAPMode = false;
bool webServerStarted = false;
bool ntpSynced = false;

unsigned long wifiLastReconnectTry = 0;
const unsigned long wifiReconnectInterval = 30000UL;   // 30 Sekunden
unsigned long ntpLastCheckTime = 0;
const unsigned long ntpCheckInterval = 3600000UL;      // 1 Stunde
unsigned long wsLastCleanUpTime = 0;
const unsigned long wsCleanUpInterval = 60000UL;       // 1 Minute

unsigned long resetPressStart = 0;
const unsigned long resetHold4wifiReset = 5000UL;      // 5 Sekunden
const unsigned long resetHold4factoryReset = 10000UL;  // 10 Sekunden
unsigned long resetHold4seconds = 0;
bool timeSyncedFlag = false;

/*
bool wifiStarted = false;
bool isAPMode = false;
bool webServerStarted = false;
bool timeSyncedFlag = false;
unsigned long wifiLastCheckTime = 0;
unsigned long wifiLastReconnectTry = 0;
const unsigned long wifiReconnectInterval = 5;  //5 Sekunden
unsigned long ntpLastCheckTime = 0;
const unsigned long ntpCheckInterval = 3600;    // 1 Stunde
bool ntpSynced = false;
unsigned long wsLastCleanUpTime = 0;
const unsigned long wsCleanUpInterval = 60; // 1 Minute

unsigned long resetPressStart = 0;
const unsigned long resetHold4factoryReset = 10;  
const unsigned long resetHold4wifiReset = 3;
unsigned short resetHold4seconds = 0;
bool resetHold4state = false;

void checkResetButton(time_t now) {
  if (digitalRead(resetButtonPin) == LOW) {
    Serial.println("Reset-Button gedrückt");
    if (resetPressStart == 0) {
      resetPressStart = now;
    }
    if (now - resetPressStart >= resetHold4wifiReset) {
      if (resetHold4seconds != (now - resetPressStart)) {
        resetHold4seconds = (now - resetPressStart);
        Serial.print("Reset-Button gedrückt seit: ");
        Serial.print(resetHold4seconds);
        Serial.println(" Sekunden");
        if (resetHold4seconds >= resetHold4factoryReset) {
          Serial.println("Factory Reset wird durchgeführt...");
          digitalWrite(LED_BUILTIN, HIGH);
        } else if (resetHold4seconds >= resetHold4wifiReset) {
          Serial.println("WLAN-Daten werden gelöscht...");
          if (resetHold4seconds % 2 == 0) {
            digitalWrite(LED_BUILTIN, HIGH);
          } else {
            digitalWrite(LED_BUILTIN, LOW);
          }
        }
      }
    }
  } else {
// Im else-Zweig (Button losgelassen):
    unsigned long held = (resetPressStart != 0) ? (now - resetPressStart) : 0;
    if (held >= resetHold4factoryReset) {
#ifdef DEBUG_SERIAL      
      Serial.println("Reset-Button lang gedrückt: Factory Reset ...");
#endif
      preferences.begin("settings", false);
      preferences.clear();
      preferences.end();
      rebootflag = true;
    } else if (held >= resetHold4wifiReset) {
#ifdef DEBUG_SERIAL
      Serial.println("Reset-Button kurz gedrückt: lösche WLAN-Daten und starte neu...");
#endif
      preferences.begin("settings", false);
      preferences.remove("wifi_ssid");
      preferences.remove("wifi_pass");
      preferences.end();
      WiFi.disconnect(false, true);
      rebootflag = true;
    }
    resetPressStart = 0;
    resetHold4seconds = 0;
  }
}
*/
void checkResetButton(unsigned long nowMs) {
  if (digitalRead(resetButtonPin) == LOW) {
    if (resetPressStart == 0) {
      resetPressStart = nowMs;
      resetHold4seconds = 0;
#ifdef DEBUG_SERIAL
      Serial.println("Reset-Button gedrückt");
#endif
    }
    unsigned long heldMs = nowMs - resetPressStart;
    unsigned long heldSec = heldMs / 1000UL;
    if (heldMs >= resetHold4wifiReset && resetHold4seconds != heldSec) {
      resetHold4seconds = heldSec;
#ifdef DEBUG_SERIAL
      Serial.print("Reset-Button gedrückt seit: ");
      Serial.print(resetHold4seconds);
      Serial.println(" Sekunden");
#endif
      if (heldMs >= resetHold4factoryReset) {
#ifdef DEBUG_SERIAL
        Serial.println("Factory Reset bereit...");
#endif
        digitalWrite(LED_BUILTIN, HIGH);
      } else {
#ifdef DEBUG_SERIAL
        Serial.println("WLAN-Reset bereit...");
#endif
        digitalWrite(LED_BUILTIN, (resetHold4seconds % 2 == 0) ? HIGH : LOW);
      }
    }
  } else if (resetPressStart != 0) {
    unsigned long heldMs = nowMs - resetPressStart;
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
      WiFi.disconnect(false, true);
      rebootflag = true;
    }
    resetPressStart = 0;
    resetHold4seconds = 0;
  }
}

bool do_wifi_con(void) {
  bool retval = false;
  WiFi.mode(WIFI_STA);
#ifdef ESP32
// Wichtig fuer ESP32S3, sonst wird der Hostname nicht gesetzt!
  WiFi.mode(WIFI_AP);
  WiFi.setHostname(HOSTNAME);
  WiFi.mode(WIFI_STA);
  int numberOfNetworks = WiFi.scanNetworks();
  int32_t rssi_max = -999;
  int bestNetworkIndex = -1;
  for (int i = 0; i < numberOfNetworks; i++) {
    if ( WiFi.SSID(i) == wifi_ssid ) {
      if (WiFi.RSSI(i) > rssi_max) {
        rssi_max = WiFi.RSSI(i);
        bestNetworkIndex = i;
      }
    }
  }
  WiFi.begin(wifi_ssid.c_str(), wifi_pass.c_str(), bestNetworkIndex >=0 ? WiFi.channel(bestNetworkIndex) : 0,
             bestNetworkIndex >=0 ? WiFi.BSSID(bestNetworkIndex) : NULL);
  WiFi.scanDelete();
#else
    //    WiFi.persistent(false);
  WiFi.hostname(HOSTNAME);
  WiFi.begin(wifi_ssid, wifi_pass);
#endif

  // ... Give ESP 10 seconds to connect to station.
  unsigned int i = 0;
#ifdef USE_WIFIMULTI
  while ( (wifiMulti.run() != WL_CONNECTED) && (i < 20) ) {
#else
  while ( (WiFi.status() != WL_CONNECTED) && (i < 20) ) {
#endif
    delay(500);
    i++;
#if defined(DEBUG_SERIAL)
    Serial.print(".");
#endif
  }
#if defined(DEBUG_SERIAL)
  Serial.println();
#endif
  if ( WiFi.status() == WL_CONNECTED ) {
    retval = true;
  } else {
    write2log(LOG_SYSTEM, 1, " ERROR WiFi not connected!");
#ifdef USE_WIFIMULTI
    write2log(LOG_SYSTEM,4, "Tested SSID: ",wifi_ssid.c_str(),wifi_ssid1.c_str(),wifi_ssid2.c_str());
#else
    write2log(LOG_SYSTEM,2, "Tested SSID: ",wifi_ssid.c_str());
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
/*
bool isKnownNetworkAvailable() {
  if (wifi_ssid.length() == 0) return false;

  Serial.println("Scanne nach: " + wifi_ssid);
  WiFi.mode(WIFI_STA);
  int n = WiFi.scanNetworks();
  for (int i = 0; i < n; i++) {
    if (WiFi.SSID(i) == wifi_ssid) {
      Serial.println("Bekanntes WLAN gefunden!");
      WiFi.scanDelete();
      return true;
    }
  }
  WiFi.scanDelete();
  return false;
}
*/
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
  if (isAPMode) return;
#ifdef DEBUG_SERIAL_WEB
  Serial.println("Starte AP & Captive Portal...");
#endif
  if (wifiStarted) {
    WiFi.disconnect(false, false);
  }
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(apSSID);

  dnsServer.start(53, "*", WiFi.softAPIP());
  isAPMode = true;
  Serial.print("AP gestartet. IP: ");
  Serial.println(WiFi.softAPIP());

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
  configTzTime(TZ_INFO, ntp_server);
#else
  configTime(TZ_INFO, ntp_server);
#endif
  // Zeitzone einstellen https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv
  uint32_t start = millis();
  do {
    time(&now);
    localtime_r(&now, &timeinfo);
    delay(10);
  } while (((millis() - start) <= 30000 ) && (timeinfo.tm_year < (2016 - 1900)));
  if (timeinfo.tm_year <= (2016 - 1900)) {
    timeSyncedFlag = true;
    return false; // the NTP call was not successful
  } else {
    return true;
  }
}
/*
void prozess_wifishow() {
  String myjson;
#if defined(DEBUG_SERIAL_WEB)
  Serial.print("Generiere wifishow ... ");
#endif
  int numberOfNetworks = WiFi.scanComplete();
  if (numberOfNetworks < 0) {
    switch (numberOfNetworks) {
      case -1:
        myjson = String("{\"wifi_network\": \"Scan not finished\"}");
        sendWsMessage(myjson);
     break;
      case -2:
        myjson = String("{\"wifi_network\": \"Scan not started\"}");
        sendWsMessage(myjson);
      break;
    }
  } else {
    myjson = String("{\"wifi_network\":\"") + String(numberOfNetworks) + String(" Networks:<br>\"}");
    sendWsMessage(myjson);
    for (int i = 0; i < numberOfNetworks; i++) {
      myjson = String("{\"wifi_network\":\"") + WiFi.SSID(i) + String(" ") + WiFi.BSSIDstr(i) + String(", Ch:") + String(WiFi.channel(i)) +
               String(" (") + String(WiFi.RSSI(i)) + String(" dBm ");
#ifdef ESP32
      switch (WiFi.encryptionType(i)) {
      case  WIFI_AUTH_OPEN:
          myjson += String("open");
        break;
      case WIFI_AUTH_WEP:
          myjson += String("WEP");
        break;
      case WIFI_AUTH_WPA_PSK:
          myjson += String("WPA PSK");
        break;
      case WIFI_AUTH_WPA2_PSK:
          myjson += String("WPA2 PSK");
        break;
      case WIFI_AUTH_WPA_WPA2_PSK:
          myjson += String("WPA WPA2 PSK");
        break;
      case WIFI_AUTH_WPA2_ENTERPRISE:
          myjson += String("WPA2 Enterprise");
        break;
      case WIFI_AUTH_WPA3_PSK:
          myjson += String("WPA3 PSK");
        break;
      case WIFI_AUTH_WPA2_WPA3_PSK:
          myjson += String("WPA2 WPA3 PSK");
        break;
      case WIFI_AUTH_WAPI_PSK:
          myjson += String("WAPI PSK");
        break;
      case WIFI_AUTH_MAX:
          myjson += String("MAX");
        break;
      }
#else
      switch (WiFi.encryptionType(i)) {
      case ENC_TYPE_WEP:
          myjson += String("WEP");
        break;
      case ENC_TYPE_TKIP:
          myjson += String("TKIP");
        break;
      case ENC_TYPE_CCMP:
          myjson += String("CCMP");
        break;
      case ENC_TYPE_AUTO:
          myjson += String("Auto");
        break;
      case ENC_TYPE_NONE:
          myjson += String("None");
        break;
      default:
          myjson += String("unknown");
        break;
      }
#endif
      myjson += String(")\"}");
      sendWsMessage(myjson);
      Serial.println(myjson);
    }
//#endif
    WiFi.scanDelete();
  }
#if defined(DEBUG_SERIAL_WEB)
  Serial.println(" ok");
#endif
}
*/

volatile bool wifiScanRequested = false;

void prozess_wifiscan() {
#if defined(DEBUG_SERIAL_WEB)
  Serial.println("wifiscan vorgemerkt");
#endif
  wifiScanRequested = true;
}
/*
void prozess_wifiscan() {
  String myjson;
#if defined(DEBUG_SERIAL_WEB)
  Serial.print("Generiere wifiscan ... ");
#endif
  if (WiFi.getMode() == WIFI_OFF) {
    WiFi.mode(WIFI_STA);
  } else if (isAPMode && WiFi.getMode() != WIFI_AP_STA) {
    WiFi.mode(WIFI_AP_STA);
  }

  WiFi.scanDelete();
  // async = true, show_hidden = false
  int res = WiFi.scanNetworks(true, false);
#if defined(DEBUG_SERIAL_WEB)
  Serial.print("res=");
  Serial.println(res);
#endif
  if (res == WIFI_SCAN_FAILED) {
    myjson = String("{\"wifi_network\":\"Scan failed\"}");
    Serial.println(myjson);
    sendWsMessage(myjson);
  }
}
*/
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
/*
void prozess_wifiscan() {
#if defined(DEBUG_SERIAL_WEB)
  Serial.print("Generiere wifiscan ... ");
#endif
  WiFi.scanNetworks(true, false);
#if defined(DEBUG_SERIAL_WEB)
  Serial.println(" ok");
#endif
}
*/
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
               String(",\"tab_line5_network\":\"MAC:#") + WiFi.macAddress() + String("\"") +
               String(",\"tab_line1_network\":\"GW-IP:#") + WiFi.gatewayIP().toString() + String("\"") +
               String(",\"tab_line2_network\":\"DNS-IP:#") + WiFi.dnsIP().toString() + String("\"") +
               String(",\"tab_line3_network\":\"SSID:#") + WiFi.SSID() + String("<br>(") + String(rssi) + String(" dBm / ") + String(rssi_quality) + String(" %)\"") +
               String(",\"tab_line4_network\":\"Channel:#") + String(WiFi.channel()) + String("\"") +
               String(",\"tab_line5_network\":\"BSSID:#") + WiFi.BSSIDstr() + String("\"") +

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
      myjson = String("{\"x\":\"x\"") +
#if defined(MQTT)  
                String(",\"mqttserver\":\"") + mqtt_server + String("\"") +
                String(",\"mqttclient\":\"") + mqtt_client + String("\"") +
                String(",\"mqtttopicp2\":\"") + mqtt_topic_part2 + String("\"") +
#endif
#if defined(RF24GW)  
                String(",\"tab_head_rf24gw\":\"RF24 Gateway\"") +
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
                String(",\"tab_line7_nrf24l01\":\"Speed:# ") + String(RF24_SPEED_STR) + String("\"") +
#endif
#ifdef USE_DISPLAY
                String(",\"tab_head_display\":\"Display: GC9A01A\"") +
                String(",\"tab_line1_display\":\"SCK:#GPIO: ") + String(TFT_SCK)+ String("\"") +
                String(",\"tab_line2_display\":\"MOSI:#GPIO: ") + String(TFT_MOSI)+ String("\"") +
                String(",\"tab_line3_display\":\"CS:#GPIO: ") + String(TFT_CS)+ String("\"") +
                String(",\"tab_line4_display\":\"DC:#GPIO: ") + String(TFT_DC)+ String("\"") +
                String(",\"tab_line5_display\":\"RST:#GPIO: ") + String(TFT_RST)+ String("\"") +

#endif
                String("}");
      sendWsMessage(myjson);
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

  if (mycmd.startsWith("{") || mycmd.startsWith("\"")) {
    int idx = mycmd.startsWith("{") ? 1 : 0;
    int n = mycmd.length();
    while (idx < n) {
      while (idx < n && (mycmd[idx] == ' ' || mycmd[idx] == '\t' || mycmd[idx] == '\r' || mycmd[idx] == '\n' || mycmd[idx] == ',')) idx++;
      if (idx >= n || mycmd[idx] == '}') break;

      String cmd = readJsonToken(mycmd, idx);
      while (idx < n && (mycmd[idx] == ' ' || mycmd[idx] == '\t' || mycmd[idx] == '\r' || mycmd[idx] == '\n')) idx++;
      if (idx >= n || mycmd[idx] != ':') break;
      idx++;

      String value = readJsonToken(mycmd, idx);
      if (cmd.length() > 0) {
        dispatchWsCmd(cmd, value);
      }
    }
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
           String(",\"wifi_pass\":\"") + wifi_pass + String("\"");
#if defined(HOST_DISCRIPTION)
  myjson += String(",\"titel2\":\"") + String(HOST_DISCRIPTION) + String("\"");
#endif
#if defined(MQTT)
      myjson += String(",\"set_mqtt_enable\":1") +
                String(",\"set_mqtt_active\":") + String(do_mqtt? "1": "0") +
                String(",\"set_mqttserver\":\"") + mqtt_server +
                String("\",\"set_mqttclient\":\"") + mqtt_client +
                String("\",\"set_mqtttopicp2\":\"") + mqtt_topic_part2 + String("\"");
#else
  myjson += String(",\"set_mqtt_enable\":0");
#endif
// Setzen der Logging Flags 
#if defined(RF24GW)
      myjson += String(",\"log_rf24\":") + String(do_log_rf24? "1": "0");
#endif
#if defined(MQTT)
      myjson += String(",\"log_mqtt\":") + String(do_log_mqtt? "1": "0");
#endif
  myjson += String(",\"log_module\":") + String(do_log_module?"1":"0") +
            String(",\"log_system\":") + String(do_log_system?"1":"0") +
            String(",\"log_critical\":") + String(do_log_critical?"1":"0") +
            String(",\"log_web\":") + String(do_log_web?"1":"0");
// RF24 Gateway
#if defined(RF24GW)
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
/*
void wifiManager_init() {
#ifdef DEBUG_SERIAL
  Serial.print("WiFi SSID: ");
  Serial.println(wifi_ssid);
  Serial.print("WiFi PASS: ");
  Serial.println(wifi_pass);
#endif
  resetPressStart = 0;
  isAPMode = false;
  if (webServerStarted) {
#ifdef DEBUG_SERIAL
    Serial.println("Error: Webserver already started!?!");
#endif
    return;
  }
  pinMode(resetButtonPin, INPUT_PULLUP);
  if (!LittleFS.begin()) {
    write2log(LOG_CRITICAL,1, "FEHLER: LittleFS konnte nicht gemountet werden!");
    ESP.restart();
  }
  // Connect to Wi-Fi
  if (wifi_ssid.length() > 0) {
#ifdef DEBUG_SERIAL
  Serial.print("Connecting WiFi ... ");
#endif
    if ( do_wifi_con() ) {
      // Node is connected
      isAPMode = false;
#ifdef DEBUG_SERIAL    
      Serial.println(" Connected");
      Serial.print("Verbunden! IP: ");
      Serial.println(WiFi.localIP());
#endif
      char i=0;
      do {
        ntpSynced = getNTPTime();
        delay(100);
        i++;
      } while (! ntpSynced && i<10);
#ifdef DEBUG_SERIAL    
      if (ntpSynced)
        Serial.println("Setup Time finished, Time: "+String(timeinfo.tm_hour)+String(":")+String(timeinfo.tm_min));
#endif
      initWebSocket();
      write2log(LOG_WEB,1, "initWebsocket ok");
      httpServer.serveStatic("/", LittleFS, "/").setDefaultFile("index.html").setCacheControl("max-age=3600");
      write2log(LOG_WEB,1, "Webserver static files ok");
      // Start Elegant OTA
      ElegantOTA.begin(&httpServer);
      write2log(LOG_WEB,1, "Webserver ElegantOTA ok");
      // Start server
      httpServer.begin();
      write2log(LOG_WEB,1, "Webserver .begin() ok");
      wifiStarted = true;
    }
  } else {
#ifdef DEBUG_SERIAL
    Serial.println("Kein WLAN konfiguriert, starte AP-Modus...");
#endif
    startAPMode();
  }
}
*/

void wifiManager_init() {
#ifdef DEBUG_SERIAL
  Serial.print("WiFi SSID: ");
  Serial.println(wifi_ssid);
  Serial.print("WiFi PASS: ");
  Serial.println(wifi_pass);
#endif
  resetPressStart = 0;
  resetHold4seconds = 0;
  isAPMode = false;
  if (webServerStarted) {
#ifdef DEBUG_SERIAL
    Serial.println("Error: Webserver already started!?!");
#endif
    return;
  }
  pinMode(resetButtonPin, INPUT_PULLUP);
  if (!LittleFS.begin()) {
    write2log(LOG_CRITICAL, 1, "FEHLER: LittleFS konnte nicht gemountet werden!");
    ESP.restart();
  }

  bool connected = false;
  if (wifi_ssid.length() > 0) {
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
#ifdef DEBUG_SERIAL
      Serial.println("Setup Time finished, Time: " + String(timeinfo.tm_hour) + ":" + String(timeinfo.tm_min));
#endif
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
  } else {
#ifdef DEBUG_SERIAL
    Serial.println("Kein WLAN verbunden, starte AP-Modus...");
#endif
    startAPMode();
  }
}

/*
void wifiManager_loop(time_t now) {
  if (wsLastCleanUpTime != now) {
    wsLastCleanUpTime = now;
    ws.cleanupClients();
  }
  if (isAPMode) {
    dnsServer.processNextRequest();
  } else {
    checkResetButton(now);
    ElegantOTA.loop();
    if (WiFi.status() != WL_CONNECTED) {
      ntpSynced = false;
#ifdef DO_TIMESYNC_ONLY
      if (now - ntpLastCheckTime >= ntpCheckInterval) {
        ntpLastCheckTime = now;
        if (do_wifi_con()) {
          ntpSynced = getNTPTime();
        }
        WiFi.disconnect(false, false);
        WiFi.mode(WIFI_OFF);
      }
#else
      if (now - wifiLastReconnectTry >= wifiReconnectInterval) {
        wifiLastReconnectTry = now;
        if (do_wifi_con()) {
          ntpSynced = getNTPTime();
        }
      }
#endif
    } else if (!ntpSynced || (now - ntpLastCheckTime >= ntpCheckInterval)) {
      ntpSynced = getNTPTime();
      ntpLastCheckTime = now;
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
      sendWsMessage(myjson);
    }
#endif  //module1
  }  // isAPMode
} 
*/


void wifiManager_loop(time_t now) {
  (void)now;
  unsigned long nowMs = millis();

  if (nowMs - wsLastCleanUpTime >= wsCleanUpInterval) {
    wsLastCleanUpTime = nowMs;
    ws.cleanupClients();
  }

  if (wifiScanRequested) {
    wifiScanRequested = false;
    if (WiFi.getMode() == WIFI_OFF) {
      WiFi.mode(WIFI_STA);
    } else if (isAPMode) {
      WiFi.mode(WIFI_AP_STA);
      WiFi.setAutoReconnect(false);
      WiFi.disconnect(false, false);
      delay(50);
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
    if (nowMs - ntpLastCheckTime >= ntpCheckInterval) {
      ntpLastCheckTime = nowMs;
      if (do_wifi_con()) {
        ntpSynced = getNTPTime();
      }
      WiFi.disconnect(false, false);
      WiFi.mode(WIFI_OFF);
    }
#else
    if (nowMs - wifiLastReconnectTry >= wifiReconnectInterval) {
      wifiLastReconnectTry = nowMs;
      if (do_wifi_con()) {
        ntpSynced = getNTPTime();
        if (ntpSynced) ntpLastCheckTime = nowMs;
      }
    }
#endif
  } else if (!ntpSynced || (nowMs - ntpLastCheckTime >= ntpCheckInterval)) {
    ntpSynced = getNTPTime();
    ntpLastCheckTime = nowMs;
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
    sendWsMessage(myjson);
  }
#endif  //module1
}