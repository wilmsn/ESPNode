#ifndef _PREFS_H_
#define  _PREFS_H_

#include <Arduino.h>
#include "config.h"
#include "common.h"
#ifdef ESP32
#include <Preferences.h>
#endif
#ifdef ESP8266
#include "Preferences8266.h"
#endif

extern Preferences preferences;
void prefs_init();
void store_prefs();
void load_prefs();

#endif