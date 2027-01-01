#include "config.h"
#ifdef USE_MATRIX_UHR
#include "common.h"
#include "actor_matrix_uhr.h"

void Actor_Matrix_Uhr::begin(const char* _keyword, const char* _label,
               bool _start_value, bool _on_value, bool _is_state,
               const char* _slider_keyword, const char* _slider_label, uint8_t _slider_val) {
  Actor_LEDMatrix::begin(_keyword, _label,
               _start_value, _on_value, _is_state, _slider_keyword,
               _slider_label, _slider_val);
}


void Actor_Matrix_Uhr::loop(time_t now) {
  Actor_LEDMatrix::loop(now);
  if (last_min != timeinfo.tm_min ) {
    last_min = timeinfo.tm_min; 
    char time_str[12];
    snprintf_P(time_str, 12, PSTR("10220L%02u:%02u"), timeinfo.tm_hour, timeinfo.tm_min);
    //snprintf(time_str, 12, "10020L123456");
    this->print_line(time_str);
    write2log(LOG_WEB,1,time_str);
    this->html_update_set = true;
  }
}

















#endif // USE_MATRIX_UHR