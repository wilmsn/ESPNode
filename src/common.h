/****************************************************************
 * common.h enthält allgemeine Elemente und kann in jedes
 * Modul eingebunden werden.
 * 
 ****************************************************************/
#ifndef _COMMON_H_
#define _COMMON_H_
#include "version.h"
#include "config.h"
#include <Arduino.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ESPAsyncWebServer.h>
#include <LittleFS.h>
#include <PubSubClient.h>
#include <WiFiUdp.h>
#include <time.h>
#include <Uptime.h>
#include <ElegantOTA.h>

#ifdef ESP32
#include <Preferences.h>
#include <WiFi.h>
#include "AsyncTCP.h"
#include <rom/rtc.h>
#include <WiFiMulti.h>
typedef unsigned char uint8_t;
#endif

#ifdef ESP8266
#include <Preferences8266.h>
#include <ESP8266WiFi.h>
#include "ESPAsyncTCP.h"
#endif

#ifdef USE_DISPLAY_GC9A01A
#include "Adafruit_GFX.h"
#include "Adafruit_GC9A01A.h" 
#endif

#ifdef USE_DISPLAY_ST7796
#include "Adafruit_GFX.h"
#include "Adafruit_ST7796S.h"
#endif


// externe Referenzen

// Alle Module
extern void write2log(uint8_t kat, int count, ...);
extern bool do_log_module;
extern bool do_log_system;
extern bool do_log_critical;
extern bool do_log_web;
extern time_t now;
extern unsigned long minutes;
extern bool cmd_result;
extern void sendWsMessage(String& _myMsg);
extern void sendWsMessage(String& _myMsg, uint8_t kat);

#ifdef USE_DISPLAY_GC9A01A
extern Adafruit_GC9A01A* display;
#endif

#ifdef USE_DISPLAY
/// @brief Zeigt eine Bootmeldung auf dem Display an
/// @details Diese Funktion wird beim Booten des Gerätes aufgerufen, um eine Nachricht auf
/// dem Display anzuzeigen. Der Text wird in der angegebenen Farbe dargestellt.
/// @param txtcolor Die Textfarbe für die Bootmeldung: 0 = grau, 1 = grün, 2 = rot
/// @param myMsg Die anzuzeigende Nachricht
/// @param newline Ein Flag, das angibt, ob die Nachricht in einer neuen Zeile angezeigt werden soll (true) oder in der aktuellen Zeile fortgesetzt werden soll (false).
/// @param align_right Ein Flag, das angibt, ob die Nachricht rechtsbündig (true) oder linksbündig (false) ausgerichtet werden soll.
/// @note Diese Funktion ist für die Anzeige auf dem Display zuständig und wird in der Regel
///       beim Start des Geräts aufgerufen, um den Benutzer über den Bootvorgang zu informieren.
extern void bootMessage(uint8_t txtcolor, const char* myMsg, bool newline, bool align_right);
#endif

// Modul: commands
extern String stat_str;
extern unsigned int stat_no;
extern void json_stat_header(String& mystr);

// Modul: webserver
extern AsyncWebSocket ws;
void setup_webserver();
void webserver_loop(time_t now);

// Modul: mqtt
extern PubSubClient mqttClient;
extern String mqtt_server;
extern String mqtt_client;
extern String mqtt_topic_part2;
//extern String mqtt_topic;
extern bool do_mqtt;
extern bool do_log_mqtt;
extern String mqtt_json;
extern unsigned int mqtt_json_length_old;
void mqtt_loop(time_t now);
void mqtt_setup();

// Modul: rf24gw
extern bool     do_rf24gw;
extern bool     do_log_rf24;
extern String   rf24gw_hub_server;
extern uint16_t rf24gw_hub_port;
extern uint16_t rf24gw_gw_port;
extern uint16_t rf24gw_gw_no;
void rf24gw_setup();
void rf24gw_loop();

// Modul: main
extern bool rebootflag;
extern String wifi_ssid;
extern String wifi_pass;
#ifdef USE_WIFIMULTI
#ifdef ESP32
extern String wifi_ssid1;
extern String wifi_pass1;
extern String wifi_ssid2;
extern String wifi_pass2;
#endif
#endif
extern int cmd_no;
extern Preferences preferences;
extern unsigned long loop_time_alarm;
extern tm timeinfo;
extern void getResetReason(String& tmp);
extern int rssi;
extern int rssi_quality;
extern uint64_t sd_cardsize;
extern uint64_t sd_usedbytes;
extern uint8_t sd_cardType;
extern void getVcc(String& json);
extern Uptime uptime;


#if defined(MODULE1)
extern MODULE1_DEFINITION
#endif

#if defined(MODULE2)
extern MODULE2_DEFINITION
#endif

#if defined(MODULE3)
extern MODULE3_DEFINITION
#endif

#if defined(MODULE4)
extern MODULE4_DEFINITION
#endif

#if defined(MODULE5)
extern MODULE5_DEFINITION
#endif

#if defined(MODULE6)
extern MODULE6_DEFINITION
#endif

/// @brief Der Komandoprozessor. Hier werden alle Befehle in der Form "Kommando = Wert" abgearbeitet
/// @param cmd Das Komando, der bezeichner des Komandos
/// @param value Der Wert für dieses Kommando
bool prozess_cmd(const String cmd, const String value);

const char* mk_topic(const char* part1, const char* part3);


#endif