# ESPNode-Weboberfläche – Gesamthandbuch

Dieses Gesamthandbuch fasst alle fünf Einzel-Dokumentationen für `web_src/index.html`, `web_src/style.css`, `web_src/espnode.js` und die ESP-Firmware (`ArduinoJson` v7) zusammen:

1. **Teil 1:** Neue Ausgabemöglichkeit (LED-Matrix + Vorlagen für `sw_` und `sens_`)
2. **Teil 2:** Audiomodul (Webradio, Media-Player und Sprachausgabe)
3. **Teil 3:** Konsole, Logs und Statistiken
4. **Teil 4:** Einstellungen (`mqtt`, `rf24gw` und Log-Kategorien)
5. **Teil 5:** Systeminfo inklusive asynchronem WLAN-Scan

# Teil 1: Neue Ausgabemöglichkeit (LED-Matrix + Vorlagen für `sw_` / `sens_`)

Diese Anleitung beschreibt Schritt für Schritt, welche Dateien und Code-Stellen angepasst werden müssen, wenn eine komplett neue Ausgabekomponente in die Weboberfläche integriert wird. Als konkretes Beispiel dient die **LED-Matrix** unter der Annahme, dass rund um die Matrix noch nichts im Projekt vorhanden ist. Zusätzlich zeigen Abschnitt 8 und 9 **benannte Mehrfach-Ausgaben** (analog zu `sw_` und `sens_`), den Versand mit **`ArduinoJson` v7** auf dem ESP und den **interaktiven Rückkanal** per `do_cmd`. Abschnitt 10 liefert eine direkt kopierbare Komplettvorlage für neue `sw_`- und `sens_`-Module, und Abschnitt 11 enthält eine Test-JSON-Sammlung für die Browser-Konsole ohne ESP-Hardware.

## Architektur-Überblick

Die Weboberfläche von ESPNode trennt Quelldateien (`web_src/`) und fertig gepackte Dateisystem-Dateien (`data/`):

1. **ESP-Firmware (C++)** sendet JSON-Nachrichten über den WebSocket-Endpunkt `/ws` und wertet eingehende Befehle aus.
2. **HTML (`web_src/index.html`)** stellt einen Container bereit, der initial über die CSS-Klasse `hidden` ausgeblendet bleibt.
3. **CSS (`web_src/style.css`)** definiert das Layout der neuen Ausgabe (z. B. Zeilen und einzelne Matrix-Punkte).
4. **JavaScript (`web_src/espnode.js`)** hält den Zustand in globalen Variablen, verarbeitet eingehende WebSocket-Keys in `prozessJS(key, val)` (oder per Präfix-Batch in `onMessage`) und blendet den Container mit `show(...)` / `hide(...)` ein oder aus.
5. **Build-Pipeline (`scripts/prepare_web.py`)** minifiziert und komprimiert die Dateien beim `buildfs`-Lauf nach `data/`.

## Schritt 1: WebSocket-Protokoll festlegen

| JSON-Key | Beispielwert | Bedeutung |
| --- | --- | --- |
| `matrix_x` | `8` | Anzahl der Spalten (Breite in Punkten) |
| `matrix_y` | `8` | Anzahl der Zeilen (Höhe in Punkten) |
| `show_matrix` | `1` | Erzeugt das DOM-Raster einmalig und blendet den Bereich ein |
| `matrix` | `"10010011..."` | Zeichenkette der Länge `matrix_x * matrix_y` (`"1"` = an, `"0"` = aus) |

Wichtig: `matrix_x` und `matrix_y` müssen **vor** `show_matrix` gesendet werden (oder im selben JSON-Objekt davor stehen), weil `show_matrix` das Raster mit den gespeicherten Maßen aufbaut.

## Schritt 2: Container im HTML anlegen (`web_src/index.html`)

```html
<section id="ledmatrix" class="card hidden">
  <div id="display"></div>
</section>
```

* `id="ledmatrix"` steuert die Sichtbarkeit über `show("ledmatrix")` und `hide("ledmatrix")`.
* `id="display"` nimmt die dynamisch erzeugten Zeilen und Punkte auf.

## Schritt 3: Styling ergänzen (`web_src/style.css`)

```css
.ledmatrix_line {
  display: flex;
  gap: 4px;
  margin-bottom: 4px;
}

.ledmatrix_dot {
  width: 14px;
  height: 14px;
  border-radius: 50%;
  background: #334155;
  cursor: pointer;
}
```

## Schritt 4: Globale Zustandsvariablen in `web_src/espnode.js` anlegen

```js
let ledmatrix_active = 0;
let ledmatrix_x = 8;
let ledmatrix_y = 8;
```

## Schritt 5: WebSocket-Nachrichten in `prozessJS(key, val)` verarbeiten

```js
    case "matrix_x":
      ledmatrix_x = val;
      break;
    case "matrix_y":
      ledmatrix_y = val;
      break;
    case "matrix":
      for (let i = 0; i < val.length; i++) {
        setCss(`disp_dot_${i}`, "background", val[i] === "1" ? "white" : "#334155");
      }
      break;
    case "show_matrix":
      if (ledmatrix_active === 0) {
        const display = $("display");
        if (display) {
          for (let y = 0; y < ledmatrix_y; y++) {
            const line = document.createElement("div");
            line.id = `disp_line_${y}`;
            line.className = "ledmatrix_line";
            for (let x = 0; x < ledmatrix_x; x++) {
              const z = ledmatrix_x * y + x;
              const dot = document.createElement("div");
              dot.id = `disp_dot_${z}`;
              dot.className = "ledmatrix_dot";
              line.appendChild(dot);
            }
            display.appendChild(line);
          }
        }
        show("ledmatrix");
        ledmatrix_active = 1;
      }
      break;
```

## Schritt 6: Daten vom ESP senden (C++ / WebSocket)

```cpp
ws.text(client->id(), R"({"matrix_x":8,"matrix_y":8,"show_matrix":1})");
ws.textAll(R"({"matrix":"1000000101000010001001000001100000011000001001000100001010000001"})");
```

## Schritt 7: Dateisystem neu bauen und testen

1. Prüfe in `web_src/.webignore`, dass `index.html`, `style.css` und `espnode.js` nicht über `skip:` ausgeschlossen sind.
2. Starte in VS Code / PlatformIO `buildfs` und anschließend `uploadfs`.
3. Prüfe in den Browser-DevTools (Netzwerk -> WS), dass die 8 `.ledmatrix_line`-Divs mit `disp_dot_0` bis `disp_dot_63` entstehen und auf `"1"`/`"0"` reagieren.

## Schritt 8: Benannte Mehrfach-Ausgaben (analog zu `sw_` und `sens_`)

```json
{
  "mat_flur": { "label": "Flur", "x": 8, "y": 8, "val": "10010011..." },
  "mat_buero": { "name": "buero", "label": "Büro", "x": 16, "y": 8, "val": "00110011..." }
}
```

```html
<section id="matrices_container" class="card hidden"></section>
```

```js
const DYNAMIC_CONTAINERS = [
  "switches_container",
  "sensors_container",
  "texts_container",
  "matrices_container"
];

const matrixRegistry = new Map();

function ensureMatrixCard(matName) {
  const container = document.getElementById("matrices_container");
  if (!container) return null;

  let entry = matrixRegistry.get(matName);
  if (entry) return entry;

  const wrapper = document.createElement("div");
  wrapper.className = "matrix_item";
  wrapper.dataset.matrixName = matName;

  const titleEl = document.createElement("div");
  titleEl.className = "matrix_label";
  titleEl.textContent = matName;

  const gridEl = document.createElement("div");
  gridEl.className = "matrix_grid";

  wrapper.append(titleEl, gridEl);
  container.appendChild(wrapper);

  entry = {
    name: matName,
    label: matName,
    x: 0,
    y: 0,
    val: "",
    dots: [],
    el: { wrapper, titleEl, gridEl }
  };
  matrixRegistry.set(matName, entry);
  return entry;
}

function handleNamedMatrices(matrixMap) {
  Object.entries(matrixMap).forEach(([matName, cfg]) => {
    if (!cfg || typeof cfg !== "object") return;
    const entry = ensureMatrixCard(matName);
    if (!entry) return;

    if (cfg.label !== undefined) {
      entry.label = String(cfg.label);
      entry.el.titleEl.textContent = entry.label;
    }

    const nextX = cfg.x !== undefined ? Number(cfg.x) : entry.x;
    const nextY = cfg.y !== undefined ? Number(cfg.y) : entry.y;
    if (nextX > 0 && nextY > 0 && (nextX !== entry.x || nextY !== entry.y)) {
      entry.x = nextX;
      entry.y = nextY;
      entry.dots = [];
      entry.el.gridEl.replaceChildren();

      for (let y = 0; y < entry.y; y++) {
        const line = document.createElement("div");
        line.className = "ledmatrix_line";
        for (let x = 0; x < entry.x; x++) {
          const idx = entry.x * y + x;
          const dot = document.createElement("div");
          dot.className = "ledmatrix_dot";
          dot.addEventListener("click", () => {
            const isOn = entry.val.charAt(idx) === "1";
            const nextState = isOn ? 0 : 1;
            do_cmd(`mat_${matName}`, `${idx}:${nextState}`);
          });
          line.appendChild(dot);
          entry.dots.push(dot);
        }
        entry.el.gridEl.appendChild(line);
      }
    }

    if (typeof cfg.val === "string") {
      entry.val = cfg.val;
      const len = Math.min(cfg.val.length, entry.dots.length);
      for (let i = 0; i < len; i++) {
        entry.dots[i].style.background = cfg.val[i] === "1" ? "white" : "#334155";
      }
    }
  });

  updateContainerVisibility("matrices_container");
}
```

## Schritt 9: ESP-Versand und Rückkanal mit `ArduinoJson` v7

```cpp
#include <ArduinoJson.h>

struct LedMatrixState {
  const char* name;
  const char* label;
  uint8_t x;
  uint8_t y;
  String bits;
};

LedMatrixState matrices[] = {
  { "flur", "Flur", 8, 8, "0000000000000000000000000000000000000000000000000000000000000000" }
};

void sendMatrixUpdate(AsyncWebSocket& ws, const LedMatrixState& m, bool includeMeta, uint32_t clientId = 0) {
  JsonDocument doc;
  String key = String("mat_") + m.name;
  JsonObject obj = doc[key].to<JsonObject>();

  obj["name"] = m.name;
  if (includeMeta) {
    obj["label"] = m.label;
    obj["x"] = m.x;
    obj["y"] = m.y;
  }
  obj["val"] = m.bits;

  String out;
  serializeJson(doc, out);
  if (clientId != 0) ws.text(clientId, out);
  else ws.textAll(out);
}

void handleWsJson(AsyncWebSocket& ws, const uint8_t* data, size_t len) {
  JsonDocument doc;
  if (deserializeJson(doc, data, len)) return;

  for (JsonPair kv : doc.as<JsonObject>()) {
    const char* key = kv.key().c_str();
    if (strncmp(key, "mat_", 4) != 0) continue;

    const char* targetName = key + 4;
    String payload = kv.value().as<String>();
    int sep = payload.indexOf(':');
    if (sep <= 0) continue;

    int idx = payload.substring(0, sep).toInt();
    char stateChar = (payload.substring(sep + 1).toInt() != 0) ? '1' : '0';

    for (LedMatrixState& m : matrices) {
      if (strcmp(m.name, targetName) == 0 && idx >= 0 && idx < static_cast<int>(m.bits.length())) {
        m.bits.setCharAt(idx, stateChar);
        sendMatrixUpdate(ws, m, false);
        break;
      }
    }
  }
}
```

## Schritt 10: Kompakte Vorlage für neue `sw_`- und `sens_`-Module

| Modul | Präfix | Felder im JSON-Objekt | Rückkanal beim Klick / Ziehen |
| --- | --- | --- | --- |
| Schalter (`switches_container`) | `sw_` | `name` (optional), `label`, `val` (`0`/`1`), `timer` (Restminuten), `progress` (`0`–`100`), `slider` (`{ name, label, min, max, val }`), `dia` (Bitstring bis 192 Zeichen) | `{"<swName>":"0"\|"1"\|"1h".."6h"}` bzw. `{"<slider.name>":"<wert>"}` |
| Sensor (`sensors_container`) | `sens_` | `name` (optional), `label`, `unit`, `val` | keiner (reine Anzeige) |

```cpp
struct SwitchModule {
  const char* name;
  const char* label;
  bool state;
  uint16_t timerMin;
  uint8_t progress;
  const char* sliderName;
  const char* sliderLabel;
  int sliderMin;
  int sliderMax;
  int sliderVal;
  String diaBits;
};

struct SensorModule {
  const char* name;
  const char* label;
  const char* unit;
  float value;
};

void sendSwitchModule(AsyncWebSocket& ws, const SwitchModule& sw, bool includeMeta, uint32_t clientId = 0) {
  JsonDocument doc;
  String key = String("sw_") + sw.name;
  JsonObject obj = doc[key].to<JsonObject>();
  obj["name"] = sw.name;
  if (includeMeta) obj["label"] = sw.label;
  obj["val"] = sw.state ? 1 : 0;
  obj["timer"] = sw.timerMin;
  obj["progress"] = sw.progress;
  if (sw.sliderName && sw.sliderName[0] != '\0') {
    JsonObject sl = obj["slider"].to<JsonObject>();
    sl["name"] = sw.sliderName;
    sl["label"] = sw.sliderLabel;
    sl["min"] = sw.sliderMin;
    sl["max"] = sw.sliderMax;
    sl["val"] = sw.sliderVal;
  }
  if (sw.diaBits.length() > 0) obj["dia"] = sw.diaBits;
  String out;
  serializeJson(doc, out);
  if (clientId != 0) ws.text(clientId, out);
  else ws.textAll(out);
}

void sendSensorModule(AsyncWebSocket& ws, const SensorModule& s, bool includeMeta, uint32_t clientId = 0) {
  JsonDocument doc;
  String key = String("sens_") + s.name;
  JsonObject obj = doc[key].to<JsonObject>();
  obj["name"] = s.name;
  if (includeMeta) {
    obj["label"] = s.label;
    obj["unit"] = s.unit;
  }
  obj["val"] = serialized(String(s.value, 1));
  String out;
  serializeJson(doc, out);
  if (clientId != 0) ws.text(clientId, out);
  else ws.textAll(out);
}
```

## Schritt 11: Test-JSON-Sammlung für die Browser-Konsole

```js
const sim = (obj) => onMessage({ data: JSON.stringify(obj) });
window.do_cmd = (cmd, attr) => console.log("TX ->", JSON.stringify({ [cmd]: String(attr) }));

sim({
  sw_pumpe: {
    name: "pumpe",
    label: "Gartenpumpe",
    val: 1,
    timer: 95,
    progress: 65,
    slider: { name: "pumpe_pwm", label: "Leistung", min: 0, max: 100, val: 60 },
    dia: "11110000111111110000000011111111".repeat(6)
  },
  sens_temp_aussen: { name: "temp_aussen", label: "Aussentemperatur", unit: "°C", val: 21.4 },
  out1: "Betriebsart: Automatik",
  matrix_x: 8,
  matrix_y: 8,
  show_matrix: 1,
  matrix: "1000000101000010001001000001100000011000001001000100001010000001"
});
```

# Teil 2: Audiomodul (Webradio, Media-Player & Sprachausgabe)

Das Audiomodul arbeitet über flache WebSocket-Keys in `prozessJS(key, val)` sowie die in `onMessage(event)` normalisierten Präfix-Keys `audio_radio_add_stn*` und `audio_media_add_album*`.

## WebSocket-Protokoll

| JSON-Key | Beispielwert | Wirkung in `espnode.js` |
| --- | --- | --- |
| `audio_show` | `1` | Ruft `show("audio_div")` auf |
| `audio_settings` | `1` / `0` | Blendet `#audio_settings` ein oder aus |
| `audio_trebas_enable` | `1` / `0` | Blendet `#audio_trebas_enable` ein oder aus |
| `audio_vol` / `audio_tre` / `audio_bas` | `12` / `2` / `4` | Setzt den Pegel im jeweiligen Regler |
| `audiomsg1` bis `audiomsg4` | `"Bayern 3"` | Leerer String versteckt `#audiomsg<n>div`; Text zeigt es (`audiomsg4` in `10px`) |
| `audio_radio_show` / `audio_media_show` / `audio_speak_show` | `1` | Aktiviert die Betriebsart, erhöht `audio_apps`, zeigt ab `audio_apps > 1` `#audio_sel` |
| `audio_radio_sw` / `audio_media_sw` / `audio_speak_sw` | `1` / `0` | Schaltet aktiven Modus-Button und zugehörige Einstellungen |
| `audio_radio_del_stn` | `1` | Leert `#audio_radio_sel` |
| `audio_radio_add_stn*` | `"0;Bayern 3"` | Trennt an `;` (`id;name`) und ergänzt `<option>` in `#audio_radio_sel` |
| `audio_radio_stn_name` / `audio_radio_stn_url` | `"Bayern 3"` / URL | Füllt die Sender-Eingabefelder |
| `audio_media_add_album*` | `"A#1#101#Titel"` | `A#albumId#startSongId#titel` (Album) oder `F#albumId#songId#titel` (Titel) |

Benötigte Bilddateien im Web-Root (`web_src/` -> `data/`): `play.png`, `dir_close.png`, `dir_open.png`, `leer.png`, `mp3file.png`.

## Rückkanal-Befehle (`do_cmd`)

| JSON-Befehl vom Browser | Auslöser |
| --- | --- |
| `{"audio_radio_sw":"1"\|"0"}` | Klick auf `#audio_radio_but` |
| `{"audio_media_sw":"1"\|"0"}` | Klick auf `#audio_media_but` |
| `{"audio_speak_sw":"1"\|"0"}` | Klick auf `#audio_speak_but` |
| `{"audio_get_settings":"1"}` | Öffnen von `#audio_menu` oder nach Sender-Speichern |
| `{"audio_radio_sel_stn":"<id>"}` | Auswahl in `#audio_radio_sel` |
| `{"audio_radio_save_stn_name":"..."}` / `{"audio_radio_save_stn_url":"..."}` | Klick in `audio_radio_stn_update()` |
| `{"audio_media_get_songs":"<albumId>"}` | Aufklappen eines Albums |
| `{"audio_media_play":"<id>"}` | Klick auf Play-Icon |

## Test-JSON für die Browser-Konsole

```js
sim({
  audio_show: 1,
  audio_trebas_enable: 1,
  audio_radio_show: 1,
  audio_media_show: 1,
  audio_speak_show: 1,
  audio_vol: 14,
  audio_radio_sw: 1,
  audio_radio_del_stn: 1,
  audio_radio_add_stn0: "0;Bayern 3",
  audiomsg1: "Bayern 3",
  audiomsg2: "Live-Stream"
});
```

# Teil 3: Konsole, Logs und Statistiken

Der Diagnosebereich (`#page_console`) bündelt gedeckelte Laufzeit-Logs (`logs`), tabellarische Zähler (`stats`) und eine Befehlszeile (`do_cmd("cmd", ...)`).

## WebSocket-Protokoll

| JSON-Key | Beispielwert | Bedeutung |
| --- | --- | --- |
| `log` | `"[SYS] Boot OK"` | Hängt eine Log-Zeile an `logs` an (`MAX_LOG_LINES = 200`) |
| `log_level` | `"critical"` | Kategorie (`module`, `rf24`, `mqtt`, `web`, `system`, `critical`) |
| `stat` | `"heap:142800"` | Aktualisiert einen Statistik-Eintrag (`name:wert`) |
| `stats_clear` / `console_clear` | `1` | Leert Statistik- oder Log-Anzeige |

```js
const MAX_LOG_LINES = 200;
const logs = [];
const stats = [];

function appendLogLine(line) {
  logs.push(String(line));
  if (logs.length > MAX_LOG_LINES) logs.shift();
  const el = document.getElementById("console_logs");
  if (el) {
    el.textContent = logs.join("\n");
    el.scrollTop = el.scrollHeight;
  }
}
```

# Teil 4: Einstellungen (`mqtt` und `rf24gw`)

Alle Konfigurationsfelder werden zentral in `const savedSettings` gespiegelt. `store()` validiert Ports (`1`–`65535`) über `checkPort(...)` und überträgt per `do_cmd(key, val)` ausschließlich geänderte Werte.

```js
const savedSettings = {
  mqtt_active: false,
  mqttserver: "",
  mqttclient: "",
  mqtttopicp2: "",
  rf24gw_active: false,
  rf24hubname: "",
  rf24hubport: "",
  rf24gwport: "",
  rf24gwno: "",
  log_module: false,
  log_rf24: false,
  log_mqtt: false,
  log_web: false,
  log_system: false,
  log_critical: false
};
```

# Teil 5: Systeminfo inklusive WLAN-Scan

Diese Anleitung dokumentiert den Aufbau, das WebSocket-Protokoll, die Darstellung der Systemkenndaten sowie den asynchronen **WLAN-Scan** inklusive Zugangsdaten-Übergabe für `espnode.js`.

## 1. Architektur-Überblick

Die Systeminfo-Seite kombiniert statische Geräte- und Build-Daten (Chip, SDK, Flash, Firmware-Version und `htmlversion`) mit dynamischen Laufzeitwerten (Uptime, freier Heap, IP-Adresse, RSSI) sowie einem auf Anforderung gestarteten WLAN-Scan.

1. **Systemkenndaten** werden beim Öffnen des Systeminfo-Tabs oder beim Verbindungsaufbau vom ESP übertragen und in zugehörige Textfelder geschrieben.
2. **Asynchroner WLAN-Scan** startet auf dem ESP nicht-blockierend (`WiFi.scanNetworks(true)`), damit der WebSocket während des Scans nicht abreißt.
3. **Ergebnisliste** überträgt gefundene Netze mit RSSI und Verschlüsselungsstatus; ein Klick auf ein Netz übernimmt die SSID direkt in das WLAN-Eingabefeld.

## 2. WebSocket-Protokoll (ESP -> Browser und Rückkanal)

| JSON-Key | Beispielwert | Richtung | Bedeutung |
| --- | --- | --- | --- |
| `sys_chip` | `"ESP32-S3"` | ESP -> Browser | Chip-Modell / Architektur |
| `sys_fw` | `"2.4.0"` | ESP -> Browser | Firmware-Version |
| `sys_uptime` | `"03:14:22"` | ESP -> Browser | Laufzeit seit letztem Neustart |
| `sys_heap` | `"148 KB"` | ESP -> Browser | Freier Arbeitsspeicher |
| `sys_ip` | `"192.168.178.42"` | ESP -> Browser | Aktuelle IPv4-Adresse |
| `sys_rssi` | `"-61 dBm"` | ESP -> Browser | Signalstärke des verbundenen WLANs |
| `wifi_scan_clear` | `1` | ESP -> Browser | Leert die bisherige WLAN-Scan-Liste |
| `wifi_scan_add*` | `"Heimnetz;-58;WPA2"` | ESP -> Browser | Fügt ein Netz (`ssid;rssi;auth`) in die Scan-Liste ein |
| `wifi_scan` | `"1"` | Browser -> ESP | Startet einen asynchronen WLAN-Scan |
| `wifi_save` | `"Heimnetz;Geheim"` | Browser -> ESP | Übergibt SSID und Passwort an den ESP |
| `sys_reboot` | `"1"` | Browser -> ESP | Löst einen kontrollierten Neustart aus |

## 3. Benötigte HTML-Struktur (`web_src/index.html`)

```html
<section id="page_sysinfo" class="card hidden">
  <div class="sysinfo_grid">
    <div>Chip: <span id="sys_chip">-</span></div>
    <div>Firmware: <span id="sys_fw">-</span></div>
    <div>Web-UI: <span id="sys_html">-</span></div>
    <div>Uptime: <span id="sys_uptime">-</span></div>
    <div>Freier Heap: <span id="sys_heap">-</span></div>
    <div>IP: <span id="sys_ip">-</span></div>
    <div>RSSI: <span id="sys_rssi">-</span></div>
  </div>

  <div class="wifi_actions">
    <button type="button" class="button" onclick="do_cmd('wifi_scan', '1')">WLAN scannen</button>
    <button type="button" class="button" onclick="do_cmd('sys_reboot', '1')">Neustart</button>
  </div>

  <div id="wifi_scan_list"></div>

  <div class="wifi_form">
    <input id="wifi_ssid" type="text" placeholder="SSID">
    <input id="wifi_pass" type="password" placeholder="Passwort">
    <button type="button" class="button" onclick="saveWifiCredentials()">WLAN speichern</button>
  </div>
</section>
```

## 4. Verarbeitung im Browser (`web_src/espnode.js`)

```js
function addWifiScanEntry(raw) {
  const list = document.getElementById("wifi_scan_list");
  if (!list || typeof raw !== "string") return;

  const [ssid = "", rssi = "", auth = ""] = raw.split(";");
  if (!ssid) return;

  const row = document.createElement("button");
  row.type = "button";
  row.className = "wifi_scan_row";
  row.textContent = `${ssid} (${rssi} dBm, ${auth})`;
  row.addEventListener("click", () => {
    const ssidInput = document.getElementById("wifi_ssid");
    if (ssidInput) ssidInput.value = ssid;
  });
  list.appendChild(row);
}

function saveWifiCredentials() {
  const ssid = document.getElementById("wifi_ssid")?.value.trim() || "";
  const pass = document.getElementById("wifi_pass")?.value || "";
  if (!ssid) return;
  do_cmd("wifi_save", `${ssid};${pass}`);
}
```

Im `DOMContentLoaded`-Block wird zusätzlich `htmlversion` in `#sys_html` eingetragen, damit sofort erkennbar ist, ob `uploadfs` die aktuelle Weboberfläche übertragen hat.

## 5. Asynchroner WLAN-Scan auf dem ESP (`ArduinoJson` v7)

```cpp
#include <ArduinoJson.h>
#include <WiFi.h>

bool wifiScanPending = false;

void startAsyncWifiScan() {
  if (!wifiScanPending) {
    WiFi.scanDelete();
    WiFi.scanNetworks(true, false);
    wifiScanPending = true;
  }
}

void pollAsyncWifiScan(AsyncWebSocket& ws) {
  if (!wifiScanPending) return;
  int16_t count = WiFi.scanComplete();
  if (count == WIFI_SCAN_RUNNING) return;

  wifiScanPending = false;
  JsonDocument doc;
  doc["wifi_scan_clear"] = 1;

  for (int16_t i = 0; i < count; i++) {
    String key = String("wifi_scan_add") + String(i);
    String auth = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN) ? "OPEN" : "WPA";
    doc[key] = WiFi.SSID(i) + ";" + String(WiFi.RSSI(i)) + ";" + auth;
  }

  WiFi.scanDelete();
  String out;
  serializeJson(doc, out);
  ws.textAll(out);
}
```

Rufe `pollAsyncWifiScan(ws)` regelmäßig in `loop()` auf. Sobald `WiFi.scanComplete()` eine Zahl `>= 0` liefert, gehen alle gefundenen Netze in einem JSON-Paket an die offenen Browser-Tabs, und `WiFi.scanDelete()` gibt den Scan-Puffer sofort wieder frei.

## 6. Test-JSON-Sammlung für die Browser-Konsole

```js
const sim = (obj) => onMessage({ data: JSON.stringify(obj) });
window.do_cmd = (cmd, attr) => console.log("TX ->", JSON.stringify({ [cmd]: String(attr) }));

sim({
  sys_chip: "ESP32-S3",
  sys_fw: "2.4.0",
  sys_uptime: "03:14:22",
  sys_heap: "148 KB",
  sys_ip: "192.168.178.42",
  sys_rssi: "-61 dBm",
  wifi_scan_clear: 1,
  wifi_scan_add0: "Heimnetz;-58;WPA",
  wifi_scan_add1: "Gaeste;-74;OPEN"
});
```

## 7. Checkliste

1. WLAN-Scan auf dem ESP immer asynchron (`WiFi.scanNetworks(true, false)`) starten und danach `WiFi.scanDelete()` aufrufen.
2. SSID-Namen per `textContent` rendern, damit Sonderzeichen in fremden Netzwerknamen kein HTML ausführen.
3. Passwort-Feld (`#wifi_pass`) niemals im Klartext vom ESP zurücksenden.
4. Vor dem Flashen mit den Konsolen-Snippets testen und danach `buildfs` / `uploadfs` ausführen.
