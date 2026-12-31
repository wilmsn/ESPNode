#include "config.h"
#ifdef USE_SWITCH_ONOFF
#include "common.h"
#include "switch_onoff.h"

Switch_OnOff::Switch_OnOff(){
  this->hw_pin1 = 0;
  this->hw_pin2 = 0;
  this->hw_pin1_used = false;
  this->hw_pin2_used = false;
  this->html_init_set = true;
  this->html_info_set = true;
}

void Switch_OnOff::begin(const char* _keyword, const char* _html_label,
                         bool _start_value, bool _on_value, bool _is_state, 
                         uint8_t _hw_pin_relais, bool _taster_ruhezustand, 
                         uint8_t _hw_pin2_taster, bool _show_diagramm) {
  this->hw_pin2 = _hw_pin2_taster;                    
  pinMode(this->hw_pin2, INPUT);
  this->hw_pin2_used = false;
  this->taster_ruhezustand = _taster_ruhezustand;
  this->taster_used = true;
  // Imitialisierung über  Fall 2
  begin(_keyword, _html_label, _start_value, _on_value, _is_state, this->hw_pin1, _show_diagramm);
}


// Startet als Schalter mit Regler der einen HW-Pin mittels PWM steuert
// Fall 5
void Switch_OnOff::begin(const char* _keyword, const char* _html_label,
                         bool _start_value, bool _on_value, bool _is_state, 
                         uint8_t _hw_pin1, uint8_t _slider_val, 
                         uint8_t _slider_max_val, const char* _slider_html_label, 
                         const char* _slider_keyword, bool _show_diagramm) {
  this->hw_pin1 = _hw_pin1;
  pinMode(this->hw_pin1, OUTPUT);
  this->hw_pin1_used =true;
  // Imitialisierung über  Fall 4
  begin(_keyword, _html_label, _start_value, _on_value, _is_state, _slider_val, _slider_max_val,
        _slider_html_label, _slider_keyword, _show_diagramm);
}

// Startet als Schalter mit Regler ohne HW Bezug
// Fall 4
void Switch_OnOff::begin(const char* _keyword, const char* _html_label, 
                         bool _start_value, bool _on_value, bool _is_state, 
                         uint8_t _slider_val, uint8_t _slider_max_val,
                         const char* _slider_html_label, const char* _slider_keyword, bool _show_diagramm) {
  this->slider_used = true;
  this->slider_value = _slider_val;
  this->slider_max_value = _slider_max_val;
  this->slider_html_label = _slider_html_label;
  this->slider_keyword = _slider_keyword;
  // Initialisierung über Fall 1
  begin(_keyword, _html_label, _start_value, _on_value, _is_state, _show_diagramm);
}

// Startet als Schalter der zwei HW-Pins steuert
// Fall 3
void Switch_OnOff::begin(const char* _keyword, const char* _label,
                         bool _start_value, bool _on_value, bool _is_state, 
                         uint8_t _hw_pin1, uint8_t _hw_pin2,
                         bool _show_diagramm) {
  this->hw_pin2 = _hw_pin2;
  this->hw_pin2_used = true;
  pinMode(this->hw_pin2, OUTPUT);
  // Initialisierung über Fall 2
  begin(_keyword, _label, _start_value, _on_value, _is_state, _hw_pin1, _show_diagramm);
}

// Startet als Schalter der einen HW-Pin steuert
// Fall 2
void Switch_OnOff::begin(const char* _keyword, const char* _html_label,
                        bool _start_value, bool _on_value, bool _is_state, 
                        uint8_t _hw_pin1, bool _show_diagramm) {
  this->hw_pin1 = _hw_pin1;
  pinMode(this->hw_pin1, OUTPUT);
  this->hw_pin1_used = true;
  // Initialisierung über Fall 1
  begin(_keyword, _html_label, _start_value, _on_value, _is_state, _show_diagramm);
}

// Fall 1: Schalter ohne HW-Pin
void Switch_OnOff::begin(const char* _keyword, const char* _html_label,
                         bool _start_value, bool _on_value, bool _is_state,
                         bool _show_diagramm) {
  Base_Generic::begin(_keyword, _html_label);
  this->mqtt_stat_set = true;
  this->on_value = _on_value;
  this->switch_is_on = _start_value;
  this->is_state = _is_state;
  do_switch(switch_is_on);
  if (_show_diagramm) {
    this->diagramm_used = true;
    this->diagrammstore = malloc(24);
    memset(this->diagrammstore, 0, 24);
  }
  if (this->hw_pin1_used) {
    this->mqtt_info_set = true;
#ifdef ESP8266
  analogWriteRange(255);
#endif
  }
}

void Switch_OnOff::do_switch(bool new_state) {
  if (new_state) {
    store_diagramm(new_state);
    if (this->slider_used) {
      if (this->hw_pin1_used) {
        if (this->on_value) {
          analogWrite(this->hw_pin1, (constrain(this->slider_value, 0, 100) * 255 / 100));
        } else {
          analogWrite(this->hw_pin1, 255 - (constrain(this->slider_value, 0, 100) * 255 / 100));
        }
      }
    } else {
      if (this->hw_pin1_used) {
        digitalWrite(this->hw_pin1, this->on_value);
      }
      if (this->hw_pin2_used) {
        digitalWrite(this->hw_pin2, this->on_value);
      }
    }
  } else {
    if (this->slider_used) {
      if (this->hw_pin1_used) {
        if (this->on_value) {
          analogWrite(this->hw_pin1, 0);
        } else {
          analogWrite(this->hw_pin1, 255);
        }
      }
    } else {
      if (this->hw_pin1_used) {
        digitalWrite(this->hw_pin1, !this->on_value);
      }
      if (this->hw_pin2_used) {
        digitalWrite(this->hw_pin2, !this->on_value);
      }
    }
  }
  this->switch_is_on = new_state;
  this->state = String(this->switch_is_on ? "1" : "0");
  html_update_set = true;
  this->mqtt_stat_str = String("\"") + this->keyword + String("\":") + String(this->switch_is_on ? "1" : "0");
  if (this->slider_used) {
    this->mqtt_stat_str += String(",\"") + this->slider_keyword + String("\":") + String(this->slider_value);
  }
  this->mqtt_stat_changed = true;
}

bool Switch_OnOff::set(const String& _cmnd, const String& _val) {
  bool retval = false;
  if (keyword_match(_cmnd)) {
    if ((_val == "0") || (_val == "aus") || (_val == "Aus") || (_val == "off") || (_val == "Off")) {
      do_switch(false);
      this->off_minute = 0;
      this->timer_min = 0;
      retval = true;
    } else if ((_val == "1") || (_val == "ein") || (_val == "Ein") || (_val == "on") || (_val == "On")) {
      do_switch(true);
      this->off_minute = 0;
      this->timer_min = 0;
      retval = true;
    } else if ((_val == "2") || (_val == "umschalten") || (_val == "Umschalten") || (_val == "toggle") || (_val == "Toggle")) {
      do_switch(!this->switch_is_on);
      this->off_minute = 0;
      this->timer_min = 0;
      retval = true;
    } else if (_val == "1h" || _val == "2h" || _val == "3h" || _val == "4h" || _val == "5h" || _val == "6h") {
      uint16_t dur_min = (_val[0] - '0') * 60;
      this->off_minute = minutes + dur_min + SWITCHTIMERADD;
      this->timer_min = dur_min;
      do_switch(true);
      retval = true;
    }
  } else {
    if (slider_used && (_cmnd == slider_keyword)) {
      slider_value = _val.toInt();
      do_switch(switch_is_on);
      retval = true;
    }
    if (_cmnd == "?" || _cmnd == "help") {
      json_stat_header(stat_str);
      stat_str += "\"Schalten:\"";
      json_stat_header(stat_str);
      stat_str += String("\"<") + this->keyword + String(">:<1|ein|0|aus|2|umschalten|<1..6>h>\"");
      if (slider_used) {
        json_stat_header(stat_str);
        stat_str += "\"Dimmen:\"";
        json_stat_header(stat_str);
        stat_str += String("\"") + this->slider_keyword + String(":<0 ... ") + String(this->slider_max_value) + String(">\"");
      }
      retval = false;
    }
  }
  return retval;
}

void Switch_OnOff::html_info(String& _html_info) {
  if (!hw_pin1_used && !hw_pin2_used) {
    return;
  }

  append_comma(_html_info);
  _html_info += String("\"tab_head_") + this->keyword + String("\":\"Switch On Off\"") +
                String(",\"tab_line1_") + this->keyword + String("\":\"") +
                this->html_label + String(" (") + this->keyword + String("):#GPIO ") + String(this->hw_pin1);
  _html_info += slider_used ? " (PWM)\"" : "\"";

  if (hw_pin2_used) {
    _html_info += String(",\"tab_line2_") + this->keyword + String("\":\"") +
                  this->html_label + String(":#GPIO ") + String(this->hw_pin2);
    _html_info += slider_used ? " (PWM)\"" : "\"";
  }
}

void Switch_OnOff::html_init(String& _html_init) {
  uint16_t rem_min = (this->switch_is_on && timer_min > 0 && off_minute > minutes) ? (off_minute - minutes) : 0;
  uint8_t prog = (this->switch_is_on && timer_min > 0) ? this->timer_progress() : 0;

  _html_init += String("\"sw_") + this->keyword + String("\":{") +
                String("\"name\":\"") + this->keyword + String("\"") +
                String(",\"label\":\"") + this->html_label + String("\"") +
                String(",\"val\":") + String(this->switch_is_on ? "1" : "0");
  if (slider_used) {
    _html_init += String(",\"slider\":{\"name\":\"") + this->slider_keyword +
                  String("\",\"label\":\"") + this->slider_html_label +
                  String("\",\"min\":0,\"max\":") + String(this->slider_max_value) +
                  String(",\"val\":") + String(this->slider_value) + String("}");
  }
  _html_init += String(",\"progress\":") + String(prog) +
                String(",\"timer\":") + String(rem_min);
  if (diagramm_used) {
    _html_init += ",";
    diagramm2web(_html_init);
  }
  _html_init += "}";
}

void Switch_OnOff::html_update(String& _html_update) {
  uint16_t rem_min = 0;
  uint8_t prog = 0;
  if (timer_min > 0) {
    if (this->switch_is_on) {
      rem_min = (off_minute > minutes) ? (off_minute - minutes) : 0;
      prog = this->timer_progress();
    } else {
      this->timer_min = 0;
    }
  }

  _html_update += String("\"sw_") + this->keyword + String("\":{") +
                  String("\"name\":\"") + this->keyword + String("\"") +
                  String(",\"val\":") + String(this->switch_is_on ? "1" : "0");
  if (slider_used) {
    _html_update += String(",\"slider\":{\"val\":") + String(this->slider_value) + String("}");
  }
  _html_update += String(",\"progress\":") + String(prog) +
                  String(",\"timer\":") + String(rem_min) +
                  String("}");
}

void Switch_OnOff::mqtt_stat(String& _mqtt_stat) {
  _mqtt_stat += String("\"") + this->keyword + String("\":") + String(this->switch_is_on ? "1" : "0");
}

void Switch_OnOff::mqtt_info(String& _mqtt_info) {
  if (hw_pin1_used && hw_pin2_used) {
    _mqtt_info = String("\"GPIO_") + this->keyword + String("\":\"") + String(this->hw_pin1) + String("; ") + String(this->hw_pin2);
    _mqtt_info += slider_used ? " (PWM)\"" : "\"";
    mqtt_info_set = true;
  } else if (hw_pin1_used) {
    _mqtt_info = String("\"GPIO_") + keyword + String("\":\"") + String(hw_pin1);
    _mqtt_info += slider_used ? " (PWM)\"" : "\"";
    mqtt_info_set = true;
  }
}

bool Switch_OnOff::do_dia_store(int min) {
  switch (min) {
    case 0:
    case 8:
    case 15:
    case 23:
    case 30:
    case 38:
    case 45:
    case 53:
      return true;
    default:
      return false;
  }
}

void Switch_OnOff::store_diagramm(bool invalue) {
  bool ovfl1 = false;
  bool ovfl2 = invalue;
  if (diagramm_used) {
    if (do_dia_store(timeinfo.tm_min)) {
      for (int i = 0; i < 24; i++) {
        ovfl1 = ((uint8_t*)diagrammstore)[i] & 0b10000000;
        ((uint8_t*)diagrammstore)[i] = (((uint8_t*)diagrammstore)[i] << 1) | ovfl2;
        ovfl2 = ovfl1;
      }
    } else {
      ((uint8_t*)diagrammstore)[0] |= invalue;
    }
  }
}

void Switch_OnOff::diagramm2web(String& myjson) {
  if (diagramm_used) {
    myjson += "\"dia\":\"";
    for (int n = 0; n < 24; n++) {
      uint8_t myhour = ((uint8_t*)diagrammstore)[n];
      for (uint8_t bit = 0; bit < 8; bit++) {
        myjson += (myhour & (1u << bit)) ? "1" : "0";
      }
    }
    myjson += "\"";
  }
}

void Switch_OnOff::loop(time_t now) {
  if (taster_used) {
    if ((digitalRead(hw_pin2) != taster_ruhezustand) && (now - taster_pressed_time > 30)) {
      do_switch(!switch_is_on);
      taster_pressed_time = now;
    }
  }
  if (timeinfo.tm_min != old_min) {
    bool send_timer = false;
    bool send_dia = false;

    if (off_minute > 0 && off_minute <= minutes && timer_min > 0) {
      do_switch(false);
      off_minute = 0;
      timer_min = 0;
      send_timer = true;
    } else if (timer_min > 0) {
      send_timer = true;
    }

    if (diagramm_used && do_dia_store(timeinfo.tm_min)) {
      store_diagramm(switch_is_on);
      send_dia = true;
    }

    if (send_timer || send_dia) {
      uint16_t rem_min = (this->switch_is_on && timer_min > 0 && off_minute > minutes) ? (off_minute - minutes) : 0;
      uint8_t prog = (this->switch_is_on && timer_min > 0) ? timer_progress() : 0;
      String tmpjson = String("{\"sw_") + this->keyword + String("\":{") +
                       String("\"name\":\"") + this->keyword + String("\"") +
                       String(",\"val\":") + String(this->switch_is_on ? "1" : "0") +
                       String(",\"progress\":") + String(prog) +
                       String(",\"timer\":") + String(rem_min);
      if (send_dia) {
        tmpjson += ",";
        diagramm2web(tmpjson);
      }
      tmpjson += "}}";
      sendWsMessage(tmpjson);
    }
    old_min = timeinfo.tm_min;
  }
}

uint8_t Switch_OnOff::timer_progress() {
  uint8_t retval = 0;
  if (timer_min > 0 && off_minute > minutes) {
    uint16_t progress = off_minute - minutes;
    progress = (100 * progress) / timer_min;
    retval = progress;
  }
  return retval;
}

#endif  // USE_SWITCH_ONOFF
