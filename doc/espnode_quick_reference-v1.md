# ESPNode Quick-Reference-Karte (WebSocket-Keys & `do_cmd`)

Endpunkt: `/ws` | Eingehend (ESP -> Browser): JSON-Objekt an `onMessage` / `prozessJS` | Ausgehend (Browser -> ESP): `do_cmd(cmd, attr)` -> `{"cmd":"attr"}`

## 1. Schalter (`sw_`), Sensoren (`sens_`) & Text

| Key / Präfix | Beispiel / Felder | Rückkanal (`do_cmd`) |
| --- | --- | --- |
| `sw_<id>` | `name`, `label`, `val` (`0`/`1`), `timer`, `progress`, `slider`, `dia` | `{"<swName>":"0"\|"1"\|"1h".."6h"}` / `{"<slider.name>":"<wert>"}` |
| `sens_<id>` | `name`, `label`, `unit`, `val` | keiner (reine Anzeige) |
| `out1`–`out4` | Text-String | keiner (reine Anzeige) |

## 2. LED-Matrix (Einzel & `mat_`-Registry)

| Key | Wert | Wirkung / Rückkanal |
| --- | --- | --- |
| `matrix_x`, `matrix_y` | `8` | Spalten / Zeilen (vor `show_matrix` senden) |
| `show_matrix` | `1` | Baut Raster einmalig & zeigt `#ledmatrix` |
| `matrix` | `"1001..."` | Bitstring der Länge `x * y` (`1`=an, `0`=aus) |
| `mat_<id>` | `{name,label,x,y,val}` | TX: `{"mat_<name>":"<idx>:0\|1"}` |

## 3. Audiomodul (Radio, Media & Sprache)

| Key (ESP -> UI) | Wert / Format | Rückkanal (UI -> ESP) |
| --- | --- | --- |
| `audio_show` | `1` | zeigt `#audio_div` |
| `audio_settings` | `1` / `0` | `{"audio_get_settings":"1"}` |
| `audio_trebas_enable` | `1` / `0` | Klangbereich ein/aus |
| `audio_vol` / `_tre` / `_bas` | `0..21` / `-10..10` | `{"audio_vol\|tre\|bas":"<n>"}` |
| `audiomsg1`–`audiomsg4` | Text / `""` | leer versteckt Zeile (`4` = `10px`) |
| `audio_radio_show` / `_sw` | `1` / `0` | `{"audio_radio_sw":"0"\|"1"}` |
| `audio_radio_del_stn` | `1` | leert `#audio_radio_sel` |
| `audio_radio_add_stn*` | `"id;Name"` | `{"audio_radio_sel_stn":"<id>"}` |
| `audio_radio_stn_name` | Sendername | `{"audio_radio_save_stn_name":"..."}` |
| `audio_radio_stn_url` | Stream-URL | `{"audio_radio_save_stn_url":"..."}` |
| `audio_media_show` / `_sw` | `1` / `0` | `{"audio_media_sw":"0"\|"1"}` |
| `audio_media_add_album*` | `"A\|F#alb#id#Titel"` | `{"audio_media_get_songs":"<alb>"}` / `{"audio_media_play":"<id>"}` |
| `audio_speak_show` / `_sw` | `1` / `0` | `{"audio_speak_sw":"0"\|"1"}` |

## 4. Konsole, Logs & Statistiken

| Key | Richtung | Wert / Bedeutung |
| --- | --- | --- |
| `log` | ESP -> UI | Log-Zeile (`MAX_LOG_LINES = 200`, `textContent`) |
| `log_level` | ESP -> UI | `module`, `rf24`, `mqtt`, `web`, `system`, `critical` |
| `stat` | ESP -> UI | `"name:wert"` für `stats`-Tabelle |
| `stats_clear` / `console_clear` | ESP -> UI | `1` leert Statistik- bzw. Log-Ansicht |
| `cmd` | UI -> ESP | `{"cmd":"<befehl>"}` aus `#console_cmd` |
| `console_refresh` | UI -> ESP | `{"console_refresh":"1"}` fordert Stats an |

## 5. Einstellungen (`savedSettings` & `store()`)

| Bereich | Keys (identisch für RX & TX, nur Diff bei `store()`) |
| --- | --- |
| MQTT | `mqtt_active` (`0`/`1`), `mqttserver`, `mqttclient`, `mqtttopicp2` |
| RF24-GW | `rf24gw_active` (`0`/`1`), `rf24hubname`, `rf24hubport`, `rf24gwport`, `rf24gwno` (Ports `1`–`65535`) |
| Logging | `log_module`, `log_rf24`, `log_mqtt`, `log_web`, `log_system`, `log_critical` (je `0`/`1`) |

## 6. Systeminfo & asynchroner WLAN-Scan

| Key | Richtung | Wert / Bedeutung |
| --- | --- | --- |
| `sys_chip` / `sys_fw` | ESP -> UI | Chip-Modell / Firmware-Version |
| `sys_uptime` / `sys_heap` | ESP -> UI | Laufzeit (`HH:MM:SS`) / freier Heap |
| `sys_ip` / `sys_rssi` | ESP -> UI | IPv4-Adresse / Signalstärke (dBm) |
| `wifi_scan_clear` | ESP -> UI | `1` leert `#wifi_scan_list` |
| `wifi_scan_add*` | ESP -> UI | `"ssid;rssi;auth"` (Klick füllt `#wifi_ssid`) |
| `wifi_scan` | UI -> ESP | `{"wifi_scan":"1"}` (`WiFi.scanNetworks(true, false)`) |
| `wifi_save` | UI -> ESP | `{"wifi_save":"<ssid>;<pass>"}` |
| `sys_reboot` | UI -> ESP | `{"sys_reboot":"1"}` startet ESP neu |

## 7. DevTools-Schnelltest (ohne ESP-Hardware)

```js
const sim = (obj) => onMessage({ data: JSON.stringify(obj) });
window.do_cmd = (cmd, attr) =>
  console.log("TX ->", JSON.stringify({ [cmd]: String(attr) }));

sim({ sens_t: { label: "Temp", unit: "°C", val: 21.4 }, out1: "OK" });
```

---

ESPNode Web-UI Quick-Reference (v1) | Assets für Media-Player: `play.png`, `dir_close.png`, `dir_open.png`, `leer.png`, `mp3file.png` | Build: `buildfs` -> `uploadfs`
