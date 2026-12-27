#ifndef _COMMANDS_H_
#define _COMMANDS_H_

extern String stat_str;
extern unsigned int stat_no;
extern void json_stat_header(String& mystr);

String readJsonToken(const String &src, int &idx);
bool prozess_cmd(const String cmd, const String value);
void show_settings();
void console_clean();
void console_help();
void dispatchWsCmd(const String &cmd, const String &value);

#endif