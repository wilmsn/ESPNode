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

  void begin(const char* _keyword, const char* _label,
             bool _start_value, bool _on_value, bool _is_state,
             const char* _slider_keyword, const char* _slider_label, uint8_t _slider_val);


  void loop(time_t now);

private:

  int last_min;
};

#endif // _ACTOR_MATRIX_UHR_H_