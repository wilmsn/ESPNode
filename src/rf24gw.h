#ifndef _RF24_H_
#define _RF24_H_

extern bool     do_rf24gw;
extern bool     do_log_rf24;
extern String   rf24gw_hub_server;
extern uint16_t rf24gw_hub_port;
extern uint16_t rf24gw_gw_port;
extern uint16_t rf24gw_gw_no;
void rf24gw_setup();
void rf24gw_loop();

#endif
