#include "secrets.h"
#include "common.h"

#ifdef ESP32
//TODO: Kann der ESP32 seine eigene Betriebsspannung messen?
#else
#ifndef ANALOGINPUT
ADC_MODE(ADC_VCC);
#endif
#endif

// Display
#ifdef USE_DISPLAY_GC9A01A
Adafruit_GC9A01A* display = NULL;
#endif

#ifdef USE_DISPLAY_ST7796
//Adafruit_ST7796S* display = NULL;
#endif

#ifdef USE_DISPLAY
uint8_t bootline = 0;
#endif
// Ende Display

int rssi_quality;
int rssi;

/// @brief Das reboot Flag, ist es auf "true" wird im nächsten Loop Durchgang der Node neu gestartet.
bool rebootflag = false;

// Logging
bool do_log_module;
bool do_log_system;
bool do_log_critical;
bool do_log_web;

/// @brief Ein String zum Einsatz in der Funktion write2log. Darf nicht genutzt werden wenn diese Funktion mit gefülltem String aufgerufen wird!
String log_str;

// Schleifensteuerung

/// @brief Zeitpunkt der letzten Statusdatenerstellung 
unsigned long mqtt_last_stat = 0;
/// @brief Zeitpunkt der letzten Telemetriedatenübertragung
unsigned long mqtt_last_tele = 0;
/// @brief Startzeitpunkt des Messvorgangs
//unsigned long measure_starttime = 0;
/// @brief
unsigned long wifi_ap_starttime = 0;
int lastMinute = 0;
int lastHour = 0;
int lastDay  = 0;
unsigned long loop_alarmtime   = LOOP_ALARMTIME; // 500 ms Loopzeit, wenn die Loopzeit länger ist wird eine Warnung ausgegeben
unsigned long rf24_alarmtime   = 200;
unsigned long mqtt_alarmtime   = 200;
unsigned long module_alarmtime = 200;

/// @brief Ein Array of Char für Messages.
char mymsg[30];

/// @brief Ein Objekt zur Verwaltung der uptime
Uptime uptime;
/// @brief Eine Variable zur Aufnahme der Zeitzoneninfo
tm timeinfo;
/// @brief Eine Variable für Zeitinformationen
time_t now;
/// @brief Eine Variable zur Aufnahme der Minuten seit Start
/// Achtung: Ungenauigkeit wird hier tolleriert
unsigned long minutes = 0; 

/// @brief Fügt die gemessene Betriebsspannung dem übergebenen String hinzu.
/// Achtung: ESP32 noch nicht implementiert
void getVcc(String& json);

/// @brief Schreibt Daten in die LogKanäle
/// @param kat Die Logkategorie dieses Eintrags
/// @param count Anzahl der übergebenen Textblöcke
/// @param Maximal 10 übergebene Textblöcke 
void write2log(uint8_t kat, int count, ...);

/// @brief Beziehen der Netzzeit
/// @param sec Wartezeit für die Syncronisation
/// @return true = erfolgreich; false = nicht erfolgreich
//bool getNTPtime(long unsigned int sec);

/// @brief Connect or reconnect to WIFI
//void wifi_con(void);

/// @brief Logfunktion für RF24 Daten
/// @param senddir Entweder "N>G" oder "G>N"
/// @param pl Der Payload
void writeRf242log(const char* senddir, payload_t pl);

/// @brief Das Setup
void setup();

/// @brief Die Hauptschleife
void loop();

/// @brief Ermittlung des Resetgrundes für den ESP32, der ermittelte Grund wird dem übergebenen String angehängt.
void getResetReason(String& tmp);

bool cmd_result;

#if defined(MODULE1)
MODULE1_DEFINITION
#endif
#if defined(MODULE2)
MODULE2_DEFINITION
#endif
#if defined(MODULE3)
MODULE3_DEFINITION
#endif
#if defined(MODULE4)
MODULE4_DEFINITION
#endif
#if defined(MODULE5)
MODULE5_DEFINITION
#endif
#if defined(MODULE6)
MODULE6_DEFINITION
#endif

#ifdef USE_DISPLAY
uint8_t boot_line = 0;
// - txtcolor: 0 = weiss, 1 = grün, 2 = rot
void bootMessage(uint8_t txtcolor, const char* msg, bool newline, bool align_right) {
  if (display) {
    display->setTextSize(BOOTMESSAGE_TEXTSIZE);
    switch (txtcolor) {
    case 0:
      display->setTextColor(BOOTWINDOW_COLOR1);
    break;
    case 1:
      display->setTextColor(BOOTWINDOW_COLOR2);
      break;
    case 2:
      display->setTextColor(BOOTWINDOW_COLOR3);
      break;
    }
    if (newline) {
      boot_line++;
    }
    if (align_right) {
      display->setCursor(BOOTWINDOW_X + BOOTWINDOW_WIDTH - (10 + (strlen(msg) * BOOTLINE_X)), BOOTWINDOW_Y + ( boot_line * BOOTLINE_Y) );
    } else {
      display->setCursor(BOOTWINDOW_X + 10, BOOTWINDOW_Y + ( boot_line * BOOTLINE_Y) );
    }
    display->print(msg);
  }
}
#endif

void getVcc(String& json) {
#if defined(ANALOGINPUT)
  json += "n.a.";
#else
#ifdef ESP32
  json += "n.a.";
#else
  char vcc_str[8];
  snprintf(vcc_str,7,"%.1f V",(float)ESP.getVcc() / 1000.0);
  json += vcc_str;
#endif
#endif
}

void write2log(uint8_t kat, int count, ...) {
  va_list args;
  int n = 0;
  char timestr[16];
  if (count > 12) count = 12; 
  char * c[12];
  // Parameterabfrage initialisieren
  va_start(args, count);
  while (n < count) {
    c[n] = (char *)va_arg(args, char *);
    n++;
  }
  // Im AP-Mode wird nichts gelogged !!!
  if ( ! isAPMode ) {
    snprintf(timestr, 15, "[%02d:%02d:%02d.%03u]", timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec, (unsigned int)millis()%1000);
    if ( do_log_critical && kat == LOG_DAYBREAK ) {
      File f = LittleFS.open( DEBUGFILE, "a" );
      if (f) {
        f.printf("----%d.%d.%d----\n",timeinfo.tm_mday, 1 + timeinfo.tm_mon, 1900 + timeinfo.tm_year);
        f.close();
      }
    }
    if ( do_log_critical && (kat == LOG_CRITICAL) ) {
      File f = LittleFS.open( DEBUGFILE, "a" );
      if (f) {
        f.print(timestr);
        n = 0;
        while (n < count) {
          f.print(c[n]);
          n++;
        }
        f.printf("\n");
        f.close();
      }
    }
    if (  (do_log_module   && ( kat == LOG_MODULE )) ||
          (do_log_web      && ( kat == LOG_WEB ))    ||
#if defined(MQTT)
          (do_log_mqtt     && ( kat == LOG_MQTT ))   ||
#endif
#if defined(RF24GW)
          (do_log_rf24     && ( kat == LOG_RF24 ))   ||
#endif
          (do_log_system   && ( kat == LOG_SYSTEM )) || 
          (do_log_critical && ( kat == LOG_CRITICAL )) ) {
      log_str = String("{\"log\":\"");
      log_str += timestr;
      switch(kat) {
        case LOG_WEB:       log_str += String("[ WEB]"); break;
        case LOG_SYSTEM:    log_str += String("[ SYS]"); break;
        case LOG_MQTT:      log_str += String("[MQTT]"); break;
        case LOG_RF24:      log_str += String("[RF24]"); break;
        case LOG_MODULE:    log_str += String("[ MOD]"); break;
        case LOG_CRITICAL:  log_str += String("[CRIT]"); break;
        default:            log_str += String("[----]"); break;
      }
      n = 0;
      while (n < count) {
        log_str += String(" ");
        // Anführungszeichen innerhalb des Log-Strings führen zu Frontendproblemen.
        // Deshalb wird " gegen ' ersetzt!
        for ( unsigned int i=0; i < strlen(c[n]); i++ ) {
          if ( c[n][i] == '"' ) {
            log_str += String("'");
          } else {
            log_str += String(c[n][i]);
          }
        }
        n++;
      }
      log_str += String("\"}");
      ws.textAll(log_str);
    }
#if defined(DEBUG_SERIAL)
    Serial.print(timestr);
    n = 0;
    while (n < count) {
      Serial.print(c[n]);
      Serial.print(" ");
      n++;
    }
    Serial.println();
#endif
  }
  va_end(args);
}
#ifdef ESP32
void getResetReason(String& tmp) {
  switch (rtc_get_reset_reason(0)) {
  case 1:
    tmp +=  String("POWERON_RESET");
    break; //1,  Vbat power on reset
  case 3:
    tmp += String("SW_RESET");
    break; //3,  Software reset digital core
  case 4:
    tmp += String("OWDT_RESET");
    break; //4,  Legacy watch dog reset digital core
  case 5:
    tmp += String("DEEPSLEEP_RESET");
    break; //5,  Deep Sleep reset digital core
  case 6:
    tmp += String("SDIO_RESET");
    break; //6,  Reset by SLC module, reset digital core
  case 7:
    tmp += String("TG0WDT_SYS_RESET");
    break; //7,  Timer Group0 Watch dog reset digital core
  case 8:
    tmp += String("TG1WDT_SYS_RESET");
    break; //8,  Timer Group1 Watch dog reset digital core
  case 9:
    tmp += String("RTCWDT_SYS_RESET");
    break; //9,  RTC Watch dog Reset digital core
  case 10:
    tmp += String("INTRUSION_RESET");
    break; //10, Instrusion tested to reset CPU
  case 11:
    tmp += String("TGWDT_CPU_RESET");
    break; //11, Time Group reset CPU
  case 12:
    tmp += String("SW_CPU_RESET");
    break; //12, Software reset CPU
  case 13:
    tmp += String("RTCWDT_CPU_RESET");
    break; //13, RTC Watch dog Reset CPU
  case 14:
    tmp += String("EXT_CPU_RESET");
    break; //14, for APP CPU, reseted by PRO CPU
  case 15:
    tmp += String("RTCWDT_BROWN_OUT_RESET");
    break; //15, Reset when the vdd voltage is not stable
  case 16:
    tmp += String("RTCWDT_RTC_RESET");
    break; //16, RTC Watch dog reset digital core and rtc module
  default:
    tmp += String("NO_MEAN");
  }
}
#endif
/****************************************************
 * Setup
 *****************************************************/
void setup() {
  webServerStarted = false;
#if defined(CONFIG_IDF_TARGET_ESP32C3)
  applyC3CoolSettings();
#endif
#ifdef DEBUG_SERIAL
  Serial.begin(115200);
  delay(2000);
  Serial.println("Begin Setup");
#endif
#ifdef USE_DISPLAY_GC9A01A
//  pinMode(TFT_BL, OUTPUT);
//  digitalWrite(TFT_BL, HIGH);
  display = new Adafruit_GC9A01A(TFT_CS, TFT_DC, TFT_RST);
  if (display) {
    display->begin();
    display->setRotation(TFT_ROTATION);
    display->fillScreen(EMPTY_COLOR);
    display->setTextSize(2);
    display->setTextColor(BOOTWINDOW_COLOR0);
    display->setCursor(80, 10);
    display->print("ESPNode");
    display->setCursor(80, 30);
    display->print("Booting...");
    display->fillRect(BOOTWINDOW_X, BOOTWINDOW_Y, BOOTWINDOW_WIDTH, BOOTWINDOW_HEIGHT, BOOTWINDOW_COLOR);
  }
#else
#warning "NOT Compiling Display GC9A01A with Settings for ESP32" 
#endif
#ifdef USE_DISPLAY_ST7796
  display = new Adafruit_ST7796S(TFT_CS, TFT_DC, TFT_RST);
  display->begin();
  display->setRotation(TFT_ROTATION);
#endif
#ifdef USE_DISPLAY
  if (display) {
  } else {
    Serial.println("Display not found");
//    Serial.println("TFT_CS = " + String(TFT_CS) + " TFT_DC = " + String(TFT_DC) + 
//                   " TFT_RST = " + String(TFT_RST) + " TFT_BL = " + String(TFT_BL));
  }
#else
#warning "USE_DISPLAY not set" 
#endif
  // Achtung: Wenn die Prefs zu schnell nach Systemstart aufgerufen werden gibt es einen Feler bei den Preferences!
  //          Die Werte werden nicht ausgelesen, das Programm steht!!!!!!!
  // !!!!!!!! Diesen DELAY nicht entfernen !!!!!!!!!
  delay(1000);
  // Serial port for debugging purposes

#ifdef USE_DISPLAY
  bootMessage(0,"Loading Prefs",true,false);
#endif
//wifi_ssid = WIFI_SSID;
//wifi_pass = WIFI_PASS;
  prefs_init();
  
#ifdef USE_BOOTMESSAGE
  bootMessage(0,"Con WiFi",false);
#endif

  wifiManager_init();

#ifdef DEBUG_SERIAL
  Serial.println("OK");
#endif
#ifdef USE_DISPLAY
  bootMessage(1,"OK",false, true);
#endif

  if (!isAPMode) {
#ifdef DEBUG_SERIAL
    Serial.print("Init Modules ... ");
#endif
#if defined(MODULE1)
    MODULE1_BEGIN_STATEMENT
#endif
#if defined(MODULE2)
    MODULE2_BEGIN_STATEMENT
#endif
#if defined(MODULE3)
    MODULE3_BEGIN_STATEMENT
#endif
#if defined(MODULE4)
    MODULE4_BEGIN_STATEMENT
#endif
#if defined(MODULE5)
    MODULE5_BEGIN_STATEMENT
#endif
#if defined(MODULE6)
    MODULE6_BEGIN_STATEMENT
#endif
#ifdef DEBUG_SERIAL
    Serial.println("OK");
#endif
#ifdef USE_DISPLAY
//    bootMessage(1,"OK",false, true);
#endif
#ifdef USE_DISPLAY
  bootMessage(0,"Ende Setup",true, false);
  delay(3000);
#endif
  }
  rebootflag = false;
  write2log(LOG_SYSTEM,1, "Setup Ende");
}

/************************************************
 * Main Loop
*************************************************/
void loop() {
  const unsigned long totalStart = millis();

  if (rebootflag) {
    preferences.end();
    write2log(LOG_CRITICAL, 1, "Reboot Flag gesetzt => reboot");
    yield();
    delay(2000);
    yield();
    ESP.restart();
  }

  time(&now);
  localtime_r(&now, &timeinfo);
  wifiManager_loop(now);

  if (!isAPMode) {
    unsigned long stepStart;
    unsigned long elapsed;

#if defined(RF24GW)
    stepStart = millis();
    rf24gw_loop();
    elapsed = millis() - stepStart;
    yield();
    if (elapsed > rf24_alarmtime) {
      snprintf(mymsg, sizeof(mymsg), "Looptime RF24GW: %lu", elapsed);
      write2log(LOG_CRITICAL, 1, mymsg);
    }
#endif

#if defined(MQTT)
    stepStart = millis();
    mqtt_loop(now);
    elapsed = millis() - stepStart;
    yield();
    if (elapsed > mqtt_alarmtime) {
      snprintf(mymsg, sizeof(mymsg), "Looptime MQTT: %lu", elapsed);
      write2log(LOG_CRITICAL, 1, mymsg);
    }
#endif

#if defined(MODULE1)
    stepStart = millis();
    module1.loop(now);
    elapsed = millis() - stepStart;
    yield();
    if (elapsed > module_alarmtime) {
      snprintf(mymsg, sizeof(mymsg), "Looptime MODULE1: %lu", elapsed);
      write2log(LOG_CRITICAL, 1, mymsg);
    }
#endif

#if defined(MODULE2)
    stepStart = millis();
    module2.loop(now);
    elapsed = millis() - stepStart;
    yield();
    if (elapsed > module_alarmtime) {
      snprintf(mymsg, sizeof(mymsg), "Looptime MODULE2: %lu", elapsed);
      write2log(LOG_CRITICAL, 1, mymsg);
    }
#endif

#if defined(MODULE3)
    stepStart = millis();
    module3.loop(now);
    elapsed = millis() - stepStart;
    yield();
    if (elapsed > module_alarmtime) {
      snprintf(mymsg, sizeof(mymsg), "Looptime MODULE3: %lu", elapsed);
      write2log(LOG_CRITICAL, 1, mymsg);
    }
#endif

#if defined(MODULE4)
    stepStart = millis();
    module4.loop(now);
    elapsed = millis() - stepStart;
    yield();
    if (elapsed > module_alarmtime) {
      snprintf(mymsg, sizeof(mymsg), "Looptime MODULE4: %lu", elapsed);
      write2log(LOG_CRITICAL, 1, mymsg);
    }
#endif

#if defined(MODULE5)
    stepStart = millis();
    module5.loop(now);
    elapsed = millis() - stepStart;
    yield();
    if (elapsed > module_alarmtime) {
      snprintf(mymsg, sizeof(mymsg), "Looptime MODULE5: %lu", elapsed);
      write2log(LOG_CRITICAL, 1, mymsg);
    }
#endif

#if defined(MODULE6)
    stepStart = millis();
    module6.loop(now);
    elapsed = millis() - stepStart;
    yield();
    if (elapsed > module_alarmtime) {
      snprintf(mymsg, sizeof(mymsg), "Looptime MODULE6: %lu", elapsed);
      write2log(LOG_CRITICAL, 1, mymsg);
    }
#endif

    yield();

    // Dinge die jede Minute erledigt werden sollen
    if (timeinfo.tm_min != lastMinute) {
      minutes++;
      lastMinute = timeinfo.tm_min;
      uptime.update();
#ifdef DEBUG_SERIAL
      Serial.printf("Heartbeat: %02d:%02d:%02d\n", timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
#endif
    }

    // Dinge die stündlich erledigt werden sollen
    if (lastHour != timeinfo.tm_hour) {
      uint32_t free;
      uint32_t max;
      uint8_t frag;
      rssi = WiFi.RSSI();
      rssi_quality = 0;
      if (rssi > -50) {
        rssi_quality = 100;
      } else {
        if (rssi > -100) {
          rssi_quality = 2 * (rssi + 100);
        } else {
          rssi_quality = 0;
        }
      }
#ifdef ESP32
      free = ESP.getFreeHeap();
      frag = 0;
      max = 0;
#else
      ESP.getHeapStats(&free, &max, &frag);
#endif
      String tmp_str;
      tmp_str = String("Wifi: ") + WiFi.SSID() + String("/") + String(WiFi.channel()) + String("/") +
                String(WiFi.RSSI()) + String("; Mem: ") + String(free) + String("(") + String(max) + String("/") +
                String(frag) + String(")");
      write2log(LOG_CRITICAL, 1, tmp_str.c_str());
      uptime.update();
      lastHour = timeinfo.tm_hour;
    }

    // Dinge die täglich erledigt werden sollen
    yield();
    if (lastDay != timeinfo.tm_mday) {
      write2log(LOG_DAYBREAK, 0);
      lastDay = timeinfo.tm_mday;
    }
  }

  const unsigned long totalElapsed = millis() - totalStart;
  if (totalElapsed > loop_alarmtime) {
    snprintf(mymsg, sizeof(mymsg), "Looptime Total: %lu", totalElapsed);
    write2log(LOG_CRITICAL, 1, mymsg);
  }
}
