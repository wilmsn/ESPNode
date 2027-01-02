#ifndef _WIFIMANAGER_H_
#define _WIFIMANAGER_H_

#include "common.h"
#include "secrets.h"

extern bool webServerStarted;

extern String tz_info;

// bool isKnownNetworkAvailable();

void startAPMode();

bool getNTPTime();

void checkResetButton(time_t now);

void prozess_sysinfo();

void sendWsMessage(String& myMsg);

void handleWebSocketInit(void *arg, uint8_t *data, size_t len);

/// @brief Der Handler für Websocket Messages
/// @param arg 
/// @param data 
/// @param len 
void handleWebSocketMessage(void *arg, uint8_t *data, size_t len);

/// @brief Eventhandler für die Websockets
/// @param server Keine direkte Verwendung
/// @param client Keine direkte Verwendung
/// @param type Der Eventtyp
/// @param arg Wird durchgereicht an handleWebSocketMessage
/// @param data Wird durchgereicht an handleWebSocketMessage
/// @param len Wird durchgereicht an handleWebSocketMessage
void ws_onEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type,
                void *arg, uint8_t *data, size_t len);

/// @brief Inittialisierung des WebSockets
void initWebSocket();

/// @brief Startet einen Scan nach verfügbaren Wifi Netzwerken
void prozess_wifiscan(void);

/// @brief Erzeugt ein JSON zur Anzeige der gefundenen Netzwerke
void prozess_wifishow(size_t maxNetworks = 10, bool deduplicateSsid = true);

String sanitizeJsonSsid(const String &in);

#if defined(CONFIG_IDF_TARGET_ESP32C3)
  #include <esp_wifi.h>
  #include <esp_bt.h>
void applyC3CoolSettings();
#endif

void wifiManager_init();

void wifiManager_loop(time_t now);

#endif // _WIFIMANAGER_H_
