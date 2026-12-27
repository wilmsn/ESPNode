#ifndef _MQTT_H_
#define _MQTT_H_

extern PubSubClient mqttClient;
extern String mqtt_server;
extern String mqtt_client;
extern String mqtt_topic_part2;
//extern String mqtt_topic;
extern bool do_mqtt;
extern bool do_log_mqtt;
extern String mqtt_json;
extern unsigned int mqtt_json_length_old;
void mqtt_loop(time_t now);
void mqtt_setup();

#endif