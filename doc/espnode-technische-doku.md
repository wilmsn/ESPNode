# ESPNode Webfrontend – Technische Dokumentation

Stand: 26. Dezember 2026 | HTML-Basisversion: `1.1.01` (Cache-Busting bis `?v=1.1.04`)

## 1. Dateistruktur und Auslieferung

| Datei | Aufgabe |
| --- | --- |
| `index.html` | Hauptoberfläche (Status, Canvas, Schalter, Slider, LED-Matrix, Audio, Konsole, Einstellungen, Systeminfo, Navigation) |
| `ap.html` | WLAN-Einrichtung für AP-Modus und Aufruf über den Button **WLAN konfigurieren** (`switch_ap()`) |
| `style.css` | Zentrales Theme (`:root`, `body.light-mode`), `.hidden`, Layout und Button-Zustände |
| `espnode.js` | WebSocket-Client, DOM-Steuerung, Diagramm (`myCanvas`), Audio-, Konsolen-, Einstellungs- und Systeminfo-Logik (ersetzt `script.js`) |

### Cache-Busting

Nach Änderungen an CSS oder JS verhindert ein Query-Parameter das Laden veralteter Browser-Dateien (`ESPAsyncWebServer` ignoriert den Query-String beim Ausliefern):

```html
<link rel="stylesheet" type="text/css" href="style.css?v=1.1.04">
<script src="espnode.js?v=1.1.04" defer></script>
```

### Minifizierung und Gzip unter Linux

Mit `minify` (*tdewolff*, Installation per `sudo apt update && sudo apt install minify`) lassen sich die Dateien für LittleFS verkleinern und direkt mit `gzip -9` komprimieren:

```bash
mkdir -p data
minify index.html | gzip -9 > data/index.html.gz
minify ap.html    | gzip -9 > data/ap.html.gz
minify style.css  | gzip -9 > data/style.css.gz
minify espnode.js | gzip -9 > data/espnode.js.gz
```

Alternativ mit Node.js (`npm install -g html-minifier-terser clean-css-cli terser`):

```bash
html-minifier-terser --collapse-whitespace --remove-comments index.html -o data/index.html
cleancss -o data/style.css style.css
terser espnode.js -c -m -o data/espnode.js
```

## 2. Sichtbarkeit, Theme und Button-Farben

### Sichtbarkeit über `.hidden`

Inline-`display: none` wird durch eine zentrale Klasse ersetzt:

```css
.hidden {
  display: none !important;
}
```

- Initial ausgeblendete Elemente (inklusive `<canvas id="myCanvas" class="hidden" ...>`) erhalten im HTML die Klasse `hidden`.
- `show(id)` entfernt `hidden` (`classList.remove("hidden")`), `hide(id)` setzt `hidden` (`classList.add("hidden")`).
- `draw_sw_diagramm()` blendet `#myCanvas` erst bei eintreffenden Diagrammdaten (`sw1_dia` bis `sw4_dia`) per `show("myCanvas")` ein.

### Hell-/Dunkelmodus und zentrale Button-Variablen

Standard ist der dunkle Modus (`:root`). Der Button `#theme_toggle` schaltet `body.light-mode` um und speichert die Wahl in `localStorage` unter dem Schlüssel `espnode_theme` (`"dark"` oder `"light"`). Beide Seiten (`index.html` und `ap.html`) lesen denselben Schlüssel aus.

Die Button-Farben liegen zentral in `:root` und gelten für Tag- und Nachtmodus gleichermaßen:

```css
:root {
  --but-bg-handover: #b14e65;
  --but-bg-active: #a80329;
  --but-border: #a80329;
}
```

- `--but-border` setzt den Rahmen (`2px solid var(--but-border)`) für aktive und passive Buttons (`.sw_button`, `.button`).
- `--but-bg-handover` färbt den Hover-/Handover-Zustand (`:hover`).
- `--but-bg-active` färbt aktive Buttons (`.is-active`, `:active`).
- `setButtonState(btn, active)` in `espnode.js` schaltet `.is-active` und den Text `"ein"` / `"aus"` um, statt Inline-Farben (`yellow` / `black`) zu setzen.

## 3. WebSocket-Protokoll (Frontend <-> ESP32)

Verbindung: `ws://<window.location.hostname>/ws` (Text-Frames mit JSON).

### Senden vom Frontend (`Command: value`)

- `do_cmd(cmd, attr)` sendet `JSON.stringify({ [cmd]: String(attr) })`.
- Slider (`initSlider`) senden über `do_cmd(nameVar, this.value)`.
- Die Konsole (`#console_cmd`) trennt Eingaben am ersten `:` oder `=` in `cmd` und `value`; Befehle ohne Trennzeichen (z. B. `help`, `settings`) gehen als `{ "<cmd>": "1" }` raus.
- `store()` bündelt alle geänderten Einstellungen (`rf24gw_*`, `mqtt*`, `log_*`) in einem einzigen JSON-Objekt und sendet nichts, wenn keine Änderung vorliegt.

### Empfang auf dem ESP32 (`handleWebSocketMessage`)

`handleWebSocketMessage` erkennt JSON-Objekte (beginnend mit `{` oder `"`), liest jedes `"Command": "value"`-Paar mit Escape-Behandlung (`readJsonToken`, sodass `:` und `=` in Passwörtern erhalten bleiben) und übergibt es an `dispatchWsCmd(cmd, value)`:

| Kommando | Ziel auf dem ESP32 |
| --- | --- |
| `ws_sysinfo` | `prozess_sysinfo()` |
| `wifiscan` | `prozess_wifiscan()` |
| `wifishow` | `prozess_wifishow()` |
| sonstige | `prozess_cmd(cmd, value)` |

Als Rückwärtskompatibilität bleibt für Nicht-JSON-Nachrichten der Fallback auf `cmd:value` / `cmd=value` erhalten.

## 4. Systeminfo-Darstellung

`switch_sysinfo()` setzt `#Tab` zurück, bindet den Scan-Button (`#wifiscan`) ein und sendet `ws_sysinfo`. Eingehende JSON-Pakete werden in `prozessJS` per `tab.insertRow()` in `#Tab` eingetragen:

- **Host:** `Platform`, `Cores`, `Hostname`, `CpuFreq`, `FlashSize`, `FlashFreq`, `Sketchsize`, `Freespace`, `Heap_free`, `Heap_max`, `Heap_frag`, `PSRamSize`, `PsRamFree`, `ResetReason`, `Vcc`, `MBTemp` (mit `&deg;C`), `UpTime`
- **Network:** `IP`, `SubNetMask`, `GW-IP`, `DnsIP`, `SSID`, `Channel`, `BSSID`, `MAC`
- **Build System:** `IdeVer`, `CoreVer`, `SdkVer`, `SW` (hängt zusätzlich `HTML Version` aus `htmlversion` an)
- Generische Einträge (`tab_head`, `tab_line`) werden parallel unterstützt.

Im Reviver von `onMessage` werden nur `stat` und `stat<Zahl>` (`/^stat\d+$/`) auf den Konsolen-Tab 3 umgeleitet; verschachtelte Hüllen (`typeof val === "object"`) werden übersprungen.

## 5. WLAN-Konfiguration über `ap.html`

- In den Einstellungen entfällt die direkte Eingabe von `wifi_ssid` und `wifi_pass`; stattdessen öffnet **WLAN konfigurieren** (`switch_ap()`) `/ap.html`.
- WiFiMulti-Felder (`wifi_ssid1`/`pass1`, `wifi_ssid2`/`pass2`) sind entfernt.
- Beim Verbindungsaufbau sendet `ap.html` automatisch `{"wifiscan":"1"}` und fragt anschließend `{"wifishow":"1"}` ab.
- `prozess_wifishow()` liefert Zeilen im Format:
  `<SSID> <AA:BB:CC:DD:EE:FF>, Ch:<Kanal> (<RSSI> dBm <Verschlüsselung>)`
  sowie die Statusmeldungen `Scan not finished`, `Scan not started` und `<N> Networks:<br>`.
- `ap.html` filtert die Statusmeldungen aus dem `<select id="wifi_select">`, extrahiert die reine SSID vor der MAC-Adresse (`^(.*?)\s+[0-9A-Fa-f]{2}(?::[0-9A-Fa-f]{2}){5},\s*Ch:\d+`) und übernimmt die Auswahl in `#wifi_ssid`.
- Hinweis für die Firmware: `prozess_wifishow()` ruft `WiFi.scanDelete()` aktuell nach dem `if/else`-Block auf; bei `-1` (`Scan not finished`) löscht das einen laufenden Scan. Die erste Abfrage nach `wifiscan` sollte daher ausreichend warten (z. B. `4500` ms) oder `WiFi.scanDelete()` nur im `else`-Zweig stehen.
- Beim Absenden schickt `ap.html` `{"wifi_ssid":"...","wifi_pass":"...","restart":"1"}` über WebSocket.

## 6. Test-Checkliste (Deployment, AP-Modus & OTA-Update)

### 1. Vorbereitung & Cache-Prüfung
- [ ] In `data/` liegen nur aktuelle Dateien (`index.html`, `ap.html`, `style.css`, `espnode.js` bzw. `.gz`); alte `script.js` / `script.js.gz` sind entfernt.
- [ ] Query-Parameter (`?v=...`) in `index.html` und `ap.html` sind hochgezählt.
- [ ] Im Browser (`F12` -> **Netzwerk**) werden `style.css` und `espnode.js` mit Status `200` ohne Syntaxfehler in der Konsole geladen.
- [ ] Auf der Seite **Systeminfo** stimmt der Eintrag `HTML Version` mit `htmlversion` in `espnode.js` überein.

### 2. Oberfläche, `.hidden` & Farbschema
- [ ] Beim Start der Hauptseite ist `<canvas id="myCanvas">` über die Klasse `hidden` ausgeblendet und erscheint erst, sobald `sw1_dia` bis `sw4_dia` eintreffen.
- [ ] Der Umschalter `#theme_toggle` wechselt zwischen Dunkel- und Hellmodus (`body.light-mode`); die Auswahl bleibt nach Neuladen und beim Wechsel auf `/ap.html` erhalten (`espnode_theme` in `localStorage`).
- [ ] Button-Rahmen (`--but-border: #a80329`), Hover/Handover (`--but-bg-handover: #b14e65`) und aktiver Zustand (`--but-bg-active: #a80329` über `.is-active`) greifen im Tag- und Nachtmodus.

### 3. JSON-WebSocket-Befehle & Einstellungen
- [ ] Schalter (`sw1`–`sw4`), Slider und Audio-Buttons senden im WebSocket-Frame-Inspektor (`F12` -> **Netzwerk** -> **WS**) gültiges JSON im Format `{"Command":"value"}`.
- [ ] Konsolenbefehle ohne Trennzeichen (z. B. `help`, `settings`) gehen als `{"help":"1"}` raus; Befehle mit `:` oder `=` werden korrekt getrennt.
- [ ] In **Einstellungen** sind keine Eingabefelder für `wifi_ssid` / `wifi_pass` mehr vorhanden; **Speichern** ohne Änderung meldet `"Keine Änderungen vorhanden"` und sendet keinen Frame.
- [ ] Geänderte RF24-/MQTT-/Log-Einstellungen werden beim Klick auf **Speichern** gebündelt in einem einzigen JSON-Frame gesendet und nach einem Neustart wieder korrekt geladen.

### 4. Systeminfo
- [ ] Beim Klick auf **Systeminfo** erscheinen die Blöcke **Host**, **Network** und **Build System** vollständig (inklusive `Platform`, `MBTemp` mit `°C`, `SW` und `HTML Version`).
- [ ] Der Button **Scan** in der Systeminfo-Tabelle listet gefundene Netze unter `#wifinw2` auf.

### 5. AP-Modus & `ap.html`
- [ ] Der Button **WLAN konfigurieren** in den Einstellungen öffnet `/ap.html` (gleiches Verhalten wie im AP-Modus des ESP32).
- [ ] Es sind keine WiFiMulti-Felder (`wifi_ssid1`/`pass1`, `wifi_ssid2`/`pass2`) vorhanden.
- [ ] Beim Öffnen startet `{"wifiscan":"1"}` automatisch; Statuszeilen (`Scan not finished`, `Scan not started`, `<N> Networks:`) erscheinen nicht als Auswahlpunkt in `#wifi_select`.
- [ ] Beim Auswählen eines Eintrags (auch mit Leerzeichen oder Klammern in der SSID) landet nur die reine SSID ohne MAC-Adresse/Kanal/RSSI in `#wifi_ssid`.
- [ ] Sonderzeichen (`:`, `=`, `"`, `\`) im WLAN-Passwort werden beim Speichern über `{"wifi_ssid":"...","wifi_pass":"...","restart":"1"}` unverfälscht übernommen und der ESP32 startet neu.
- [ ] Nach dem Neustart verbindet sich der ESP32 mit dem gewählten WLAN und ist wieder unter seinem Hostnamen bzw. seiner IP erreichbar.

### 6. OTA-Update
- [ ] Der Button **Update** leitet auf `/update` weiter.
- [ ] Nach dem Firmware- und/oder LittleFS-OTA-Update bleiben gespeicherte Einstellungen (`preferences`) erhalten und das Webfrontend lädt ohne manuelles Cache-Leeren.



# Technische Dokumentation: ESPNode (Reset-Steuerung, Sensoren & Diagramm-Canvas)

## 1. Reset-Taster-Steuerung (GPIO 0)

### Verhalten & Zeitstufen
* **Ruhezustand**: `INPUT_PULLUP` (`HIGH` / `1`), gedrückt entspricht `LOW` / `0`.
* **Ab 5 Sekunden (`resetHold4wifiReset = 5000UL`)**: WLAN-Zugangsdaten werden beim Loslassen gelöscht (`preferences.remove("wifi_ssid")`, `preferences.remove("wifi_pass")`, `WiFi.disconnect(false, true)`) und `rebootflag = true` gesetzt. Zwischen 5 s und 10 s blinkt `LED_BUILTIN` im 250-ms-Takt (2 Hz).
* **Ab 10 Sekunden (`resetHold4factoryReset = 10000UL`)**: Factory-Reset beim Loslassen (`preferences.clear()` plus `WiFi.disconnect(false, true)`, damit auch die separat im ESP-SDK gespeicherten WLAN-Daten gelöscht werden) und Neustart über `rebootflag = true`.
* **Zustandsmerker**: Ein separates `bool resetPressed = false;` verhindert den Sonderfall `millis() == 0` direkt nach dem Booten.
* **LED-Polarität**: Auf ESP8266- und vielen ESP32-Boards ist `LED_BUILTIN` *active-low* (`LOW` = an, `HIGH` = aus), weshalb die Pegel über `LED_ON` / `LED_OFF` gekapselt werden sollten.

### Fehlerbild: Dauerhaftes Hochzählen ohne gedrückten Taster
* **Symptom**: Im Log erscheinen Meldungen wie `Factory Reset bereit...` und `Reset-Button gedrückt seit: 1150 Sekunden`, obwohl der Taster nicht gedrückt ist.
* **Diagnose**:
  1. In `setup()` direkt nach `pinMode(resetButtonPin, INPUT_PULLUP); delay(10);` den Ruhepegel mit `digitalRead(resetButtonPin)` ausgeben.
  2. Liefert der Check `1` (`HIGH`), ist die Hardware in Ordnung und der Pin wird erst später im Programmverlauf auf `LOW` gezogen.
  3. Über `millis()` beim ersten Wechsel auf `LOW` lässt sich eingrenzen, welches Modul zuletzt initialisiert wurde.
* **Ursache im vorliegenden Fall**: Eine fehlerhafte Modulkonfiguration hat GPIO 0 nach dem Start beeinflusst (typische Ursache bei Pin `0`, da nicht explizit auf `-1` gesetzte Pin-Variablen in C++ mit `0` initialisiert werden).

---

## 2. Benannte Sensoren (`sens_*`) per WebSocket-JSON

In `index.html` werden Sensoren im Container `<section id="sensors_container" class="card"></section>` dargestellt. `onMessage()` in `espnode.js` erkennt jedes Top-Level-Feld, dessen Schlüssel mit `sens_` beginnt und auf ein JSON-Objekt zeigt.

### Initiales JSON (Zeile anlegen)
```json
{
  "sens_temp_wohnzimmer": {
    "name": "temp_wohnzimmer",
    "label": "Wohnzimmer",
    "unit": "°C",
    "val": 21.4
  }
}
```
* `name` ist optional; fehlt es, verwendet `espnode.js` automatisch den Teil hinter `sens_` (`key.slice(5)`).
* `label` setzt die Beschriftung (`.sensor_label`), `unit` wird im Eintrag gespeichert und hinter `val` angezeigt.

### Update-JSON (Messwert aktualisieren)
```json
{
  "sens_temp_wohnzimmer": {
    "val": 21.8
  }
}
```
* Bereits gespeicherte Werte für `label` und `unit` bleiben in `sensorRegistry` erhalten.
* Im DOM wird automatisch `21.8 °C` aktualisiert. Mehrere `sens_*`- und `sw_*`-Objekte können in derselben WebSocket-Nachricht kombiniert werden.

---

## 3. Höhe des Diagramm-Canvas per JSON ändern (`dia_set`)

Die Zeichenfläche `<canvas id="myCanvas" class="hidden" width="335" height="100">` steckt in `<section id="dia_section" class="card hidden">`. Beide Elemente bleiben verborgen, bis `draw_sw_diagramm()` aufgerufen wird.

### JSON-Nachricht zum Ändern der Canvas-Höhe
```json
{
  "dia_set": 140
}
```
*(Alternativ funktioniert auch ein String wie `"dia_set": "140"`, da `prozessJS()` mit `Number.parseInt(val, 10)` parst.)*

### Interne Verarbeitung in `espnode.js`
1. `prozessJS("dia_set", val)` berechnet `const h = Math.max(40, Number.parseInt(val, 10) || 0);` – Werte unter `40` werden auf mindestens `40` px begrenzt (ungültige Werte / `0` werden ignoriert).
2. Es werden `c.dataset.baseHeight = String(h)` und `c.setAttribute("height", String(h))` gesetzt.
3. Anschließend wird direkt `draw_sw_diagramm()` aufgerufen:
   * `dia_section` und `myCanvas` werden eingeblendet.
   * Die Zeichenfläche wird unter Berücksichtigung von `window.devicePixelRatio` neu skaliert (`plotH = baseH - 22`, wobei `22` px für die untere Zeitachse reserviert sind).
   * Die verfügbare Diagrammhöhe wird gleichmäßig auf alle Schalter mit gesetztem `dia`-String aufgeteilt (`graphH = Math.floor(plotH / graphs.length)`).
   * Die Breite (`baseWidth`, Standard aus dem `width`-Attribut des `<canvas>`, hier `335` px) wird von `dia_set` nicht verändert.

---

## 4. Bereinigte Altlasten & UI-Anpassungen

* **`index.html`**: `out1` bis `out4` (`out1div`–`out4div`) sowie `rf24` (`rf24div`) wurden entfernt. Übrig bleibt:
  ```html
  <section id="dia_section" class="card hidden">
    <canvas id="myCanvas" class="hidden" width="335" height="100">
      Sorry, your browser does not support canvas.
    </canvas>
  </section>
  ```
* **`espnode.js`**:
  * Die vier alten `case`-Zweige für `out1` bis `out4` in `prozessJS()` sind entfernt.
  * Das Dropdown für die Einschaltdauer nutzt die Einträge `Dauerhaft` (`"1"`), `1 Stunde` (`"1h"`) sowie `2 Stunden` (`"2h"`) bis `6 Stunden` (`"6h"`) und wird bei eingeschaltetem Schalter ausgeblendet.


## 5. Benannte Schalter (`sw_*`) per WebSocket-JSON

`onMessage()` in `espnode.js` erkennt jedes Top-Level-Feld, dessen Schlüssel mit `sw_` beginnt und auf ein JSON-Objekt zeigt. Die Karten werden in der Reihenfolge ihres ersten Eintreffens in `#switches_container` angelegt und über `switchRegistry` nach Namen verwaltet.

### Initiales JSON (Schalter mit Timer, Slider und Verlauf)
```json
{
  "sw_pumpe_garten": {
    "name": "pumpe_garten",
    "label": "Gartenpumpe",
    "val": 1,
    "timer": 45,
    "progress": 75,
    "slider": {
      "name": "pumpe_leistung",
      "label": "Leistung",
      "min": 0,
      "max": 100,
      "val": 60
    },
    "dia": "111100000000000000000000"
  }
}
```

### Bedeutung der Felder
* **`name`** *(optional)*: Eindeutiger Schlüssel für `switchRegistry` und das gesendete Schalt-Kommando. Fehlt `name`, nutzt `espnode.js` automatisch den Teil hinter `sw_` (`key.slice(3)`).
* **`label`**: Anzeigename auf dem Umschalt-Button (`"<label>: ein"` bzw. `"<label>: aus"`) sowie links im Verlaufsdiagramm.
* **`val`**: Schaltzustand (`0` = aus, jeder Wert ungleich `0` wird als `1` = ein behandelt). Ist der Schalter ein (`1`), wird das Dauer-Dropdown ausgeblendet; ist er aus (`0`), erscheint es wieder.
* **`timer` & `progress`**: Restlaufzeit in Minuten (`timer`, formatiert über `formatMinutes()`, z. B. `45 min` oder `1 h 15 min`) und Fortschrittsbalken in Prozent (`progress`, auf `0` bis `100` begrenzt). Die Timer-Zeile ist nur sichtbar, wenn `timer > 0` und `val === 1` gilt.
* **`slider`** *(optional)*: Objekt mit `name`, `label`, `min` (Standard `0`), `max` (Standard `100`) und `val` (Standard `0`). Bei Teil-Updates bleiben zuvor gesetzte Slider-Eigenschaften erhalten.
* **`dia`** *(optional)*: Bitstring aus `'0'` und `'1'` für das Verlaufsdiagramm (maximal die ersten `192` Zeichen werden ausgewertet, was bei `7,5` Minuten pro Slot genau `24` Stunden entspricht). Index `0` liegt ganz rechts beim jüngsten Zeitslot (`x = x_off + (191 - i)`), höhere Indizes wandern nach links in die Vergangenheit. Sobald mindestens ein `sw_*`-Objekt ein `dia`-Feld als String enthält, wird `draw_sw_diagramm()` ausgelöst.

### Update-JSON (reine Zustands- oder Timer-Änderung)
```json
{
  "sw_pumpe_garten": {
    "val": 1,
    "timer": 30,
    "progress": 50
  }
}
```
* Bereits gespeicherte Werte für `label`, `slider` und `dia` bleiben in `switchRegistry` unverändert erhalten.

### Rückrichtung: Kommandos vom Browser an den ESP
Alle Aktionen werden als JSON-Objekt mit String-Wert über den WebSocket gesendet (`do_cmd(cmd, attr)`):
* **Ausschalten**: `{"pumpe_garten": "0"}`
* **Einschalten über Dropdown**: `{"pumpe_garten": "1"}` für `Dauerhaft` bzw. `"1h"` bis `"6h"` für `1 Stunde` bis `6 Stunden`
* **Slider-Änderung** *(beim Loslassen / `change`-Event)*: `{"pumpe_leistung": "80"}`

## 6. LED-Matrix (`matrix_*`) per WebSocket-JSON

Die Ansteuerung der LED-Matrix ist mit dem ursprünglichen ESPNode kompatibel und nutzt weiterhin die vier Schlüssel `matrix_x`, `matrix_y`, `show_matrix` und `matrix` in `prozessJS()`.

### Initiales JSON (Raster aufbauen)
```json
{
  "matrix_x": 8,
  "matrix_y": 8,
  "show_matrix": 1
}
```
* **`matrix_x` & `matrix_y`**: Setzen Spalten- und Zeilenanzahl (`ledmatrix_x` und `ledmatrix_y`, Standard jeweils `8`). Beide Werte müssen **vor** `show_matrix` gesendet bzw. im JSON vor `show_matrix` stehen, damit das Raster mit den gewünschten Abmessungen aufgebaut wird.
* **`show_matrix`**: Erzeugt einmalig (`ledmatrix_active === 0`) innerhalb von `#display` für jede Zeile `y` ein `<div id="disp_line_<y>" class="ledmatrix_line">` und darin für jede Spalte `x` ein `<div id="disp_dot_<z>" class="ledmatrix_dot">` mit dem fortlaufenden Index `z = ledmatrix_x * y + x`. Anschließend wird `#ledmatrix` eingeblendet (`show("ledmatrix")`).

### Update-JSON (Punkte setzen)
```json
{
  "matrix": "1000000101000010001001000001100000011000001001000100001010000001"
}
```
* `matrix` erwartet einen String aus `'0'` und `'1'` in Zeilenreihenfolge (ein Zeichen pro Punkt, bei `8 × 8` also `64` Zeichen).
* Der empfangene String wird in `display.dataset.matrix` zwischengespeichert, sodass `applyTheme()` die Matrix beim Umschalten zwischen Hell- und Dunkel-Modus sofort neu einfärben kann, ohne dass der ESP erneut senden muss.
* Für jedes Zeichen `i` wird auf `disp_dot_<i>` per `style.setProperty("background", ...)` die Farbe abhängig von `document.body.classList.contains("light-mode")` gesetzt:
  * **Dark-Mode** (Standard): `#f8fafc` für `'1'` (aktiv), `#334155` für alle anderen Zeichen (inaktiv).
  * **Light-Mode** (`light-mode`): `#0f172a` für `'1'` (aktiv), `#cbd5e1` für alle anderen Zeichen (inaktiv).

### Voraussetzungen
* **DOM-Struktur**: In `index.html` müssen der Container `#ledmatrix` (initial mit Klasse `hidden`) und das darin liegende Element `#display` vorhanden sein.

## 7. Beliebige Textausgaben (`text_*`) per WebSocket-JSON

`onMessage()` in `espnode.js` erkennt jedes Top-Level-Feld, dessen Schlüssel mit `text_` beginnt und auf ein JSON-Objekt zeigt. Die Zeilen werden in `#texts_container` (initial mit Klasse `hidden`) angelegt und über `textRegistry` nach Namen verwaltet. Der Container wird automatisch eingeblendet, sobald der erste Eintrag erzeugt wird.

### Initiales JSON (Textzeile mit Label anlegen)
```json
{
  "text_status": {
    "name": "status",
    "label": "Meldung",
    "val": "Bereit – warte auf Sensorwerte"
  }
}
```
* **`name`** *(optional)*: Eindeutiger Schlüssel in `textRegistry`. Fehlt `name`, verwendet `espnode.js` automatisch den Teil hinter `text_` (`key.slice(5)`).
* **`label`** *(optional)*: Beschriftung in `.sensor_label`. Ist `label` leer (`""`) oder nicht gesetzt, wird das Label-Element über die Klasse `hidden` ausgeblendet.
* **`val`**: Anzuzeigender Text in `.sensor_value`. Die Ausgabe erfolgt über `textContent`, sodass Sonderzeichen wie `<`, `>` oder `&` unverändert als Klartext erscheinen und kein HTML injiziert wird.
* **Mehrzeilige Texte**: `valueEl` erhält inline `white-space: pre-wrap`, sodass Zeilenumbrüche (`\n`) im JSON direkt als neue Zeilen dargestellt werden, ohne die Sensorzeilen zu verändern.
* **Ausblenden bei leerem Text**: Wird `"val": ""` gesendet, erhält die jeweilige Zeile die Klasse `hidden` (der Eintrag und sein `label` bleiben in `textRegistry` erhalten und erscheinen bei einem späteren nicht-leeren `val` sofort wieder). Sind alle Zeilen ausgeblendet, wird auch `#texts_container` wieder verborgen.

### Update-JSON (nur Text aktualisieren)
```json
{
  "text_status": {
    "val": "Letzte Bewässerung: 06:30 Uhr"
  }
}
```
* Ein zuvor gesetztes `label` bleibt in `textRegistry` erhalten.

### Update-JSON (mehrzeiligen Text aktualisieren)
```json
{
  "text_status": {
    "val": "Zeile 1: OK\nZeile 2: Pumpe im Standby"
  }
}
```

### Update-JSON (Text ausblenden, Textfeld verschwindet)
```json
{
  "text_status": {
    "val": ""
  }
}
```

### Voraussetzungen
* **DOM-Struktur**: In `index.html` muss `<section id="texts_container" class="card hidden"></section>` vorhanden sein. Die Zeilen nutzen dieselben CSS-Klassen (`.sensor_row`, `.sensor_label`, `.sensor_value`) wie die Sensoren.

## 8. Plattformunterschiede beim AP-Start & WLAN-Scan (`ESP8266` vs. `ESP32`)

Der Code läuft auf `ESP8266` sowie der gesamten `ESP32`-Familie (`ESP32`, `ESP32-S3`, `ESP32-C3` usw., die im Arduino-Core alle `ESP32` definieren). Plattformspezifische Aufrufe werden über `#ifdef ESP8266` bzw. `#elif defined(ESP32)` / `#else` getrennt. `USE_WIFIMULTI` ist vollständig entfernt.

### Ursache des unsauberen AP-Starts auf dem ESP8266
* Schlägt `do_wifi_con()` fehl, bleibt `wifiStarted` auf `false`. Eine Bedingung wie `if (wifiStarted) WiFi.disconnect(...);` übersprang deshalb das Beenden des laufenden STA-Verbindungsversuchs.
* Da SoftAP und STA auf dem `ESP8266` ein einziges Funkmodul teilen, suchte der STA-Teil im Hintergrund weiter über alle Kanäle nach `wifi_ssid` und störte den Aufbau des SoftAP.
* Ohne `WiFi.persistent(false)` speicherte das ESP8266-SDK alte `WiFi.begin(...)`-Daten im Flash und startete beim nächsten Booten erneut Hintergrund-Reconnects.

### Plattformtrennung in `startAPMode()`, `do_wifi_con()` & `wifiManager_loop()`
* **`WiFi.disconnect(...)` vor Moduswechsel / Scan** (immer ausführen, unabhängig von `wifiStarted`):
  * **`ESP8266`**: `WiFi.persistent(false);`, `WiFi.setAutoReconnect(false);`, einparametriges `WiFi.disconnect(false);` und `delay(100);`.
  * **`ESP32`-Familie (`#else`)**: `WiFi.setAutoReconnect(false);`, zweiparametriges `WiFi.disconnect(false, false);` und `delay(50);`.
* **Feste SoftAP-IP**: Vor `WiFi.softAP(apSSID)` wird `WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0))` gesetzt. Nach `WiFi.softAP(apSSID)` folgt ein `delay(100);`, bevor `WiFi.softAPIP()` an `dnsServer.start(53, "*", WiFi.softAPIP())` übergeben wird. Der Rückgabewert `apOk` wird seriell mit ausgegeben.
* **Hostname & Verbindungsaufbau in `do_wifi_con()`**:
  * **`ESP8266`**: `WiFi.persistent(false);`, `WiFi.hostname(HOSTNAME);` und `WiFi.begin(wifi_ssid, wifi_pass);`.
  * **`ESP32`-Familie (`#elif defined(ESP32)`)**: Workaround `WIFI_AP` → `WiFi.setHostname(HOSTNAME)` → `WIFI_STA`, anschließender Scan auf das stärkste Netz (`rssi_max`) und gezieltes `WiFi.begin(...)` mit Kanal und BSSID.
* **AP-Loop-Verhalten**: Das frühe `return;` im `if (isAPMode)`-Zweig von `wifiManager_loop()` bleibt bewusst erhalten, da auf dem `ESP8266` im ESPNode kein Reset-Taster verbaut ist und `ElegantOTA` nur im Normalbetrieb laufen soll.

## 9. Sortierter WLAN-Scan (`prozess_wifishow` / `wifi_networks`)

Die Funktion `prozess_wifishow()` in `src/wifimanager.cpp` bereitet das Ergebnis des asynchronen WLAN-Scans (`WiFi.scanComplete()`) für den Browser auf, sortiert die gefundenen Netze absteigend nach Signalstärke (`WiFi.RSSI`) und begrenzt die Ausgabe auf die stärksten Einträge.

### Deklaration & Definition (C++-Regel für Default-Argumente)
* **`src/wifimanager.h`** (Default-Werte stehen ausschließlich im Header):
  ```cpp
  void prozess_wifishow(size_t maxNetworks = 10, bool deduplicateSsid = true);
  ```
* **`src/wifimanager.cpp`** (Definition ohne wiederholte Default-Werte):
  ```cpp
  void prozess_wifishow(size_t maxNetworks, bool deduplicateSsid)
  ```
* Bestehende Aufrufe `prozess_wifishow();` liefern damit automatisch die **10 stärksten** Netze und fassen doppelte SSIDs (z. B. Mesh/Repeater) auf den jeweils stärksten Zugangspunkt zusammen.

### Verarbeitung & JSON-Ausgabe
* **Scan-Status**:
  * `-1` (`WIFI_SCAN_RUNNING`): Sendet `{"wifi_network":"Scan not finished"}`; das Frontend (`case "wifi_network":` in `espnode.js`) fragt nach `1000 ms` automatisch erneut per `do_cmd("wifishow", "1")` an.
  * `-2` (`WIFI_SCAN_FAILED`): Sendet `{"wifi_network":"Scan not started"}`.
* **Filterung & Sortierung**: Leere/versteckte SSIDs werden übersprungen; die übrigen Scan-Indizes werden per `std::sort` absteigend nach `WiFi.RSSI` sortiert (z. B. `-42 dBm` vor `-78 dBm`).
* **JSON-Escaping**: `static String escapeJsonSsid(String s)` maskiert `\`, `"` sowie `\r` und `\n`, bevor der String ins JSON geschrieben wird (vermeidet Scope- oder Namenskonflikte in `src/wifimanager.cpp`).
* **Verschlüsselungsangabe nach Plattform**:
  * **`ESP32`-Familie (`#ifdef ESP32`)**: `WIFI_AUTH_OPEN`, `WEP`, `WPA PSK`, `WPA2 PSK`, `WPA WPA2 PSK`, `WPA2 Enterprise`, `WPA3 PSK`, `WPA2 WPA3 PSK`, `WAPI PSK`.
  * **`ESP8266` (`#elif defined(ESP8266)`)**: `ENC_TYPE_NONE` (`open`), `ENC_TYPE_WEP` (`WEP`), `ENC_TYPE_TKIP` (`WPA PSK`), `ENC_TYPE_CCMP` (`WPA2 PSK`), `ENC_TYPE_AUTO` (`WPA/WPA2 auto`).
* **Ausgabeformat** (wird im Browser von `case "wifi_networks":` in `#wifinw2` gerendert, danach räumt `WiFi.scanDelete()` den Scan-Puffer auf):
  ```json
  {
    "wifi_networks": [
      "Heimnetz AA:BB:CC:DD:EE:FF, Ch:6 (-44 dBm WPA2 PSK)",
      "Nachbar 11:22:33:44:55:66, Ch:1 (-68 dBm WPA2 PSK)"
    ]
  }
  ```
## 10. Passwort-Anzeige auf `ap.html` (`show_wifi_pass`)

Auf der Konfigurationsseite `ap.html` (`data/ap.html`) schaltet die Checkbox `#show_wifi_pass` („Passwort anzeigen“) das Eingabefeld `#wifi_pass` zwischen `type="password"` und `type="text"` um.

* **Kein `name`-Attribut**: Die Checkbox besitzt bewusst kein `name`-Attribut und wird nicht in die WebSocket-Payload (`wifi_ssid`, `wifi_pass`, `restart`) aufgenommen.
* **Automatisches Verbergen beim Absenden**: Im `submit`-Handler von `#wifi_form` wird `show_wifi_pass.checked` wieder auf `false` und `wifi_pass.type` zurück auf `"password"` gesetzt, bevor die Daten über den WebSocket gesendet werden.

## 11. Layout-Angleichung von Schaltern und Sensoren (`style.css`)

In `data/style.css` setzen `.button` und `.custom-select` global `width: 100%`; zusätzlich bringt `.custom-select` `margin: 6px 0 10px` mit. Innerhalb der Flex-Zeile (`controlRow`) von `ensureSwitchCard()` verschiebt das Breite und vertikale Ausrichtung gegenüber `#sensors_container`.

### Ergänzte CSS-Regeln (vor `@media (min-width: 640px)`)
```css
#switches_container,
#sensors_container {
  width: 100%;
}

#switches_container {
  display: flex;
  flex-direction: column;
  gap: 14px;
  padding: 0;
}

#switches_container > .card {
  width: 100%;
}

#switches_container > .card .button {
  width: auto;
  flex: 1 1 auto;
  min-width: 0;
}

#switches_container > .card .custom-select {
  width: auto;
  flex: 0 0 auto;
  margin: 0;
}
```
* **`box-sizing: border-box`** gilt in `data/style.css` bereits global über `*`.
* **`gap: 14px`** übernimmt den Kartenabstand von `.wrapper` und `.div_content`.
* Ist das Dauer-Dropdown bei eingeschaltetem Schalter über `.hidden` (`display: none !important`) ausgeblendet, streckt `flex: 1 1 auto` den Button auf die volle Innenbreite der Karte.

### Timer-Fortschrittsbalken ohne Inline-Styles (`.sw_prg_box` & `.sw_prg_bar`)
In `ensureSwitchCard()` (`data/espnode.js`) werden Rahmen und Füllung des Timer-Balkens nicht mehr über `style.cssText` (mit festem `#22c55e`) gesetzt, sondern über die Klassen aus `data/style.css`:
* `timerBar`: `timerBar.className = "sw_prg_box";` (kompakte `6px`-Optik unter `#switches_container .sw_prg_box` mit `border-radius: 3px`, `border: none`, `background-color: rgba(148, 163, 184, 0.3)` und `margin-top: 4px`).
* `timerBarFill`: `timerBarFill.className = "sw_prg_bar";` plus `timerBarFill.style.width = "0%";` (Füllfarbe zentral über `background-color: var(--but-border)` = `#a80329` in `.sw_prg_bar`).

## 12. Desktop-Formulare auf `ap.html` (`@media (min-width: 640px)`)

In `data/style.css` schaltet `@media (min-width: 640px)` `.form_row` von `flex-direction: column` auf `flex-direction: row` um und setzt `.form_row label { width: 42%; }` sowie `.form_row input { width: 56%; }`.

### Auswirkung auf das Passwortfeld in `data/ap.html`
* Im Passwort-Block von `data/ap.html` liegen das `<label for="wifi_pass">`, das `<input id="wifi_pass">` und das innere `<label>` mit `<input type="checkbox" id="show_wifi_pass">` gemeinsam in derselben `.form_row`.
* Ab `640px` Breite stehen dadurch alle drei Kindelemente nebeneinander in einer Zeile, und die Selektoren `.form_row label` (`width: 42%`) sowie `.form_row input` (`width: 56%`) greifen auch auf das Checkbox-Label und die Checkbox selbst.

### Abhilfe in `data/style.css` (innerhalb von `@media (min-width: 640px)`)
```css
  #wifi_form .form_row {
    flex-wrap: wrap;
  }
  #wifi_form .form_row label:has(#show_wifi_pass) {
    width: 56%;
    margin-left: 44%;
  }
  #wifi_form #show_wifi_pass {
    width: auto;
  }
```
* **`flex-wrap: wrap`** lässt das Checkbox-Label in eine eigene Zeile umbrechen, während `label[for="wifi_pass"]` (`42%`) und `#wifi_pass` (`56%`) in der ersten Zeile stehen bleiben.
* **`margin-left: 44%`** und **`width: 56%`** richten „Passwort anzeigen“ linksbündig direkt unter `#wifi_pass` aus; **`width: auto`** auf `#show_wifi_pass` verhindert, dass die Checkbox auf `56%` gestreckt wird.

## 13. Looptime-Messung in `loop()`

### Ursache der Fehlmeldung `Looptime Stat: 1`
* In der ursprünglichen Implementierung wurde `millis() - loop_starttime` zweimal ausgewertet: einmal in der `if`-Bedingung und ein zweites Mal innerhalb von `snprintf()`.
* Da `loop_starttime` global deklariert war, konnte ein Sub-`loop()` oder Callback den Startwert zwischen Vergleich und Ausgabe verändern, sodass trotz ausgelöstem Alarm `1` ms protokolliert wurde.

### Aufbau mit Einzel- und Gesamtmessung
* **Lokale Zeitstempel**: Alle Startwerte (`totalStart`, `stepStart`) und Differenzen (`totalElapsed`, `elapsed`) sind lokal in `loop()` als `unsigned long` angelegt, werden genau einmal berechnet und mit `%lu` über `snprintf(mymsg, sizeof(mymsg), ...)` formatiert.
* **Einzelmessungen vor `yield()`**: Direkt vor jedem Sub-`loop()` wird `stepStart = millis()` gesetzt und unmittelbar danach `elapsed = millis() - stepStart` bestimmt, damit Hintergrund-Tasks während `yield()` die Modulzeit nicht verfälschen:
  * `rf24gw_loop()` → Vergleich gegen `rf24_alarmtime` → Log `Looptime RF24GW: <ms>`
  * `mqtt_loop(now)` → Vergleich gegen `mqtt_alarmtime` → Log `Looptime MQTT: <ms>`
  * `module1.loop(now)` bis `module6.loop(now)` → Vergleich gegen `module_alarmtime` → Log `Looptime MODULE1: <ms>` … `Looptime MODULE6: <ms>`
* **Gesamtmessung**: `const unsigned long totalStart = millis();` steht ganz am Anfang von `loop()`. Am Ende der Funktion wird `const unsigned long totalElapsed = millis() - totalStart;` gegen `loop_time_alarm` geprüft und bei Überschreitung als `Looptime Total: <ms>` mit `LOG_CRITICAL` protokolliert.
* **Diagnose-Nutzen**: Tritt ausschließlich `Looptime Total` ohne vorherige `RF24GW`-, `MQTT`- oder `MODULEx`-Meldung auf, entsteht die Verzögerung außerhalb der Sub-`loop()`s (z. B. in `wifiManager_loop(now)`, im stündlichen Status-Block oder während `yield()`).

## 14. `set_rf24gw_enable` & Bereinigung von `data/espnode.js`

### Steuerung des RF24-Schalters über WebSocket-JSON
* Sendet der ESP `{"set_rf24gw_enable": 0}` (mit doppelten Anführungszeichen für `JSON.parse()`), wertet `prozessJS()` den Zustand über `Number(val) !== 0 && val !== false && val !== "false"` aus.
* Der bisherige Einzeiler `val == 1 ? show("rf24gw_fs") : hide("rf24gw_fs");` wurde ersetzt, damit kein doppelter `case`-Zweig entsteht.
* Bei `enabled === false` blendet `case "set_rf24gw_enable":` das Element `#rf24gw_fs` per Klasse `hidden` aus, versteckt bei Bedarf zusätzlich eine außerhalb von `#rf24gw_fs` liegende `.check_row` der Checkbox `#rf24gw`, setzt `checkbox.checked = false` und schließt `#rf24gw_div` sowie `#rf24log_div`.
* Bei `{"set_rf24gw_enable": 1}` wird `hidden` wieder entfernt, sodass der Schalter erneut erscheint.

### Bereinigung & heutige Erweiterungen in `data/espnode.js`
* **Entfernte Altlasten**: Die alten `case`-Zweige `out1` bis `out4` sowie die ungenutzten globalen Variablen `temp`, `show_logs`, `mqtt_active` und `rf24gw_active` wurden gestrichen.
* **Schalter-Karten (`sw_*`)**: Jede Karte nutzt ein Dauer-Dropdown (`Dauerhaft`, `1 Stunde` bis `6 Stunden`), das im Zustand `ein` ausgeblendet wird, sowie die CSS-Klassen `.sw_prg_box` und `.sw_prg_bar` für den Timer-Fortschrittsbalken.
* **Textausgaben (`text_*`)**: `textRegistry`, `ensureTextRow()` und `handleNamedTexts()` rendern Textzeilen in `#texts_container` mit `white-space: pre-wrap` und blenden leere Zeilen (`val: ""`) sowie den Container automatisch aus.
* **Theme-abhängige LED-Matrix**: `case "matrix":` speichert das Bitmuster in `dataset.matrix` und färbt aktive/inaktive Punkte passend zu Dark-Mode (`#f8fafc` / `#334155`) und Light-Mode (`#0f172a` / `#cbd5e1`) ein; der Theme-Umschalter zeichnet die Matrix direkt neu.
* **Sichere Array-Erzeugung**: Listen (u. a. `slotMinutes` mit `0, 8, 15, 23, 30, 38, 45, 53` in `draw_sw_diagramm()`) werden über `Array.of(...)` angelegt, sodass beim Kopieren aus Markdown keine eckigen Klammern verloren gehen.
* **Slider im Design des Timer-Balkens**: `.sw_slider_wrap` und `.sw_slider` strecken den Regler auf `100 %` Breite und teilen Spur sowie Füllung über die CSS-Variablen `--sw-track-bg`, `--sw-fill-bg` und `--slider-pct` exakt wie `.sw_prg_box` / `.sw_prg_bar` (für Dark- und Light-Mode) ein.
* **Feste Tageszeitmarken im Diagramm**: `draw_sw_diagramm()` berechnet über `startMs = anchorMs - 191 * slotMs` (`slotMs = 7.5 * 60 * 1000`) die Positionen für `00:00`, `06:00`, `12:00` und `18:00` und richtet Gitterlinien sowie Beschriftungen daran aus.

# ESP32-C3 SuperMini – Anpassungen für ESPNode

Ziel-Direktive zur eindeutigen Erkennung (unabhängig vom gewählten Board-Eintrag, nach `<Arduino.h>` verfügbar):

```cpp
#if defined(CONFIG_IDF_TARGET_ESP32C3)
```

Alle C3-spezifischen Energiespar-, Funk- und LED-Anpassungen sind hinter dieser Direktive gekapselt, sodass `ESP8266` sowie andere `ESP32`-Familien (`ESP32`, `S2`, `S3`, `C6`) unverändert bleiben.

## 1. PlatformIO-Konfiguration (`platformio.ini`)

```ini
[env:esp32c3-4MB]
platform = https://github.com
framework = arduino
board = esp32-c3-devkitm-1
board_build.partitions = partitions_minimal_spiffs.csv
lib_ignore = ESP8266Audio, ESPAsyncTCP, RPAsyncTCP, AsyncTCP_RP2040W
build_flags =
    -I"\${platformio.packages_dir}/framework-arduinoespressif32/libraries/Network/src"
    -I"\${platformio.packages_dir}/framework-arduinoespressif32/libraries/FS/src/"
    -DCORE_DEBUG_LEVEL=1
    -DARDUINO_USB_MODE=1
    -DARDUINO_USB_CDC_ON_BOOT=1
lib_ldf_mode = chain+
monitor_speed = 115200
monitor_dtr = 0
monitor_rts = 0
```

* **USB-CDC:** `-DARDUINO_USB_MODE=1` und `-DARDUINO_USB_CDC_ON_BOOT=1` leiten `Serial` auf den nativen USB-Port um.
* **Serial Monitor:** `monitor_dtr = 0` und `monitor_rts = 0` verhindern, dass das Öffnen des Monitors den ESP32-C3 im Reset oder Download-Modus festhält. Im `setup()` bleibt nach `Serial.begin(115200)` eine kurze Startpause (`delay(2000)` bzw. begrenztes Warten auf `Serial`), bis der Host den USB-CDC-Port öffnet.

## 2. Pin-Belegung (ESP32-C3 SuperMini, 4 MB Flash)

Strapping-Pins (`GPIO2`, `GPIO8`, `GPIO9`) und UART0 (`GPIO20`, `GPIO21`) bleiben frei von externer Last.

| Pin | Funktion | Modul / Hinweis |
| --- | --- | --- |
| `GPIO0` | I²C `SDA` | Display / Sensor (`Wire.begin(0, 1)`) |
| `GPIO1` | I²C `SCL` | Display / Sensor (weg von Standard-Pins `GPIO8`/`GPIO9`) |
| `GPIO3` | Relais / Schalt-Ausgang | `10 kΩ`-Pull-down nach `GND` gegen Einschalt-Impuls |
| `GPIO4` | SPI `SCK` | NRF24L01+ (FSPI) |
| `GPIO5` | SPI `MISO` | NRF24L01+ (FSPI) |
| `GPIO6` | SPI `MOSI` | NRF24L01+ (FSPI) |
| `GPIO7` | SPI `CSN` | NRF24L01+ (active-low) |
| `GPIO10` | NRF24 `CE` | NRF24L01+ Sende-/Empfangs-Freigabe |
| `GPIO8` | Onboard-Status-LED | Blau, active-low (`LOW` = ein, `HIGH` = aus) |

## 3. Temperatur- und Speicheroptimierung (`applyC3CoolSettings`)

Durch CPU-Takt `80 MHz` (APB-Takt bleibt `80 MHz`, SPI/I²C/Timer-Timings bleiben unverändert), `WIFI_PS_MIN_MODEM`, `WIFI_POWER_8_5dBm` und dauerhafte BLE-Abschaltung sank die interne Chiptemperatur von ca. `65 °C` auf ca. `45 °C`.

Deklaration im gemeinsamen Header (ohne `static`, damit `src/main.cpp` beim Linken darauf zugreifen kann):

```cpp
#if defined(CONFIG_IDF_TARGET_ESP32C3)
void applyC3CoolSettings();
#endif
```

Implementierung:

```cpp
#if defined(CONFIG_IDF_TARGET_ESP32C3)
  #include <esp_wifi.h>
  #include <esp_bt.h>

void applyC3CoolSettings() {
  static bool btReleased = false;

  setCpuFrequencyMhz(80);
  if (WiFi.getMode() != WIFI_MODE_NULL) {
    WiFi.setSleep(true);
    esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
  }

  if (!btReleased) {
    esp_bt_controller_status_t st = esp_bt_controller_get_status();
    if (st == ESP_BT_CONTROLLER_STATUS_ENABLED) {
      esp_bt_controller_disable();
      st = esp_bt_controller_get_status();
    }
    if (st == ESP_BT_CONTROLLER_STATUS_INITED) {
      esp_bt_controller_deinit();
    }
    esp_bt_controller_mem_release(ESP_BT_MODE_BLE);
    btReleased = true;
  }
}
#endif
```

* Aufruf am Anfang von `setup()` (gekapselt in `#if defined(CONFIG_IDF_TARGET_ESP32C3)`) sowie in `do_wifi_con()` nach `WiFi.status() == WL_CONNECTED`.
* `esp_bt_controller_mem_release(ESP_BT_MODE_BLE)` gibt den BLE-Speicher bis zum nächsten Reset dauerhaft an den Heap frei.

## 4. AP-Modus (`startAPMode`)

* `WiFi.softAP(apSSID, nullptr, 1, 0, 4)` (fester Kanal `1`, sichtbar) wird **vor** `WiFi.softAPConfig(...)` mit `100 ms` Pause aufgerufen.
* Auf dem ESP32-C3 wird `WiFi.setTxPower(WIFI_POWER_8_5dBm)` direkt danach gesetzt, da die volle Standard-Sendeleistung auf SuperMini-Boards zu unsichtbaren APs führen kann.
* Im AP-Betrieb bleibt `WiFi.setSleep(false)` aktiv; `apSSID` wird im Log über `String(apSSID).c_str()` sicher ausgegeben.

## 5. STA-Verbindung (`do_wifi_con`)

* Vor dem Verbindungsaufbau werden `WiFi.persistent(false)`, `WiFi.scanDelete()`, `WiFi.softAPdisconnect(true)` und `WiFi.disconnect(false, false)` ausgeführt.
* Kanal und BSSID (`uint8_t bestBssid[6]`) des stärksten passenden Netzes werden **vor** `WiFi.scanDelete()` lokal kopiert, damit `WiFi.begin(...)` nicht auf freigegebenen Scan-Speicher zugreift.
* Auf dem ESP32-C3 wird `WiFi.setTxPower(WIFI_POWER_8_5dBm)` vor dem Scan und nach `WiFi.begin(...)` gesetzt; nach erfolgreichem Connect aktiviert `applyC3CoolSettings()` wieder `WIFI_PS_MIN_MODEM`.

## 6. PWM-Steuerung und Onboard-LED (`analogWrite`)

* Auf aktuellen `ESP32`- und `ESP8266`-Cores (ab 3.0) arbeitet `analogWrite(pin, value)` mit 8 Bit (`0–255`); `255` schaltet auf volle `HIGH`-Ausgabe (bei Active-Low-LEDs wie `GPIO8` auf dem C3 SuperMini entspricht `255` = aus, `0` = voll hell).
* Normale Logik (`slider_var` `0–100` → PWM `0–255`):

```cpp
analogWrite(pin, constrain(slider_var, 0, 100) * 255 / 100);
```

* Invertierte / Active-Low-Logik (`slider_var` `100` → PWM `0`, `0` → PWM `255`):

```cpp
analogWrite(pin, (100 - constrain(slider_var, 0, 100)) * 255 / 100);
```
## 7. Diagramm-Zeitachse (`draw_sw_diagramm` in `espnode.js`)

Die X-Achse des 24-Stunden-Diagramms (`192` Slots à `7,5` Minuten) setzt feste Stundenmarken auf `00:00`, `06:00`, `12:00` und `18:00` Uhr, statt relativ zur aktuellen Uhrzeit zu beschriften.

```javascript
const lastMark = new Date(anchorMs);
lastMark.setHours(Math.floor(lastMark.getHours() / 6) * 6, 0, 0, 0);

const ticks = new Array();
for (let t = lastMark.getTime(); t >= windowStartMs; t -= 6 * 3600 * 1000) {
  const slotIdx = (anchorMs - t) / slotMs;
  const x = x_off + (191 - slotIdx);
  const h = String(new Date(t).getHours()).padStart(2, "0");
  ticks.push({ x, label: `${h}:00` });
}
ticks.reverse();
```

* **Ankerpunkt (`lastMark`):** `Math.floor(lastMark.getHours() / 6) * 6` rundet die Stunde von `anchorMs` auf das nächste Vielfache von `6` (`0`, `6`, `12` oder `18`) ab und setzt Minuten, Sekunden sowie Millisekunden auf `0`.
* **Rückwärtsschleife:** Von `lastMark` läuft `t` in 6-Stunden-Schritten (`6 * 3600 * 1000` ms) rückwärts bis `windowStartMs` und rechnet jeden Zeitstempel über `slotIdx = (anchorMs - t) / slotMs` auf seine X-Position `x_off + (191 - slotIdx)` um.
* **Formatierung & Reihenfolge:** `String(new Date(t).getHours()).padStart(2, "0")` erzeugt zweistellige Labels (`00:00`, `06:00`, `12:00`, `18:00`); `ticks.reverse()` sortiert die Marken anschließend von links nach rechts.






## Anhang: Gesamtübersicht der WebSocket-Schlüssel (Abschnitte 2 bis 6)

### Richtung ESP → Browser (`onMessage` / `prozessJS`)

| Schlüssel | Typ / Format | Funktion |
| --- | --- | --- |
| `sens_<id>` | Objekt | Sensorzeile in `#sensors_container` anlegen oder aktualisieren |
| `sw_<id>` | Objekt | Schalterkarte in `#switches_container` anlegen oder aktualisieren |
| `dia_set` | Zahl oder String | Höhe von `#myCanvas` setzen (mind. `40` px) und neu zeichnen |
| `matrix_x` | Zahl | Spaltenanzahl der LED-Matrix setzen (Standard `8`) |
| `matrix_y` | Zahl | Zeilenanzahl der LED-Matrix setzen (Standard `8`) |
| `show_matrix` | Zahl | Matrix-Raster einmalig in `#display` erzeugen und `#ledmatrix` zeigen |
| `matrix` | Bitstring (`0`/`1`) | Matrix-Punkte einfärben und in `display.dataset.matrix` merken |
| `text_<id>` | Objekt | Textzeile in `#texts_container` anlegen oder aktualisieren |
| `wifi_network` | String | Einzelne Scan-Statusmeldung (bei `"Scan not finished"` fragt der Browser nach `1000 ms` erneut `wifishow` ab) |
| `wifi_networks` | Array (Strings) | Sortierte Liste der stärksten WLANs in `#wifinw2` ausgeben (ersetzt vorherige Einträge) |
| `{"wifiscan": "1"}` | Asynchronen WLAN-Scan auf dem ESP starten |
| `{"wifishow": "1"}` | Scan-Ergebnis über `prozess_wifishow()` abrufen |

#### Felder innerhalb von `sens_<id>`
* `name` *(optional)*: Eindeutiger Schlüssel in `sensorRegistry` (Standard: Teil nach `sens_`).
* `label`: Anzeigename in `.sensor_label`.
* `unit`: Einheit, die hinter `val` angezeigt wird.
* `val`: Aktueller Messwert (bleiben `label` und `unit` weg, gelten die gespeicherten Werte weiter).

#### Felder innerhalb von `sw_<id>`
* `name` *(optional)*: Schlüssel in `switchRegistry` und Kommandoname (Standard: Teil nach `sw_`).
* `label`: Beschriftung auf dem Button (`"<label>: ein"` / `"aus"`) und im Diagramm.
* `val`: Schaltzustand (`0` = aus, ungleich `0` = `1` = ein).
* `timer`: Restlaufzeit in Minuten (sichtbar bei `timer > 0` und `val === 1`).
* `progress`: Fortschrittsbalken von `0` bis `100` Prozent.
* `slider` *(optional)*: Objekt mit `name`, `label`, `min` (`0`), `max` (`100`) und `val` (`0`).
* `dia` *(optional)*: Bitstring aus `'0'` und `'1'` (max. `192` Slots à `7,5` min = `24` h, Index `0` rechts).

#### Felder innerhalb von `text_<id>`
* `name` *(optional)*: Eindeutiger Schlüssel in `textRegistry` (Standard: Teil nach `text_`).
* `label` *(optional)*: Beschriftung in `.sensor_label` (bei leerem String ausgeblendet).
* `val`: Beliebiger Textinhalt, sicher über `textContent` gesetzt.

### Richtung Browser → ESP (`do_cmd`)

| JSON-Nachricht | Auslöser |
| --- | --- |
| `{"<name>": "0"}` | Schalter ausschalten |
| `{"<name>": "1"}` | Schalter dauerhaft einschalten (`Dauerhaft`) |
| `{"<name>": "1h"}` … `{"<name>": "6h"}` | Schalter mit Laufzeit einschalten (`1` bis `6 Stunden`) |
| `{"<slider.name>": "<wert>"}` | Slider-Wert beim Loslassen (`change`-Event) senden |


#include <Arduino.h>
#include <ESPAsyncWebServer.h>

extern AsyncWebSocket ws;

// 1) Initial-Paket (z. B. beim WS_EVT_CONNECT an den neuen Client)
void sendInitialDashboard(AsyncWebSocketClient* client,
                          float tempC,
                          bool pumpOn,
                          uint16_t remMin,
                          uint8_t progressPct,
                          uint8_t sliderVal,
                          const char* diaBits) {
  char buf[768];
  int len = snprintf(
      buf, sizeof(buf),
      "{"
        "\"dia_set\":140,"
        "\"sens_temp_wohnzimmer\":{"
          "\"name\":\"temp_wohnzimmer\","
          "\"label\":\"Wohnzimmer\","
          "\"unit\":\"°C\","
          "\"val\":%.1f"
        "},"
        "\"sw_pumpe_garten\":{"
          "\"name\":\"pumpe_garten\","
          "\"label\":\"Gartenpumpe\","
          "\"val\":%d,"
          "\"timer\":%u,"
          "\"progress\":%u,"
          "\"slider\":{"
            "\"name\":\"pumpe_leistung\","
            "\"label\":\"Leistung\","
            "\"min\":0,"
            "\"max\":100,"
            "\"val\":%u"
          "},"
          "\"dia\":\"%s\""
        "}"
      "}",
      tempC,
      pumpOn ? 1 : 0,
      remMin,
      progressPct,
      sliderVal,
      diaBits ? diaBits : "");

  if (len > 0 && static_cast<size_t>(len) < sizeof(buf)) {
    if (client) {
      client->text(buf, len);
    } else {
      ws.textAll(buf, len);
    }
  }
}

// 2) Laufendes Teil-Update (label, unit, slider und dia bleiben im Browser erhalten)
void sendDashboardUpdate(float tempC,
                         bool pumpOn,
                         uint16_t remMin,
                         uint8_t progressPct) {
  char buf[256];
  int len = snprintf(
      buf, sizeof(buf),
      "{"
        "\"sens_temp_wohnzimmer\":{\"val\":%.1f},"
        "\"sw_pumpe_garten\":{\"val\":%d,\"timer\":%u,\"progress\":%u}"
      "}",
      tempC,
      pumpOn ? 1 : 0,
      remMin,
      progressPct);

  if (len > 0 && static_cast<size_t>(len) < sizeof(buf)) {
    ws.textAll(buf, len);
  }
}


Worauf du achten solltest

• Puffergröße bei diaBits: Bei voller 24-Stunden-Auflösung (192 Zeichen) belegt "dia":"..." rund 202 Bytes – mit buf[768] bleibt genug Reserve für weitere Sensoren oder Schalter.
• Sonderzeichen in Strings: Kommen label oder name aus einer Web-Konfiguration statt aus festen Literalen, dürfen darin keine unescaped " oder \ stehen, sonst bricht JSON.parse() in onMessage() ab.
• Reihenfolge: dia_set ruft im Browser sofort draw_sw_diagramm() auf; im selben Paket werden die sw_*-Einträge aber erst nach der Schleife per handleNamedSwitches() verarbeitet – enthält mindestens ein sw_* ein dia-Feld, zeichnet handleNamedSwitches() das Diagramm danach automatisch mit der neuen Höhe neu.
