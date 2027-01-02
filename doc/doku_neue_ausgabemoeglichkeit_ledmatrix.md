# Neue Ausgabemöglichkeit in der ESPNode-Weboberfläche einrichten (Beispiel: LED-Matrix)

Diese Anleitung beschreibt Schritt für Schritt, welche Dateien und Code-Stellen angepasst werden müssen, wenn eine komplett neue Ausgabekomponente in die Weboberfläche integriert wird. Als konkretes Beispiel dient die **LED-Matrix** unter der Annahme, dass rund um die Matrix noch nichts im Projekt vorhanden ist.

## Architektur-Überblick

Die Weboberfläche von ESPNode trennt Quelldateien (`web_src/`) und fertig gepackte Dateisystem-Dateien (`data/`):

1. **ESP-Firmware (C++)** sendet JSON-Nachrichten über den WebSocket-Endpunkt `/ws`.
2. **HTML (`web_src/index.html`)** stellt einen Container bereit, der initial über die CSS-Klasse `hidden` ausgeblendet bleibt.
3. **CSS (`web_src/style.css`)** definiert das Layout der neuen Ausgabe (z. B. Zeilen und einzelne Matrix-Punkte).
4. **JavaScript (`web_src/espnode.js`)** hält den Zustand in globalen Variablen, verarbeitet eingehende WebSocket-Keys in `prozessJS(key, val)` und blendet den Container mit `show(...)` / `hide(...)` ein oder aus.
5. **Build-Pipeline (`scripts/prepare_web.py`)** minifiziert und komprimiert die Dateien beim `buildfs`-Lauf nach `data/`.

## Schritt 1: WebSocket-Protokoll festlegen

Lege vor dem Programmieren eindeutige JSON-Keys fest, die der ESP an den Browser sendet. Für die LED-Matrix werden drei Keys in genau dieser Reihenfolge genutzt:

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

## Checkliste für weitere neue Ausgabemöglichkeiten

1. Eindeutige JSON-Keys für Konfiguration, Aktivierung und Nutzdaten festlegen.
2. Container mit `class="hidden"` in `web_src/index.html` anlegen.
3. Passende Layout-Klassen in `web_src/style.css` ergänzen.
4. Globale Zustandsvariablen mit `const` oder `let` und klaren Startwerten in `web_src/espnode.js` definieren.
5. `case`-Zweige in `prozessJS(key, val)` ergänzen (oder für Listen von Objekten analog zu `sw_`/`sens_` ein Präfix in `onMessage` abfangen) und Sichtbarkeit über `show(...)`/`hide(...)` steuern.
6. JSON-Ausgabe auf dem ESP senden und Dateisystem über `buildfs` / `uploadfs` aktualisieren.
