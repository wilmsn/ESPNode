#include "config.h"
#ifdef USE_ACTOR_LEDMATRIX
#include "common.h"
#include "actor_ledmatrix.h"

void Actor_LEDMatrix::begin(const char* _keyword, const char* _label,
               bool _start_value, bool _on_value, bool _is_state, const char* _slider_keyword, 
               const char* _slider_label, uint8_t _slider_val) {
/*
       void begin(const char* _keyword, const char* _html_label,
               bool _start_value, bool _on_value, bool _is_state,
               uint8_t _slider_val, const char* _slider_html_label, 
               const char* _slider_keyword, bool _show_diagramm);
 */

  Switch_OnOff::begin(_keyword, _label, 
                      _start_value, _on_value, _is_state, 
                      _slider_keyword, _slider_label, 
                      _slider_val, false);
  matrix = new LED_Matrix(LEDMATRIX_DIN, LEDMATRIX_CLK, LEDMATRIX_CS, LEDMATRIX_DEVICES_X, LEDMATRIX_DEVICES_Y);
  matrix->begin();
  for (unsigned int address=0; address < LEDMATRIX_DEVICES_X * LEDMATRIX_DEVICES_Y ; address++) {
    matrix->displayTest(address, true);
    delay(200);
    matrix->displayTest(address, false);
  }
  matrix->setIntensityBase100(_slider_val);
  matrix->clear();
  if (LEDMATRIX_DEVICES_Y > 1) {
    matrix->setCursor(8,8);
  } else {
    matrix->setCursor(8,0);
  }
  matrix->print("init");
  matrix->display();
  delay(1000);
  matrix->clear();
  matrix->display();
  if (this->switch_is_on) {
    matrix->on();
  } else {
    matrix->off();
  }
  html_init_set = true;
  html_info_set = true;
  mqtt_info_set = false; 
}

void Actor_LEDMatrix::begin(const char* _keyword, const char* _label,
               bool _start_value, bool _on_value, bool _is_state, 
               const char* _slider_keyword, const char* _slider_label, uint8_t _slider_val,
               const char* _mqtt_line, const char* _mqtt_graph, bool _show_diagramm) {
                /*
       void begin(const char* _keyword, const char* _html_label,
               bool _start_value, bool _on_value, bool _is_state,
               uint8_t _slider_val, const char* _slider_html_label, 
               const char* _slider_keyword, bool _show_diagramm);
 */
  Switch_OnOff::begin(_keyword, _label, 
                      _start_value, _on_value, _is_state, 
                      _slider_keyword, _slider_label, 
                      _slider_val, _show_diagramm);
  mqtt_line = _mqtt_line;
  mqtt_graph = _mqtt_graph;
  
  matrix = new LED_Matrix(LEDMATRIX_DIN, LEDMATRIX_CLK, LEDMATRIX_CS, LEDMATRIX_DEVICES_X, LEDMATRIX_DEVICES_Y);
  matrix->begin();
  for (unsigned int address=0; address < LEDMATRIX_DEVICES_X * LEDMATRIX_DEVICES_Y ; address++) {
    matrix->displayTest(address, true);
    delay(200);
    matrix->displayTest(address, false);
  }
  matrix->setIntensityBase100(_slider_val);
  matrix->clear();
  if (LEDMATRIX_DEVICES_Y > 1) {
    matrix->setCursor(8,8);
  } else {
    matrix->setCursor(8,0);
  }
  matrix->print("init");
  matrix->display();
  delay(1000);
  matrix->clear();
  matrix->display();
  if (switch_is_on) {
    matrix->on();
  } else {
    matrix->off();
  }
  this->html_init_set = true;
  this->html_info_set = true;
  this->mqtt_info_set = true; 
}

bool Actor_LEDMatrix::set(const String& _cmnd, const String& _val) {
  bool retval = false;
  if (Switch_OnOff::set(_cmnd, _val)) {
    if (this->switch_is_on) {
        matrix->on();
    } else {
        matrix->off();
    }
    matrix->setIntensityBase100(this->slider_value);
    retval = true;
  } else {
    if ( _cmnd == mqtt_line ) {
      print_line(_val.c_str());
      graph_change_time = now;
      retval = true;
    }
    if ( _cmnd == mqtt_graph ) {
      print_graph(_val.c_str());
      graph_change_time = now;
      retval = true;
    }
  }
  return retval;
}

void Actor_LEDMatrix::html_info(String& _html_info) {
  Switch_OnOff::html_info(_html_info);
  this->append_comma(_html_info);
  _html_info += String("\"tab_head_matrix\":\"Matrixdislay\"") +
                String(",\"tab_line1_matrix\":\"CLK:#GPIO: ") + String(LEDMATRIX_CLK) + String("\"")+
                String(",\"tab_line2_matrix\":\"DIN:#GPIO: ") + String(LEDMATRIX_DIN) + String("\"")+
                String(",\"tab_line3_matrix\":\"CS: #GPIO: ") + String(LEDMATRIX_CS) + String("\"")+
                String(",\"tab_line4_matrix\":\"X Devices:# ") + String(LEDMATRIX_DEVICES_X) + String("\"")+
                String(",\"tab_line5_matrix\":\"Y Devices:# ") + String(LEDMATRIX_DEVICES_Y) + String("\"");
}

void Actor_LEDMatrix::html_init(String& _html_init) {
  Switch_OnOff::html_init(_html_init);
  _html_init += ",\"matrix_x\":";
//  _html_init += "32";
  _html_init += String(matrix->getNumDevicesX() * 8);
  _html_init += ",\"matrix_y\":";
//  _html_init += "8";
  _html_init += String(matrix->getNumDevicesY() * 8);
  _html_init += ",\"show_matrix\":1";
  _html_init += ",\"matrix\":\"";
  getMatrixFB(_html_init);
  _html_init += "\"";
}

void Actor_LEDMatrix::html_update(String& _html_update) {
  Switch_OnOff::html_update(_html_update);
  _html_update += ",\"matrix\":\"";
  getMatrixFB(_html_update);
  _html_update += "\"";
}

void Actor_LEDMatrix::mqtt_info(String& _mqtt_info) {
  _mqtt_info += String("\"Display-HW\":\"MAX7219 / MAX7221\"");
}

void Actor_LEDMatrix::mqtt_stat(String& _mqtt_stat) {
  _mqtt_stat += String("\"") + keyword + String("\":") + String(switch_is_on?"1":"0");
}

void Actor_LEDMatrix::loop(time_t now) {
  Switch_OnOff::loop(now);
  if ( graph_change_time > 0 && now - graph_change_time > 2 ) {
    matrix->display();
    String myjson = String("{");
    this->html_update(myjson);
    myjson += String("}");
    sendWsMessage(myjson);
    graph_change_time = 0;
  }
}

void Actor_LEDMatrix::print_line(const char* rohtext ) {
  unsigned int cursor_x, cursor_y;
  char linetext[LINE_SIZE];
  uint8_t line = rohtext[0]-'0';
  uint8_t offset = (rohtext[1]-'0')*10 + (rohtext[2]-'0');
  uint8_t font = (rohtext[3]-'0');
  unsigned char changemode = rohtext[4]-'0';
  uint8_t textallign = rohtext[5];
  uint8_t textlen = strlen(rohtext)-6;
  if (textlen > LINE_SIZE -1) textlen = LINE_SIZE -1;
  if (textlen > 0) {
    memcpy( linetext, &rohtext[6], textlen );
    linetext[textlen]='\0';
  } else {
    linetext[0]='\0';
  }
  switch (changemode) {
 /*   case 9:      // Sprite
      {
        for (int x1 = 0; x1 < 6; x1++) {
          for (int x2 = 0; x2 < 6; x2++) {
            drawSprite( (byte*)&sprite[x2], x1 * 6 + x2, (line-1)*8, 8, 8 );
            matrix.display();
            delay(LED_MATRIX_ANIM_DELAY);
          }
        }            
      }
    break; */
    case 0:      // just wipe
      {
        matrix->clear(0,(line-1)*8,31,line*8-1);            
      }
    default:
    {} // do nothing
  }
  matrix->setFont(font);
  switch (line) {
    case 2:
      cursor_y = 8;
    break;
    case 3:
      cursor_y = 17;
    break;
    default:
      cursor_y = 0;
  }
  cursor_x = offset;
  if (textallign == 'L') {
    matrix->setCursor(cursor_x, cursor_y);
  }
  if (textallign == 'R') {
    cursor_x = matrix->getNumDevicesX()*8 - matrix->getSize(linetext) - offset;
    matrix->setCursor(cursor_x,cursor_y);
  }
  matrix->print(linetext); 
  matrix->display();
}

void Actor_LEDMatrix::print_graph(const char* rohtext ) {
  unsigned int length = strlen(rohtext);
  for (unsigned int pos = 0; pos + 5 <= length; pos += 5) {
    unsigned int cur_x = (rohtext[pos] - '0') * 10 + (rohtext[pos + 1] - '0');
    unsigned int cur_y = (rohtext[pos + 2] - '0') * 10 + (rohtext[pos + 3] - '0');
    matrix->setPixel(cur_x, cur_y, rohtext[pos + 4] - '0');
  }
  matrix->display();
}

void Actor_LEDMatrix::getMatrixFB(String& fb_cont) {
  unsigned int dotx = matrix->getNumDevicesX() * 8;
  unsigned int doty = matrix->getNumDevicesY() * 8;  
  for (unsigned int y=0; y<doty; y++) {
    for (unsigned int x=0; x<dotx; x++) {
      fb_cont += matrix->getPixel(x,y)? "1" : "0";
    }
  }
}
#endif // USE_LED_MATRIX