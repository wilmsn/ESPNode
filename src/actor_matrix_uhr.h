#ifndef _ACTOR_MATRIX_UHR_H_
#define _ACTOR_MATRIX_UHR_H_
//#include "config.h"
#include "actor_ledmatrix.h"
#define USE_LED_MATRIX

#ifndef RTC_DS1302_RES
#define RTC_DS1302_RES  21
#endif

#ifndef RTC_DS1302_DAT
#define RTC_DS1302_DAT  22
#endif

#ifndef RTC_DS1302_CLK
#define RTC_DS1302_CLK  23
#endif


class Actor_Matrix_Uhr : public Actor_LEDMatrix {

public:

  void begin(const char* _html_place, const char* _label, const char* _keyword,
             bool _start_value, bool _on_value, bool _is_state, uint8_t _slider_val, uint8_t _slider_no, 
             const char* _slider_label, const char* _slider_keyword);


  void loop(time_t now);
};

#endif // _ACTOR_MATRIX_UHR_H_