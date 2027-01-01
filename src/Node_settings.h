#ifndef _NODE_SETTINGS_H_
#define _NODE_SETTINGS_H_

/******************************************************
The following settings ca be used for the individual node:
(m) = mandatory to enable; (o) = optional

++++++++Serial Debugging:+++++++++++
Enable Web Debugging
(o) #define DEBUG_SERIAL_WEB
Enable MQTT Debugging
(o) #define DEBUG_SERIAL_MQTT
Enable RF24 debugging
(o) #define DEBUG_SERIAL_RF24
Enable Modul debugging
(o) #define DEBUG_SERIAL_MODULE

++++++++RF24:+++++++++++
RF24 Gateway:
(m) #define RF24GW_NO   <Gateway ID>  //enables the gateway


******************************************************/
//****************************************************
// Produktive Nodes
//****************************************************
#if defined(NODE_FLUR)
#ifndef HOSTNAME

#define USE_SWITCH_ONOFF
#include "switch_onoff.h"
#define USE_SENSOR_18B20
#include "sensor_18B20.h"

#define HOSTNAME                 "FlurNode"
#define HOST_DISCRIPTION         "Der Node im Flur: Hintergrundbeleuchtung"
#define MAGICNO                  344

#define MODULE1_DEFINITION       Switch_OnOff module1;
#define MODULE1_BEGIN_STATEMENT  module1.begin("sw1", "Flurlicht", "licht", "licht", false, true, true, 0, 150, 255, 1, "Helligkeit", "intensity", "intensity", true);

#define MODULE2_DEFINITION       Sensor_18B20 module2;
#define MODULE2_BEGIN_STATEMENT  module2.begin("out1","Temperatur","Temperatur");

#define MQTT_CLIENT              "flurnode"
#define MQTT_TOPICP2             "flurnode"

#define RF24GW_HUB_SERVER        "rpi1.fritz.box"
#define RF24GW_NO                102

#else
#error "ERROR: Doppelte Node Definition: Es darf nur ein Node definiert werden!"
#endif
#endif //NODE_FLUR
//****************************************************
#if defined(NODE_TERASSE)
#ifndef HOSTNAME

#define USE_SWITCH_ONOFF
#include "switch_onoff.h"
#define USE_SENSOR_18B20
#include "sensor_18B20.h"

//#define DEBUG_SERIAL_MODULE
//#define DEBUG_SERIAL_WEB

#define MAGICNO                  200

#define HOSTNAME                 "TerassenNode"
#define HOST_DISCRIPTION         "Der Node auf der Terasse"

#define MODULE1_DEFINITION       Switch_OnOff module1;
#define MODULE1_BEGIN_STATEMENT  module1.begin("sw1", "Terasse", "terasse", "terasse", false, false, false, 2, true);

#define MODULE2_DEFINITION       Switch_OnOff module2;
#define MODULE2_BEGIN_STATEMENT  module2.begin("sw2", "Balkon", "balkon", "balkon", false, false, false, 0, true);

#define MODULE3_DEFINITION       Sensor_18B20 module3;
#define MODULE3_BEGIN_STATEMENT  module3.begin("out1","Temperatur","Temperatur");

#define MQTT_CLIENT              "terassennode"
#define MQTT_TOPICP2             "terassennode"

#define RF24GW_HUB_SERVER        "rpi1.fritz.box"
#define RF24GW_NO                104

#else
#error "ERROR: Doppelte Node Definition: Es darf nur ein Node definiert werden!"
#endif
#endif //NODE_TERASSE
//*****************************************************
#if defined(NODE_TEICH)
#ifndef HOSTNAME

#define USE_SWITCH_ONOFF
#include "switch_onoff.h"
#define USE_SENSOR_18B20
#include "sensor_18B20.h"

#define HOSTNAME                 "TeichNode"
#define HOST_DISCRIPTION         "Der Node zur Steuerung der Teichpumpe"
#define MAGICNO                  416

#define MODULE1_DEFINITION       Switch_OnOff module1;
#define MODULE1_BEGIN_STATEMENT  module1.begin("sw1", "Teichpumpe", "pumpe", false, false, true, 0, 2, true);

#define MODULE2_DEFINITION       Sensor_18B20 module2;
#define MODULE2_BEGIN_STATEMENT  module2.begin("out1","Temperatur","temperatur");

#define MQTT_CLIENT              "teichnode"
#define MQTT_TOPICP2             "teichnode"

#define RF24GW_HUB_SERVER        "rpi1.fritz.box"
#define RF24GW_NO                101

#else
#error "ERROR: Doppelte Node Definition: Es darf nur ein Node definiert werden!"
#endif
#endif //NODE_TEICH
//-----------------------------------------------------
#if defined(NODE_WOHNZIMMERLICHT)
#ifndef HOSTNAME

#define USE_SWITCH_ONOFF
#include "switch_onoff.h"

#define MAGICNO                  200
#define DEBUG_SERIAL_WEB
#define DEBUG_SERIAL_MODULE
#define DEBUG_SERIAL_MQTT

#define HOSTNAME                 "WohnzimmerLicht"
#define HOST_DISCRIPTION         "Das Licht im Wohnzimmer"

#define MODULE1_DEFINITION       Switch_OnOff module1;
#define MODULE1_BEGIN_STATEMENT  module1.begin("sw1", "Wohnzimmerlicht", "wohnzimmerlicht", "wohnzimmerlicht", false, false, false, 12, true);

#define MODULE2_DEFINITION       Switch_OnOff module2;
#define MODULE2_BEGIN_STATEMENT  module2.begin("sw2", "WohnzimmerTest", "wohnzimmertest", "wohnzimmertest", false, false, false, 13, true);

#define MQTT_CLIENT              "wohnzimmerlicht"
#define MQTT_TOPICP2             "wohnzimmerlicht"

#else
#error "ERROR: Doppelte Node Definition: Es darf nur ein Node definiert werden!"
#endif
#endif //NODE_WOHNZIMMERLICHT
//*****************************************************
#if defined(NODE_WOHNZIMMER)
#ifndef HOSTNAME

#define USE_ACTOR_LEDMATRIX
#include "actor_ledmatrix.h"

//#define USE_SENSOR_18B20
//#include "sensor_18B20.h"

#define HOSTNAME                 "wohnzimmernode"
#define HOST_DISCRIPTION         "Node mit LED Matrix"
#define MAGICNO                  288
#define DO_LOG_CRITICAL          true

#define MODULE1_DEFINITION       Actor_LEDMatrix module1;
#define MODULE1_BEGIN_STATEMENT  module1.begin("display", "Anzeige", true, true, true, 3, 1, "Helligkeit", "intensity", "mx_line", "mx_graph", false);

//#define MODULE2_DEFINITION       Sensor_18B20 module2;
//#define MODULE2_BEGIN_STATEMENT  module2.begin("out1", "Temperatur", "Temperatur");

//#define MQTT_CLIENT              "wohnzimmernode"
//#define MQTT_TOPICP2             "wohnzimmernode"

//#define RF24GW_HUB_SERVER        "rpi1.fritz.box"
//#define RF24GW_NO                103
//#define DO_LOG_RF24              true

#else
#error "ERROR: Doppelte Node Definition: Es darf nur ein Node definiert werden!"
#endif
#endif //NODE_WOHNZIMMER
//-----------------------------------------------------

#if defined(NODE_KUECHENRADIO)
#ifndef HOSTNAME

// Nur lauffähig auf ESP32 !!!
#ifdef ESP32
#define USE_AUDIOMODUL
#define USE_ROTARY
#define USE_AUDIODISPLAY_GC9A01A
#define TFT_ROT                    3
#define USE_AUDIO_RADIO
//#define USE_WIFIMULTI

#include "audiomodul.h"
#define MAGICNO                    89
#define ROTARY_ENCODER_A_PIN       1
#define ROTARY_ENCODER_B_PIN       2
#define ROTARY_ENCODER_SW_PIN      3
#define ROTARY_ENCODER_VCC_PIN     -1
#define ROTARY_ENCODER_STEPS       4
#define ROTARY_ENCODER_R_PULLDOWN  false
//#define I2S_BCLK                 0
//#define I2S_LRC                  0
//#define I2S_DOUT                 0

#define DEBUG_SERIAL
//#define DEBUG_SERIAL_MODULE
//#define DEBUG_SERIAL_WEB

#define HOSTNAME                 "Kuechenradio"
#define HOST_DISCRIPTION         "Radio in der Kueche"

#define MODULE1_DEFINITION       AudioModul module1;
#define MODULE1_BEGIN_STATEMENT  module1.begin("sw1", "Anlage", "anlage", false);

#define DO_LOG_WEB               false
#define DO_LOG_MODULE            false
#define DO_LOG_SYSTEM            false

#else
#warning "Audio läuft nur auf dem ESP32"
#endif

#else
#error "ERROR: Doppelte Node Definition: Es darf nur ein Node definiert werden!"
#endif
#endif //NODE_KUECHENRADIO
//-------------------------------------------------------
#if defined(NODE_WOHNZIMMERRADIO)
#ifndef HOSTNAME

// Nur lauffähig auf ESP32 !!!
#ifdef ESP32
//#define USE_WIFIMULTI
#define USE_AUDIOMODUL
#define USE_AUDIO_RADIO
#define USE_AUDIO_MEDIA
#define USE_AUDIODISPLAY_GC9A01A
#define USE_ROTARY
#define USE_AUDIO_RADIO

#define TFT_ROT                  4

#define MAGICNO                  78

#define DEBUG_SERIAL_MODULE
#define DEBUG_SERIAL_WEB

#define DO_LOG_WEB               false
#define DO_LOG_MODULE            false
#define DO_LOG_SYSTEM            false

#define HOSTNAME                 "Wohnzimmerradio"
#define HOST_DISCRIPTION         "Ein Mediaplayer im Wohnzimmer"

#include "audiomodul.h"
#define MODULE1_DEFINITION       AudioModul module1;
#define MODULE1_BEGIN_STATEMENT  module1.begin("sw1", "Anlage", "anlage", false);

#else
#error "Audio läuft nur auf dem ESP32 / ESP32-S3"
#endif

#else
#error "ERROR: Doppelte Node Definition: Es darf nur ein Node definiert werden!"
#endif
#endif //NODE_WOHNZIMMERRADIO
//-----------------------------------------------------

//*****************************************************
//    Testnodes
//+++++++++++++++++++++++++++++++++++++++++++++++++++++
//    NODESIMPLE
//    Ein Node ohne externe Elemente.
//    Lauffähig auf ESP8266 oder ESP32,ESP32S3,...    
//-----------------------------------------------------
#ifdef NODEMINIMAL
#ifndef HOSTNAME

#define HOSTNAME               "nodeminimal"
#define HOST_DISCRIPTION       "Ein minimaler Node ohne jedes Modul"
#define MAGICNO                 0
#define MINIMALNODE             true

#else
#error "ERROR: Doppelte Node Definition: Es darf nur ein Node definiert werden!"
#endif
#endif //NODEMINIMAL
//+++++++++++++++++++++++++++++++++++++++++++++++++++++
//    NODESIMPLE
//    Ein Node ohne externe Elemente.
//    Lauffähig auf ESP8266 oder ESP32, ESP32S3,...    
//-----------------------------------------------------
#ifdef NODESIMPLE
#ifndef HOSTNAME

#define HOSTNAME               "nodesimple"
#define HOST_DISCRIPTION       "Ein Node ohne externe Elemente"
#define DEBUG_SERIAL_WEB
#define DEBUG_SERIAL_MODULE
#define DEBUG_SERIAL_MQTT
#define MAGICNO                 0
#define DO_LOG_SYSTEM           true
#define USE_SENSOR_DUMMY
#include "sensor_dummy.h"

// Festlegung für den ESP32S3
#ifdef CONFIG_IDF_TARGET_ESP32S3
#define USE_ACTOR_NEOPIXEL
#include "actor_neopixel.h"
#define MODULE1_DEFINITION      Actor_NeoPixel module1;
#define MODULE1_BEGIN_STATEMENT module1.begin("sw1", "Neopixel", "rgb", 48, 1);
#endif //CONFIG_IDF_TARGET_ESP32S3

// Festlegung für den ESP32
#ifdef CONFIG_IDF_TARGET_ESP32
#define USE_SWITCH_ONOFF
#include "switch_onoff.h"
#define LED_BUILTIN             2
#define MODULE1_DEFINITION      Switch_OnOff module1;
#define MODULE1_BEGIN_STATEMENT module1.begin("int_led", "interne LED", false, true, false, LED_BUILTIN, false);
#endif //CONFIG_IDF_TARGET_ESP32

// Festlegung für einen ESP8266
#ifdef CONFIG_IDF_TARGET_ESP8266
#define USE_SWITCH_ONOFF
#include "switch_onoff.h"
#define MODULE1_DEFINITION      Switch_OnOff module1;
#define MODULE1_BEGIN_STATEMENT module1.begin("sw1", "interne LED", "int_led", false, false, false, LED_BUILTIN, false);
#endif //CONFIG_IDF_TARGET_ESP8266

#define MODULE2_DEFINITION      Sensor_Dummy module2;
#define MODULE2_BEGIN_STATEMENT module2.begin("sens_dummy1", "Dummy Sensor", 17.8);

#define MODULE3_DEFINITION      Sensor_Dummy module3;
#define MODULE3_BEGIN_STATEMENT module3.begin("sens_dummy2", "Dummy Sensor", 32.1);

#define MODULE4_DEFINITION      Sensor_Dummy module4;
#define MODULE4_BEGIN_STATEMENT module4.begin("sens_dummy3", "Dummy Sensor", 89.2);

#else
#error "ERROR: Doppelte Node Definition: Es darf nur ein Node definiert werden!"
#endif //NODE_CONFIG_ACTIVATED
#endif //NODESIMPLE
//+++++++++++++++++++++++++++++++++++++++++++++++++++++
//    NODESIMPLE
//    Ein Node ohne externe Elemente.
//    Mit Schieberegler zur Einstellung der Helligkeit der internen LED
//    Lauffähig auf ESP8266 oder ESP32, ESP32S3,...    
//-----------------------------------------------------
#ifdef NODESIMPLEMAX
#ifndef HOSTNAME

#define HOSTNAME               "nodesimple"
#define HOST_DISCRIPTION       "Ein Node ohne externe Elemente mit Schieberegler und Historiendiagramm und Uhr"
#define DEBUG_SERIAL_WEB
#define DEBUG_SERIAL_MODULE
#define DEBUG_SERIAL_MQTT
#define MAGICNO                 0
#define DO_LOG_SYSTEM           true
#define USE_SENSOR_UHR

#if defined(CONFIG_IDF_TARGET_ESP32C3)
#define USE_SWITCH_ONOFF
#include "switch_onoff.h"
#define LED_INTERN              8
#define MODULE1_DEFINITION      Switch_OnOff module1;
/*    void begin(const char* _keyword, const char* _html_label,
               bool _start_value, bool _on_value, bool _is_state,
               uint8_t _hw_pin, uint8_t _slider_val, uint8_t _slider_max_val,
               const char* _slider_label, const char* _slider_keyword, bool _show_diagramm = false);
*/
#define MODULE1_BEGIN_STATEMENT module1.begin("int_LED", "interne LED", false, false, false, 8, "int_led_sl", "interne LED", 100, true);
#endif

// Festlegung für den ESP32S3
#ifdef CONFIG_IDF_TARGET_ESP32S3
#define USE_ACTOR_NEOPIXEL
#include "actor_neopixel.h"
#define MODULE1_DEFINITION      Actor_NeoPixel module1;
#define MODULE1_BEGIN_STATEMENT module1.begin("sw1", "Neopixel", "rgb", 48, 1);
#endif //CONFIG_IDF_TARGET_ESP32S3

// Festlegung für den ESP32
#ifdef CONFIG_IDF_TARGET_ESP32
#define USE_SWITCH_ONOFF
#include "switch_onoff.h"
#define LED_BUILTIN             2
#define MODULE1_DEFINITION      Switch_OnOff module1;
#define MODULE1_BEGIN_STATEMENT module1.begin("int_LED", "interne LED", false, true, false, LED_BUILTIN, 100,100,1, "interne LED", "int_led_sl", true);
#endif //CONFIG_IDF_TARGET_ESP32

// Festlegung für einen ESP8266
#ifdef CONFIG_IDF_TARGET_ESP8266
#define USE_SWITCH_ONOFF
#include "switch_onoff.h"
#define MODULE1_DEFINITION      Switch_OnOff module1;
#define MODULE1_BEGIN_STATEMENT module1.begin("int_LED", "interne LED", false, false, false, LED_BUILTIN, 100, 100, 1, "LED Helligkeit", "led_sl", true);
//#define MODULE2_BEGIN_STATEMENT module2.begin("sw2", "RGB rt", "rot", false, true, false, WITTY_RGB_RT, 100, 100, 1, "Rot Helligkeit", "rot_sl", true);
#endif //CONFIG_IDF_TARGET_ESP8266

#include "sensor_uhr.h"
#define MODULE2_DEFINITION      Sensor_Uhr  module2;
#define MODULE2_BEGIN_STATEMENT module2.begin("uhr", "Uhr");

#else
#error "ERROR: Doppelte Node Definition: Es darf nur ein Node definiert werden!"
#endif //NODE_CONFIG_ACTIVATED
#endif //NODESIMPLESLIDER
//-----------------------------------------------------
//****************************************************
// Hier ein Node mit Temperatursensor 18B20.
// Der Temperatursensor MUSS an GPIO 4 angeschlossen sein oder die Datei "sensor_18B20.cpp" muss abgeändert werden!
#ifdef NODE18B20
#ifndef HOSTNAME

#define USE_SWITCH_ONOFF
#include "switch_onoff.h"
#define USE_SENSOR_18B20
#include "sensor_18B20.h"

#define DEBUG_SERIAL_WEB
#define DEBUG_SERIAL_MODULE
#define DEBUG_SERIAL_MQTT

#define HOSTNAME                 "Node18B20"
#define HOST_DISCRIPTION         "Ein Testnode für den Temperatursensor 18B20"
#define MAGICNO                  0

#define MQTT_CLIENT              "node18b20"
#define MQTT_TOPICP2             "node18b20"

#define MODULE1_DEFINITION       Switch_OnOff module1;
#define MODULE1_BEGIN_STATEMENT  module1.begin("sw1", "int. LED", "led", false, false, false, 2, false);

#define MODULE2_DEFINITION       Sensor_18B20 module2;
#define MODULE2_BEGIN_STATEMENT  module2.begin("out1","Temperatur","Temperatur");

#else
#error "ERROR: Doppelte Node Definition: Es darf nur ein Node definiert werden!"
#endif
#endif //NODE18B20
//-----------------------------------------------------
//****************************************************
// Hier ein Node mit einem Bosch Temperatursensor, einer zusätzlichen LED an GPIO 0 und einem RF24-Gateway
// Jede LED kann ein- oder ausgeschaltet werden.
// Je nach verwendetem Bosch Sensor werden bis zu 3 Meßwerte (Temperatur, Luftfeuchte und Lutdruck) angezeigt.
#ifdef NODEBOSCH
#ifndef HOSTNAME

#define USE_SWITCH_ONOFF
#include "switch_onoff.h"
#define USE_SENSOR_BOSCH
#include "sensor_bosch.h"

#define MAGICNO                  94
#define DEBUG_SERIAL_MODULE
#define DEBUG_SERIAL_WEB

#define HOSTNAME                 "BoschNode"
#define HOST_DISCRIPTION         "Ein Bosch Sensor Testnode mit RF24 Gatway"

#define MODULE1_DEFINITION       Sensor_Bosch module1;
#define MODULE1_BEGIN_STATEMENT  module1.begin("temperatur","Temperatur","luftdruck","Luftdruck","luftfeuchte","Luftfeuchte");

#define MODULE2_DEFINITION       Switch_OnOff module2;
#define MODULE2_BEGIN_STATEMENT  module2.begin("led1", "interne LED", false, false, false, 2, "led1_sl", "Helligkeit", 0, true);

#define MODULE3_DEFINITION       Switch_OnOff module3;
#define MODULE3_BEGIN_STATEMENT  module3.begin("led2", "zweite LED", false, false, false, 0, "led2_sl", "Helligkeit", 0, true);

//#define MQTT_CLIENT              "BoschNode"

//#define RF24GW_HUB_SERVER        "rpi1.fritz.box"
//#define RF24GW_NO                198

#define DO_LOG_CRITICAL          true
#define DO_LOG_RF24              true
#define DO_LOG_MQTT              true
#define DO_LOG_MODULE            true
#define DO_LOG_WEB               true
#define DO_LOG_SYSTEM            true

#else
#error "ERROR: Doppelte Node Definition: Es darf nur ein Node definiert werden!"
#endif
#endif //NODEBOSCH
//-----------------------------------------------------
//****************************************************
// Hier ein Witty Node, dessen 4 LED (interne + RGB) als einzelne Schalter angesteuert werden.
// Dabei kann jede LED ein- oder ausgeschaltet werden. Die maximale Helligkeit der RGB Leds wird mittels
// Schieberegler eingestellt.
#ifdef WITTYNODE
#ifndef HOSTNAME

#define DEBUG_SERIAL_MODULE
#define DEBUG_SERIAL_WEB

#define USE_SWITCH_ONOFF
#include "switch_onoff.h"
#define USE_SENSOR_LDR
#include "sensor_ldr.h"

#define WITTY_RGB_RT           15
#define WITTY_RGB_GN           12
#define WITTY_RGB_BL           13
#define WITTY_LED_PIN          2

#define MAGICNO                0

#define HOSTNAME               "wittynode"
#define HOST_DISCRIPTION       "A Witty Node"

//#define MQTT_CLIENT            "WittyNode"
//#define MQTT_TOPICP2           "wittynode"

#define DEBUG_SERIAL_WEB
#define DEBUG_SERIAL_MODULE
#define DEBUG_SERIAL_MQTT
#define DEBUG_SERIAL_SYSTEM

#define DO_LOG_MQTT              true
#define DO_LOG_MODULE            true
#define DO_LOG_WEB               true
#define DO_LOG_SYSTEM            true

#define MODULE1_DEFINITION      Switch_OnOff module1;
#define MODULE1_BEGIN_STATEMENT module1.begin("int_led", "LED int.", false, false, true, WITTY_LED_PIN, true);

#define MODULE2_DEFINITION      Switch_OnOff module2;
#define MODULE2_BEGIN_STATEMENT module2.begin("rot", "RGB rt", false, true, false, WITTY_RGB_RT, 100, 100, 1, "Rot Helligkeit", "rot_sl", true);

#define MODULE3_DEFINITION      Switch_OnOff module3;
#define MODULE3_BEGIN_STATEMENT module3.begin("gruen", "RGB gn", false, true, false, WITTY_RGB_GN, 100, 100, 2, "Grün Helligkeit", "gruen_sl", true);

#define MODULE4_DEFINITION      Switch_OnOff module4;
#define MODULE4_BEGIN_STATEMENT module4.begin("blau", "RGB bl", false, true, false, WITTY_RGB_BL, 100, 100, 3, "Blau Helligkeit", "blau_sl", true);

#define MODULE5_DEFINITION      Sensor_LDR module5;
#define MODULE5_BEGIN_STATEMENT module5.begin("ldr", "LDR");

#else
#error "ERROR: Doppelte Node Definition: Es darf nur ein Node definiert werden!"
#endif
#endif //WITTYNODE
//-----------------------------------------------------
//****************************************************
// Hier ein Node mit ESP32 S3 DevKitC 1 ohne externe Bauteile.
// Der ESP32S3 hat eine interne LED (GPIO 49), und eine RGB LED auf Basis des WS2812/Neopixel (GPIO 48).
// Jede LED kann ein- oder ausgeschaltet werden. Die maximale Helligkeit der RGB Leds wird mittels
// Schieberegler eingestellt.
#if defined(ESP32S3_NODE)
#ifndef HOSTNAME

#ifdef CONFIG_IDF_TARGET_ESP32S3
#define USE_SWITCH_ONOFF
#include "switch_onoff.h"
#define USE_ACTOR_NEOPIXEL
#include "actor_neopixel.h"

#define HOSTNAME               "esp32s3node"
#define HOST_DISCRIPTION       "Ein Node auf Basis ESP32S3 ohne externe Elemente"
//#define DEBUG_SERIAL_WEB
//#define DEBUG_SERIAL_MODULE
//#define DEBUG_SERIAL_MQTT
#define DEBUG_SERIAL
#define MODULE1_DEFINITION      Actor_NeoPixel module1;
#define MODULE1_BEGIN_STATEMENT module1.begin("sw1", "Neopixel", "rgb", 48, 1);

#define DO_LOG_SYSTEM           true
#define MAGICNO                 0

#endif //CONFIG_IDF_TARGET_ESP32S3

#else
#error "ERROR: Doppelte Node Definition: Es darf nur ein Node definiert werden!"   
#endif
#endif //ESP32S3_NODE
//-----------------------------------------------------
#if defined(NODE_DISPLAYTEST)
#ifndef HOSTNAME

#include "switch_onoff.h"

#define DEBUG_SERIAL_MODULE
#define DEBUG_SERIAL_WEB
#define DEBUG_SERIAL_SYSTEM
#define USE_DISPLAY_GC9A01A
#define USE_DISPLAY
#define TFT_ROTATION             4
#define TFT_SCK                  18
#define TFT_MOSI                 23
#define TFT_CS                   17
#define TFT_DC                   16
#define TFT_RST                  13
#define TFT_BL                   4
#define HOSTNAME                 "DisplayTest"
#define HOST_DISCRIPTION         "Ein Node zum Testen des Displays"
#define MAGICNO                  0

#define MODULE1_DEFINITION       Switch_OnOff module1;
#define MODULE1_BEGIN_STATEMENT  module1.begin("sw1", "int. LED", "led", false, false, false, 2, false);

#else
#error "ERROR: Doppelte Node Definition: Es darf nur ein Node definiert werden!"
#endif
#endif //NODE_DISPLAYTEST
//-----------------------------------------------------
//-----------------------------------------------------
#if defined(NODE_MATRIXUHR)
#ifndef HOSTNAME

#undef TZ_INFO
#undef NTP_SERVER
#define TZ_INFO     "CET-1CEST-2,M3.5.0/02:00:00,M10.5.0/03:00:00"
#define NTP_SERVER  "th.pool.ntp.org"


#define MAGICNO                  12

#define DEBUG_SERIAL_MODULE
#define DEBUG_SERIAL_WEB
#define LEDMATRIX_CLK        4
#define LEDMATRIX_DIN        5
#define LEDMATRIX_CS         6
#define LEDMATRIX_DEVICES_X  4
#define LEDMATRIX_DEVICES_Y  1
//#define HAS_RTC
#define USE_ACTOR_LEDMATRIX
#define USE_MATRIX_UHR

#define HOSTNAME                 "Matrixuhr"
#define HOST_DISCRIPTION         "Eine Matrixuhr"

#define USE_ACTOR_LEDMATRIX
//#include "actor_ledmatrix.h"
//#define MODULE1_DEFINITION       Actor_LEDMatrix module1;
/*    void begin(const char* _keyword, const char* _html_label,
               bool _start_value, bool _on_value, bool _is_state,
               uint8_t _slider_val, uint8_t _slider_max_val,
               const char* _slider_html_label, const char* _slider_keyword, bool _show_diagramm); */

//#define MODULE1_BEGIN_STATEMENT  module1.begin("display", "Anzeige", true, true, false, "intensity", "Helligkeit", 10, "mx_line", "mx_graph", false);
#define USE_MATRIX_UHR
#include "actor_matrix_uhr.h"
#define MODULE1_DEFINITION       Actor_Matrix_Uhr module1;
#define MODULE1_BEGIN_STATEMENT  module1.begin("display", "Anzeige", true, true, true, "Helligkeit", "intensity", 10);

#define DO_LOG_WEB               true
#define DO_LOG_MODULE            true
#define DO_LOG_SYSTEM            true

#else
#error "ERROR: Doppelte Node Definition: Es darf nur ein Node definiert werden!"
#endif
#endif //NODE_MATRIXUHR
//-----------------------------------------------------
#if defined(NODE_AUDIO)
#ifndef HOSTNAME

#ifdef ESP32
#define USE_DISPLAY_GC9A01A
#define TFT_ROTATION             4
//#define USE_AUDIOMODUL
//#define USE_AUDIODISPLAY_ST7796
#define USE_AUDIODISPLAY_GC9A01A
#define USE_AUDIO_RADIO
//#define USE_AUDIO_MEDIA
//#define USE_FTP
//#define USE_WIFIMULTI
#define USE_ROTARY
#define ROTARY_ENCODER_VCC_PIN     -1
#define ROTARY_ENCODER_STEPS       4
#define ROTARY_ENCODER_R_PULLDOWN  true //false

#include "audiomodul.h"
#define MAGICNO                 0

#define DEBUG_SERIAL_MODULE
#define DEBUG_SERIAL_WEB
#define DEBUG_SERIAL

#define HOSTNAME                 "Audiotestnode"
#define HOST_DISCRIPTION         "Ein Audio Testnode"

#define MODULE1_DEFINITION       AudioModul module1;
#define MODULE1_BEGIN_STATEMENT  module1.begin("sw1", "Anlage", "anlage", false);

#define DO_LOG_WEB               true
#define DO_LOG_MODULE            true
#define DO_LOG_SYSTEM            true

#else
#warning "Audio läuft nur auf dem ESP32-S3"
#endif

#else
#error "ERROR: Doppelte Node Definition: Es darf nur ein Node definiert werden!"
#endif
#endif //NODE_AUDIO

//-----------------------------------------------------
#if defined(NODE_TTGO_T_DISPLAY)
#ifndef HOSTNAME

#ifdef ESP32
#define USE_AUDIOMODUL
#define USE_AUDIODISPLAY_ST7789
#define USE_AUDIODISPLAY
#define USE_AUDIO_RADIO
//#define USE_AUDIO_MEDIA
//#define USE_FTP
//#define USE_WIFIMULTI

#include "audiomodul.h"
#define MAGICNO                  76

#define DEBUG_SERIAL_MODULE
#define DEBUG_SERIAL_WEB

#define HOSTNAME                 "Audiotestnode"
#define HOST_DISCRIPTION         "Ein Audio Testnode"

#define MODULE1_DEFINITION       AudioModul module1;
#define MODULE1_BEGIN_STATEMENT  module1.begin("sw1", "Anlage", "anlage", "anlage");

#define DO_LOG_WEB               true
#define DO_LOG_MODULE            true
#define DO_LOG_SYSTEM            true

#else
#warning "Audio läuft nur auf dem ESP32"
#endif

#else
#error "ERROR: Doppelte Node Definition: Es darf nur ein Node definiert werden!"
#endif
#endif //NODE_TTGO_T_DISPLAY
//-----------------------------------------------------
#if defined(NODE_ROTARYTEST)
#ifndef HOSTNAME

#define USE_ROTARYTEST
#define USE_ROTARYMODUL
#include "rotarytest.h"
#define MAGICNO                  0

#define DEBUG_SERIAL_MODULE
#define DEBUG_SERIAL_WEB

#define HOSTNAME                 "Rotarytest"
#define HOST_DISCRIPTION         "Der Rotary steuert die Helligkeit der internen LED"

/*
void RotaryTest::begin(const char* html_place, const char* label, const char* mqtt_name, const char* keyword)  {
*/
#define MODULE1_DEFINITION      RotaryTest module1;
#define MODULE1_BEGIN_STATEMENT module1.begin("sw1", "Gerät", "geraet", "geraet");

#define DO_LOG_SYSTEM           true
#define MAGICNO                 0

#else
#error "ERROR: Doppelte Node Definition: Es darf nur ein Node definiert werden!"
#endif
#endif //NODE_ROTARYTEST


#endif //_NODE_SETTINGS_H_