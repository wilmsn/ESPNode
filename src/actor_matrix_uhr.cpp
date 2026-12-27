#include "config.h"
#ifdef USE_MATRIX_UHR
#include "common.h"
#include "actor_matrix_uhr.h"
#include <RtcDS1302.h>


// CONNECTIONS:
// DS1302 CLK/SCLK --> 5
// DS1302 DAT/IO --> 4
// DS1302 RST/CE --> 2
// DS1302 VCC --> 3.3v - 5v
// DS1302 GND --> GND


#ifdef HAS_RTC
ThreeWire myWire(22,21,25); // DAT, CLK, RST
//ThreeWire myWire(3,2,1); // DAT, CLK, RST
//ThreeWire myWire(4,5,2); // IO, SCLK, CE
RtcDS1302<ThreeWire> Rtc(myWire);
#endif

time_t last_time_update;

void Actor_Matrix_Uhr::begin(const char* _html_place, const char* _label, const char* _keyword,
               bool _start_value, bool _on_value, bool _is_state, uint8_t _slider_val, uint8_t _slider_no, 
               const char* _slider_label, const char* _slider_keyword) {
  Actor_LEDMatrix::begin(_html_place, _label, _keyword,
               _start_value, _on_value, _is_state, _slider_val,
               _slider_label, _slider_keyword);
#ifdef HAS_RTC
  Rtc.Begin();
  RtcDateTime compiled = RtcDateTime(__DATE__, __TIME__);
  Rtc.SetDateTime(compiled);
  if (!Rtc.IsDateTimeValid()) {
    Serial.println("RTC lost confidence in the DateTime!");
    Rtc.SetDateTime(compiled);
  }
  if (!Rtc.GetIsRunning()) {
    Serial.println("RTC was not actively running!");
    Rtc.SetIsRunning(true);
  }
  RtcDateTime now = Rtc.GetDateTime();
  if (now < compiled) {
    Serial.println("RTC is older than compile time!  (Updating DateTime)");
    Rtc.SetDateTime(compiled);
  } else if (now > compiled) {
    Serial.println("RTC is newer than compile time. (this is expected)");
  } else if (now == compiled) {
    Serial.println("RTC is the same as compile time! (not expected but all is fine)");
  }
#endif
}


void Actor_Matrix_Uhr::loop(time_t now) {
  Actor_LEDMatrix::loop(now);
  if ( now - last_time_update > 60 ) {
    char time_str[12];
#ifdef HAS_RTC
    if (Rtc.GetIsRunning()) {
      RtcDateTime rtc_now = Rtc.GetDateTime();
      snprintf_P(time_str, 12, PSTR("1002L%02u:%02u"), rtc_now.Hour(), rtc_now.Minute());
    } else {
#endif      
      snprintf_P(time_str, 12, PSTR("1002L%02u:%02u"), timeinfo.tm_hour, timeinfo.tm_min);
#ifdef HAS_RTC
    }
#endif
    print_line(time_str);
    last_time_update = now;
  }
}

















#endif // USE_MATRIX_UHR