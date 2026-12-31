#include "config.h"
#ifdef USE_SENSOR_DUMMY
#include "common.h"
#include "sensor_dummy.h"

void Sensor_Dummy::begin(const char* _keyword, const char* _html_label, int _value, const char* _unit) {
  Base_Generic::begin(_keyword, _html_label);
  this->html_init_set = true;
  this->mqtt_stat_set = true;
  this->value = _value;
  sprintf(this->unit,"%s",_unit)
}

void Sensor_Dummy::loop(time_t now) {
  if ((now - this->measure_starttime) > REFRESHTIME) {
    this->measure_starttime = now;
    this->html_update_set = true;
  }
}

void Sensor_Dummy::html_init(String& _html_init) {
  _html_init += String("\"sens_") + this->keyword + String("\":{\"name\":\"") + this->keyword + 
   String("\",\"label\":\"") + this->html_label + String("\",\"unit\":\"\",\"val\":") + 
   String(this->value) + String("}");
}
/*
{
  "sens_temp_wohnzimmer": {
    "name": "temp_wohnzimmer",
    "label": "Wohnzimmer",
    "unit": "°C",
    "val": 21.4
  }
}
*/

void Sensor_Dummy::html_update(String& _html_update) {
  _html_update += String("\"sens_") + this->keyword + String("\": {\"val\": ") + String(this->value) + 
   String(" }");
}
/*
{
  "sens_temp_wohnzimmer": {
    "val": 21.8
  }
}
*/
void Sensor_Dummy::html_info(String& _html_info) {
  _html_info += String("\"tab_head_dummy\":\"Sensor\",\"tab_line1_dummy\":\"Dummy Sensor:#GPIO: A0\"");
}

void Sensor_Dummy::mqtt_stat(String& _mqtt_stat) {
  _mqtt_stat += String("\"Dummy\":") + String(this->value);
}

#endif // USE_SENSOR_DUMMY