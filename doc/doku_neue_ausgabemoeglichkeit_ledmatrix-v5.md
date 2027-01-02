# Neue Ausgabemöglichkeit in der ESPNode-Weboberfläche einrichten (Beispiel: LED-Matrix + Vorlagen für `sw_` / `sens_`)

Diese Anleitung beschreibt Schritt für Schritt, welche Dateien und Code-Stellen angepasst werden müssen, wenn eine komplett neue Ausgabekomponente in die Weboberfläche integriert wird. Als konkretes Beispiel dient die **LED-Matrix** unter der Annahme, dass rund um die Matrix noch nichts im Projekt vorhanden ist. Zusätzlich zeigen Kapitel 8 und 9 **benannte Mehrfach-Ausgaben** (analog zu `sw_` und `sens_`), den Versand mit **`ArduinoJson` v7** auf dem ESP und den **interaktiven Rückkanal** per `do_cmd`. Kapitel 10 liefert eine direkt kopierbare Komplettvorlage für neue `sw_`- und `sens_`-Module, und Kapitel 11 enthält eine Test-JSON-Sammlung für die Browser-Konsole ohne ESP-Hardware.

## Architektur-Überblick

Die Weboberfläche von ESPNode trennt Quelldateien (`web_src/`) und fertig gepackte Dateisystem-Dateien (`data/`):

1. **ESP-Firmware (C++)** sendet JSON-Nachrichten über den WebSocket-Endpunkt `/ws` und wertet eingehende Befehle aus.
2. **HTML (`web_src/index.html`)** stellt einen Container bereit, der initial über die CSS-Klasse `hidden` ausgeblendet bleibt.
3. **CSS (`web_src/style.css`)** definiert das Layout der neuen Ausgabe (z. B. Zeilen und einzelne Matrix-Punkte).
4. **JavaScript (`web_src/espnode.js`)** hält den Zustand in globalen Variablen, verarbeitet eingehende WebSocket-Keys in `prozessJS(key, val)` (oder per Präfix-Batch in `onMessage`) und blendet den Container mit `show(...)` / `hide(...)` ein oder aus.
5. **Build-Pipeline (`scripts/prepare_web.py`)** minifiziert und komprimiert die Dateien beim `buildfs`-Lauf nach `data/`.

## Schritt 1: WebSocket-Protokoll festlegen

Lege vor dem Programmieren eindeutige JSON-Keys fest, die der ESP an den Browser sendet. Für eine einzelne LED-Matrix werden diese Keys genutzt:

| JSON-Key | Beispielwert | Bedeutung |
| --- | --- | --- |
| `matrix_x` | `8` | Anzahl der Spalten (Breite in Punkten) |
| `matrix_y` | `8` | Anzahl der Zeilen (Höhe in Punkten) |
| `show_matrix` | `1` | Erzeugt das DOM-Raster einmalig und blendet den Bereich ein |
| `matrix` | `"10010011..."` | Zeichenkette der Länge `matrix_x * matrix_y` (`"1"` = an, `"0"` = aus) |

Wichtig: `matrix_x` und `matrix_y` müssen **vor** `show_matrix` gesendet werden (oder im selben JSON-Objekt davor stehen), weil `show_matrix` das Raster mit den gespeicherten Maßen aufbaut.

## Schritt 2: Container im HTML anlegen (`web_src/index.html`)

Ergänze im Hauptbereich (`#page_main`) einen eigenen Container mit der Klasse `hidden`, damit bei Geräten ohne LED-Matrix beim Laden nichts sichtbar ist:

```html
<section id="ledmatrix" class="card hidden">
  <div id="display"></div>
</section>
```

* `id="ledmatrix"` steuert die Sichtbarkeit über `show("ledmatrix")` und `hide("ledmatrix")`.
* `id="display"` nimmt die dynamisch erzeugten Zeilen und Punkte auf.

## Schritt 3: Styling ergänzen (`web_src/style.css`)

Füge die Klassen für die Zeilen (`.ledmatrix_line`) und die einzelnen Punkte (`.ledmatrix_dot`) hinzu. Stelle sicher, dass `.hidden` weiterhin `display: none;` setzt und nicht durch eine spezifischere Regel überschrieben wird:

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

Deklariere am Dateianfang mit `let` die Maße und ein Flag, das verhindert, dass das DOM-Raster bei wiederholten Nachrichten doppelt erzeugt wird:

```js
let ledmatrix_active = 0;
let ledmatrix_x = 8;
let ledmatrix_y = 8;
```

* `ledmatrix_x` und `ledmatrix_y` starten mit sinnvollen Standardwerten (`8`).
* `ledmatrix_active` merkt sich (`0` oder `1`), ob die Kindelemente unter `#display` bereits angelegt wurden.

## Schritt 5: WebSocket-Nachrichten in `prozessJS(key, val)` verarbeiten

`onMessage(event)` parst jede WebSocket-Nachricht als JSON und ruft für jeden nicht speziell abgefangenen Key automatisch `prozessJS(key, val)` auf. Ergänze im `switch (key)` die vier `case`-Zweige:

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

### Wichtige Details zur Index-Berechnung

* Die Punkt-IDs laufen zeilenweise von `0` bis `ledmatrix_x * ledmatrix_y - 1` über `const z = ledmatrix_x * y + x;`.
* Die vom ESP gesendete Zeichenkette `matrix` muss exakt dieselbe Reihenfolge (Zeile `0` von links nach rechts, dann Zeile `1` usw.) verwenden.
* `show("ledmatrix")` entfernt die Klasse `hidden` vom äußeren Container.

## Schritt 6: Daten vom ESP senden (C++ / WebSocket)

Sende beim Verbindungsaufbau eines neuen Clients zuerst die Dimensionen und `show_matrix`, und danach bei jeder Änderung nur noch den kompakten `matrix`-String:

```cpp
// Einmalig beim Verbindungsaufbau (onConnect):
ws.text(client->id(), R"({"matrix_x":8,"matrix_y":8,"show_matrix":1})");

// Bei jeder Inhaltsänderung:
ws.textAll(R"({"matrix":"1000000101000010001001000001100000011000001001000100001010000001"})");
```

Bei größeren Matrizen (z. B. `32 x 8` = `256` Zeichen) bleibt die Nachricht dadurch klein und schont Heap sowie WebSocket-Puffer auf ESP8266 und ESP32.

## Schritt 7: Dateisystem neu bauen und testen

1. Prüfe in `web_src/.webignore`, dass `index.html`, `style.css` und `espnode.js` nicht versehentlich über `skip:` ausgeschlossen sind.
2. Starte in VS Code / PlatformIO den Task `buildfs` (und anschließend `uploadfs`), damit `scripts/prepare_web.py` `data/` leert und die aktualisierten Dateien neu erzeugt.
3. Öffne die Weboberfläche mit Browser-DevTools (Netzwerk -> WS) und prüfe:
   * Ohne `show_matrix` bleibt `<section id="ledmatrix" class="card hidden">` unsichtbar.
   * Nach `{"matrix_x":8,"matrix_y":8,"show_matrix":1}` entstehen 8 `.ledmatrix_line`-Divs mit je 8 `.ledmatrix_dot`-Divs (`disp_dot_0` bis `disp_dot_63`).
   * Nach `{"matrix":"..."}` wechseln alle Stellen mit `"1"` auf `white` und alle mit `"0"` auf `#334155`.

## Schritt 8: Benannte Mehrfach-Ausgaben (analog zu `sw_` und `sens_`)

Wenn ein ESP mehrere gleichartige Instanzen liefern soll (z. B. zwei LED-Matrizen `mat_flur` und `mat_buero` mit eigenen Maßen), stoßen feste IDs wie `disp_dot_0` an ihre Grenzen. Übernimm stattdessen das bestehende Muster aus `switchRegistry` (`sw_`) und `sensorRegistry` (`sens_`).

### 8.1 WebSocket-Format mit Präfix

Jede Instanz bekommt einen Key mit festem Präfix (`mat_`) und ein JSON-Objekt als Wert:

```json
{
  "mat_flur": { "label": "Flur", "x": 8, "y": 8, "val": "10010011..." },
  "mat_buero": { "name": "buero", "label": "Büro", "x": 16, "y": 8, "val": "00110011..." }
}
```

* Ohne `name` wird der Teil hinter `mat_` (`key.slice(4)`) als eindeutiger Schlüssel verwendet.
* Teil-Updates (z. B. nur `{"mat_flur": {"val": "..."}}`) sind jederzeit möglich, weil die Registry `x`, `y`, `label`, `val` und die erzeugten Punkt-Referenzen pro Instanz speichert.

### 8.2 HTML-Container und dynamische Sichtbarkeit

Lege in `web_src/index.html` einen leeren Container mit `class="hidden"` an:

```html
<section id="matrices_container" class="card hidden"></section>
```

Trage `"matrices_container"` in `DYNAMIC_CONTAINERS` in `web_src/espnode.js` ein, damit `updateAllDynamicContainers()` und `updateContainerVisibility("matrices_container")` ihn wie `switches_container`, `sensors_container` und `texts_container` automatisch verwalten:

```js
const DYNAMIC_CONTAINERS = [
  "switches_container",
  "sensors_container",
  "texts_container",
  "matrices_container"
];
```

### 8.3 Registry, `onMessage`-Batch und Renderer in `web_src/espnode.js`

1. Lege am Dateianfang eine `const`-Registry an:

```js
const matrixRegistry = new Map();
```

2. Sammle in `onMessage(event)` alle Keys mit Präfix `mat_` (analog zu `swBatch` und `sensorBatch`) und rufe nach der Schleife `handleNamedMatrices(matrixBatch)` auf:

```js
  const matrixBatch = {};

  Object.entries(msg).forEach(([key, val]) => {
    if (key.startsWith("mat_") && val && typeof val === "object") {
      const matName = val.name || key.slice(4);
      matrixBatch[matName] = val;
      return;
    }
    // bestehende Zweige fuer sw_, sens_ und prozessJS(...)
  });

  if (Object.keys(matrixBatch).length > 0) {
    handleNamedMatrices(matrixBatch);
  }
```

3. Erzeuge jede Instanz einmalig in `ensureMatrixCard(matName)` und speichere Zustand (`val`) sowie die erzeugten Dot-Elemente (`dots`) direkt in der Registry (so sind keine globalen IDs wie `disp_dot_0` mehr nötig):

```js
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

### 9.1 `mat_`-Nachrichten auf dem ESP zusammenbauen

Mit `ArduinoJson` 7.x nutzt du `JsonDocument` ohne feste Byte-Größe und serialisierst direkt in einen `String`:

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

  if (clientId != 0) {
    ws.text(clientId, out);
  } else {
    ws.textAll(out);
  }
}
```

* Beim `WS_EVT_CONNECT` eines neuen Clients rufst du `sendMatrixUpdate(ws, matrices[0], true, client->id())` auf, damit Label und Abmessungen einmalig übertragen werden.
* Bei späteren Änderungen genügt `includeMeta = false`, sodass nur noch `name` und `val` über den WebSocket gehen.

### 9.2 Rückkanal (`do_cmd`) im WebSocket-Handler auswerten

Ein Klick auf einen Punkt im Browser ruft `do_cmd("mat_flur", "19:1")` auf. `do_cmd` sendet daraus das JSON-Objekt `{"mat_flur":"19:1"}` an `/ws`. Im `WS_EVT_DATA`-Handler auf dem ESP liest du Index und neuen Zustand (`0` oder `1`) aus, aktualisierst `m.bits` und schickst das Update an alle verbundenen Clients zurück:

```cpp
void handleWsJson(AsyncWebSocket& ws, const uint8_t* data, size_t len) {
  JsonDocument doc;
  if (deserializeJson(doc, data, len)) {
    return;
  }

  for (JsonPair kv : doc.as<JsonObject>()) {
    const char* key = kv.key().c_str();
    if (strncmp(key, "mat_", 4) != 0) {
      continue;
    }

    const char* targetName = key + 4;
    String payload = kv.value().as<String>();
    int sep = payload.indexOf(':');
    if (sep <= 0) {
      continue;
    }

    int idx = payload.substring(0, sep).toInt();
    char stateChar = (payload.substring(sep + 1).toInt() != 0) ? '1' : '0';

    for (LedMatrixState& m : matrices) {
      if (strcmp(m.name, targetName) == 0 && idx >= 0 && idx < static_cast<int>(m.bits.length())) {
        m.bits.setCharAt(idx, stateChar);
        // Hier Hardware-Treiber aktualisieren (z. B. LED_Matrix neu zeichnen)
        sendMatrixUpdate(ws, m, false);
        break;
      }
    }
  }
}
```

Durch das abschließende `sendMatrixUpdate(ws, m, false)` bestätigt der ESP den tatsächlichen Zustand und hält gleichzeitig mehrere geöffnete Browser-Tabs synchron.

## Schritt 10: Kompakte Vorlage für neue `sw_`- und `sens_`-Module

Da `switchRegistry` (`sw_`) und `sensorRegistry` (`sens_`) in `web_src/espnode.js` bereits vollständig verdrahtet sind, braucht ein neuer Schalter oder Sensor **keine Änderung an HTML, CSS oder JavaScript**. Es genügt, auf dem ESP das passende JSON-Objekt an `/ws` zu senden und für Schalter die eingehenden Befehle auszuwerten.

### 10.1 Unterstützte JSON-Felder im Überblick

| Modul | Präfix | Felder im JSON-Objekt | Rückkanal beim Klick / Ziehen |
| --- | --- | --- | --- |
| Schalter (`switches_container`) | `sw_` | `name` (optional), `label`, `val` (`0`/`1`), `timer` (Restminuten), `progress` (`0`–`100`), `slider` (`{ name, label, min, max, val }`), `dia` (Bitstring bis 192 Zeichen) | `{"<swName>":"0"\|"1"\|"1h".."6h"}` bzw. `{"<slider.name>":"<wert>"}` |
| Sensor (`sensors_container`) | `sens_` | `name` (optional), `label`, `unit`, `val` | keiner (reine Anzeige) |

### 10.2 C++-Vorlage für ein neues `sw_`- und `sens_`-Modul (`ArduinoJson` v7)

```cpp
#include <ArduinoJson.h>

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

SwitchModule demoSwitch = {
  "pumpe",
  "Gartenpumpe",
  false,
  0,
  0,
  "pumpe_pwm",
  "Leistung",
  0,
  100,
  60,
  ""
};

SensorModule demoSensor = {
  "temp_aussen",
  "Aussentemperatur",
  "°C",
  21.4f
};

void sendSwitchModule(AsyncWebSocket& ws, const SwitchModule& sw, bool includeMeta, uint32_t clientId = 0) {
  JsonDocument doc;
  String key = String("sw_") + sw.name;
  JsonObject obj = doc[key].to<JsonObject>();

  obj["name"] = sw.name;
  if (includeMeta) {
    obj["label"] = sw.label;
  }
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

  if (sw.diaBits.length() > 0) {
    obj["dia"] = sw.diaBits;
  }

  String out;
  serializeJson(doc, out);
  if (clientId != 0) {
    ws.text(clientId, out);
  } else {
    ws.textAll(out);
  }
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
  if (clientId != 0) {
    ws.text(clientId, out);
  } else {
    ws.textAll(out);
  }
}
```

### 10.3 Rückkanal für das neue `sw_`-Modul auswerten

Beachte den Unterschied zum `mat_`-Beispiel: `ensureSwitchCard` sendet bei Button- und Timer-Klicks direkt `do_cmd(swName, nextVal)` bzw. `do_cmd(swName, "1h")` (also **ohne** `sw_`-Präfix) und beim Slider `do_cmd(slider.name, value)`:

```cpp
void handleSwitchCommand(AsyncWebSocket& ws, const char* key, const String& value, SwitchModule& sw) {
  if (strcmp(key, sw.name) == 0) {
    if (value == "0" || value == "1") {
      sw.state = (value == "1");
      if (!sw.state) {
        sw.timerMin = 0;
        sw.progress = 0;
      }
    } else if (value.endsWith("h")) {
      int hours = value.substring(0, value.length() - 1).toInt();
      if (hours > 0) {
        sw.state = true;
        sw.timerMin = static_cast<uint16_t>(hours * 60);
        sw.progress = 100;
      }
    }
    // Hardware-Ausgang schalten und neuen Zustand an alle Browser melden
    sendSwitchModule(ws, sw, false);
  } else if (sw.sliderName && strcmp(key, sw.sliderName) == 0) {
    sw.sliderVal = constrain(value.toInt(), sw.sliderMin, sw.sliderMax);
    // PWM / Sollwert uebernehmen und synchronisieren
    sendSwitchModule(ws, sw, false);
  }
}
```

## Kapitel 11: Test-JSON-Sammlung für die Browser-Konsole (ohne ESP-Hardware)

In den Browser-DevTools (Tab **Console**) kannst du jede WebSocket-Nachricht direkt über `onMessage({ data: JSON.stringify(...) })` einspeisen – ganz ohne laufenden ESP.

### 11.1 Mini-Helfer einmalig in der Konsole anlegen

```js
const sim = (obj) => onMessage({ data: JSON.stringify(obj) });
```

### 11.2 Schalter (`sw_`) inkl. Timer, Slider und Diagramm testen

```js
sim({
  sw_pumpe: {
    name: "pumpe",
    label: "Gartenpumpe",
    val: 1,
    timer: 95,
    progress: 65,
    slider: {
      name: "pumpe_pwm",
      label: "Leistung",
      min: 0,
      max: 100,
      val: 60
    },
    dia: "11110000111111110000000011111111".repeat(6)
  }
});
```

Teil-Update (nur Zustand und Timer ändern, Metadaten bleiben erhalten):

```js
sim({
  sw_pumpe: {
    val: 0,
    timer: 0,
    progress: 0
  }
});
```

### 11.3 Sensoren (`sens_`) testen

```js
sim({
  sens_temp_aussen: {
    name: "temp_aussen",
    label: "Aussentemperatur",
    unit: "°C",
    val: 21.4
  },
  sens_feuchte: {
    label: "Luftfeuchte",
    unit: "%",
    val: 58
  }
});
```

Reines Wert-Update ohne `label` und `unit`:

```js
sim({
  sens_temp_aussen: { val: 22.1 }
});
```

### 11.4 Textausgaben (`out1` bis `out4`) testen

```js
sim({
  out1: "Betriebsart: Automatik",
  out2: "Letzter Lauf: 08:15 Uhr"
});
```

### 11.5 LED-Matrix testen (Einzelausgabe und `mat_`-Mehrfachausgabe)

Für die bestehende Einzelausgabe in `prozessJS` (`matrix_x`, `matrix_y`, `show_matrix`, `matrix`):

```js
sim({
  matrix_x: 8,
  matrix_y: 8,
  show_matrix: 1,
  matrix: "1000000101000010001001000001100000011000001001000100001010000001"
});
```

Für die erweiterte `mat_`-Variante aus Kapitel 8 (sobald `handleNamedMatrices` eingebaut ist):

```js
sim({
  mat_flur: {
    name: "flur",
    label: "Flur",
    x: 8,
    y: 8,
    val: "1111111110000001101111011010010110100101101111011000000111111111"
  }
});
```

### 11.6 Rückkanal (`do_cmd`) ohne offene WebSocket-Verbindung mitlesen

Da `do_cmd` nur sendet, wenn `websocket.readyState === WebSocket.OPEN` ist, kannst du `do_cmd` für lokale Klick-Tests kurz auf `console.log` umbiegen:

```js
window.do_cmd = (cmd, attr) => console.log("TX ->", JSON.stringify({ [cmd]: String(attr) }));
```

## Checkliste für weitere neue Ausgabemöglichkeiten

1. Prüfen, ob das bestehende `sw_`- oder `sens_`-Schema aus Kapitel 10 bereits ausreicht (dann sind keine Frontend-Änderungen nötig).
2. Andernfalls entscheiden: Einzelausgabe (`prozessJS`-Keys wie `matrix`) oder benannte Mehrfach-Ausgabe (Präfix wie `mat_` + `Map`-Registry).
3. Container mit `class="hidden"` in `web_src/index.html` anlegen und bei dynamischen Containern in `DYNAMIC_CONTAINERS` aufnehmen.
4. Passende Layout-Klassen in `web_src/style.css` ergänzen.
5. Globale Zustandsvariablen oder `Map`-Registry mit `const` oder `let` und klaren Startwerten in `web_src/espnode.js` definieren.
6. Verarbeitung in `prozessJS(key, val)` oder über einen Batch-Handler in `onMessage(event)` ergänzen und Sichtbarkeit über `show(...)`/`hide(...)` bzw. `updateContainerVisibility(id)` steuern.
7. Versand mit `ArduinoJson` (`JsonDocument`) und optionalen Rückkanal über `do_cmd` im WebSocket-Handler des ESP implementieren.
8. Vorab lokal mit den Test-JSON-Snippets aus Kapitel 11 prüfen, danach Dateisystem über `buildfs` / `uploadfs` aktualisieren.
