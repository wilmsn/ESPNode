#include "common.h"

Preferences preferences;
unsigned short magicno = 0;

void prefs_init() {
  magicno         = MAGICNO;
  wifi_ssid       = "";
  wifi_pass       = "";
  tz_info         = TZ_INFO;
  loop_alarmtime  = LOOP_ALARMTIME;
  do_log_module   = DO_LOG_MODULE;
  do_log_web      = DO_LOG_WEB;
  do_log_system   = DO_LOG_SYSTEM;
  do_log_critical = DO_LOG_CRITICAL;
#if defined(MQTT_ENABLED)
  do_mqtt          = MQTT_ACTIVE;
  mqtt_server      = MQTT_SERVER;
  mqtt_client      = MQTT_CLIENT;
  mqtt_topic_part2 = MQTT_TOPICP2;
  do_log_mqtt      = DO_LOG_MQTT;
#endif
#if defined(RF24GW_ENABLED)
  do_rf24gw         = RF24GW;
  rf24gw_hub_server = RF24GW_HUB_SERVER;
  rf24gw_hub_port   = RF24GW_HUB_UDP_PORTNO;
  rf24gw_gw_port    = RF24GW_GW_UDP_PORTNO;
  rf24gw_gw_no      = RF24GW_NO;
  do_log_rf24       = DO_LOG_RF24;
#endif

  if (!preferences.begin("settings", false)) {
    write2log(LOG_CRITICAL, 1, "Preferences konnten nicht geöffnet werden!");
    return;
  }

  unsigned short storedMagic = preferences.getUShort("magicno", 0);
  if (storedMagic == MAGICNO) {
    preferences.end();
    load_prefs();
  } else {
    preferences.clear();  // echter Factory Reset (entfernt auch Alt-Keys)
    preferences.end();
    store_prefs();
  }
}

void load_prefs() {
  if (!preferences.begin("settings", true)) {  // read-only reicht beim Laden
    write2log(LOG_CRITICAL, 1, "Preferences konnten zum Lesen nicht geöffnet werden!");
    return;
  }
  magicno         = preferences.getUShort("magicno", 0);
  wifi_ssid       = preferences.getString("wifi_ssid", "");
  wifi_pass       = preferences.getString("wifi_pass", "");
  tz_info         = preferences.getString("tz_info", TZ_INFO);
  loop_alarmtime  = preferences.getUInt("loop_alarmtime", LOOP_ALARMTIME);
  do_log_module   = preferences.getBool("do_log_module", DO_LOG_MODULE);
  do_log_web      = preferences.getBool("do_log_web", DO_LOG_WEB);
  do_log_system   = preferences.getBool("do_log_system", DO_LOG_SYSTEM);
  do_log_critical = preferences.getBool("do_log_critical", DO_LOG_CRITICAL);
#if defined(MQTT_ENABLED)
  do_mqtt          = preferences.getBool("do_mqtt", MQTT_ACTIVE);
  mqtt_server      = preferences.getString("mqtt_server", MQTT_SERVER);
  mqtt_client      = preferences.getString("mqtt_client", MQTT_CLIENT);
  mqtt_topic_part2 = preferences.getString("mqtt_topic_part2", MQTT_TOPICP2);
  do_log_mqtt      = preferences.getBool("do_log_mqtt", DO_LOG_MQTT);
#endif
#if defined(RF24GW_ENABLED)
  do_rf24gw         = preferences.getBool("do_rf24gw", RF24GW);
  rf24gw_hub_server = preferences.getString("rf24gw_hub_server", RF24GW_HUB_SERVER);
  rf24gw_hub_port   = preferences.getUInt("rf24gw_hub_port", RF24GW_HUB_UDP_PORTNO);
  rf24gw_gw_port    = preferences.getUInt("rf24gw_gw_port", RF24GW_GW_UDP_PORTNO);
  rf24gw_gw_no      = preferences.getUInt("rf24gw_gw_no", RF24GW_NO);
  do_log_rf24       = preferences.getBool("do_log_rf24", DO_LOG_RF24);
#endif
  preferences.end();
}

void store_prefs() {
  Serial.println("Preferences werden gespeichert bzw. initialisiert...");
  if (!preferences.begin("settings", false)) {
    write2log(LOG_CRITICAL, 1, "Preferences konnten zum Schreiben nicht geöffnet werden!");
    return;
  }
  magicno = MAGICNO;
  preferences.putUShort("magicno", MAGICNO);
  preferences.putString("wifi_ssid", wifi_ssid);
  preferences.putString("wifi_pass", wifi_pass);
  preferences.putString("tz_info", tz_info);
  preferences.putUInt("loop_alarmtime", loop_alarmtime);
  preferences.putBool("do_log_module", do_log_module);
  preferences.putBool("do_log_web", do_log_web);
  preferences.putBool("do_log_system", do_log_system);
  preferences.putBool("do_log_critical", do_log_critical);
#if defined(MQTT_ENABLED)
  preferences.putBool("do_mqtt", do_mqtt);
  preferences.putString("mqtt_server", mqtt_server);
  preferences.putString("mqtt_client", mqtt_client);
  preferences.putString("mqtt_topic_part2", mqtt_topic_part2);
  preferences.putBool("do_log_mqtt", do_log_mqtt);
#endif
#if defined(RF24GW_ENABLED)
  preferences.putBool("do_rf24gw", do_rf24gw);
  preferences.putString("rf24gw_hub_server", rf24gw_hub_server);
  preferences.putUInt("rf24gw_hub_port", rf24gw_hub_port);
  preferences.putUInt("rf24gw_gw_port", rf24gw_gw_port);
  preferences.putUInt("rf24gw_gw_no", rf24gw_gw_no);
  preferences.putBool("do_log_rf24", do_log_rf24);
#endif
  preferences.end();
}
