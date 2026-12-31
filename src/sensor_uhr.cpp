#include "config.h"
#ifdef USE_SENSOR_UHR
#include "common.h"
#include "sensor_uhr.h"

void Sensor_Uhr::begin(const char* _keyword, const char* _html_label) {
  Base_Generic::begin(_keyword, _html_label);
  this->html_init_set = true;
}

void Sensor_Uhr::loop(time_t now) {
  if (last_min != timeinfo.tm_min ) {
    last_min = timeinfo.tm_min; 
    this->measure_starttime = now;
    this->html_update_set = true;
    snprintf(this->timestr, 20, "%02d.%02d.%04d %02d:%02d", timeinfo.tm_mday,
             timeinfo.tm_mon +1, timeinfo.tm_year +1900, timeinfo.tm_hour, timeinfo.tm_min);
  }
}

void Sensor_Uhr::html_init(String& _html_init) {
  _html_init += "\"text_";
  _html_init += this->keyword;
  _html_init += "\":{\"name\":\"";
  _html_init += this->keyword;
  _html_init += "\",\"label\":\"";
  _html_init += this->html_label;
  _html_init += "\",\"val\":\"";
  _html_init += this->timestr;
  _html_init += "\"}";
}

void Sensor_Uhr::html_update(String& _html_update) {
  _html_update += "\"text_";
  _html_update += this->keyword;
  _html_update += "\": {\"val\": \"";
  _html_update += this->timestr;
  _html_update += "\" }";
}

#endif // USE_SENSOR_Uhr