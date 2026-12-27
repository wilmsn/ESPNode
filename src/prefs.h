#ifndef _PREFS_H_
#define  _PREFS_H_

#include <Arduino.h>
#include <Preferences.h>

extern Preferences preferences;
void prefs_init();
void store_prefs();
void load_prefs();

#endif