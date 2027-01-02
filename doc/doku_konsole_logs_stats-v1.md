# Konsole, Logs und Statistiken in der ESPNode-Weboberfläche (Komplett-Dokumentation)

Diese Anleitung dokumentiert den Aufbau, das WebSocket-Protokoll, die HTML-Struktur, die `ArduinoJson`-v7-Anbindung auf dem ESP sowie Konsolen-Testdaten für den Bereich **Konsole, Logs und Statistiken** in `espnode.js`.

## 1. Architektur-Überblick

Der Diagnosebereich bündelt drei Aufgaben in einer gemeinsamen Ansicht (`#page_console`), die über den Tab-Wechsel (`tab_active`) eingeblendet wird:

1. **Laufzeit-Logs (`logs`)** sammeln Ereignismeldungen vom ESP im Browser und erlauben das Filtern nach Log-Kategorien (`module`, `rf24`, `mqtt`, `web`, `system`, `critical`) sowie das Leeren der Anzeige.
2. **Statistiken (`stats`)** nehmen zyklische Zähler und Laufzeitwerte (z. B. WebSocket-Nachrichten, Heap, RF24-/MQTT-Pakete) entgegen und stellen sie tabellarisch dar.
3. **Befehlskonsole** schickt direkte Text- oder Key-Value-Befehle über `do_cmd(...)` an den WebSocket-Endpunkt `/ws` und protokolliert die Antwort im Log-Fenster.

## 2. WebSocket-Protokoll (ESP -> Browser)

| JSON-Key | Beispielwert | Bedeutung |
| --- | --- | --- |
| `log` | `"[SYS] Boot OK"` | Hängt eine einzelne Log-Zeile an das Array `logs` an und aktualisiert die Konsolenausgabe |
| `log_level` | `"critical"` | Optionale Kategorie für Filterung (`module`, `rf24`, `mqtt`, `web`, `system`, `critical`) |
| `stat` | `"heap:142800"` | Aktualisiert oder ergänzt einen Eintrag im Array `stats` (`name:wert`) |
| `stats_clear` | `1` | Leert die gespeicherten Statistik-Zeilen vor einem Neuaufbau |
| `console_clear` | `1` | Leert die angezeigte Log-Liste im Browser |

Tipp für knappen RAM auf ESP8266/ESP32: Sende Log-Zeilen ereignisgesteuert einzeln statt großer Mehrzeilen-Strings, und übertrage Statistikwerte nur dann, wenn der Konsole-Tab aktiv ist oder sich ein Zähler geändert hat.

## 3. Benötigte HTML-Struktur (`web_src/index.html`)

```html
<section id="page_console" class="card hidden">
  <div class="console_toolbar">
    <button type="button" class="button" onclick="do_cmd('console_refresh', '1')">Aktualisieren</button>
    <button type="button" class="button" onclick="clearConsoleLogs()">Leeren</button>
  </div>

  <div class="console_input_row">
    <input id="console_cmd" type="text" placeholder="Befehl, z. B. status">
    <button type="button" class="button" onclick="sendConsoleCmd()">Senden</button>
  </div>

  <pre id="console_logs" class="console_box"></pre>
  <table id="console_stats" class="stats_table"></table>
</section>
```

## 4. Globale Variablen und Hilfsfunktionen (`web_src/espnode.js`)

Verwende `const` für die Sammlungen und begrenze die maximale Zeilenzahl (`MAX_LOG_LINES`), damit der Browser bei dauerhaft geöffnetem Tab nicht unbegrenzt Speicher belegt:

```js
const MAX_LOG_LINES = 200;
const logs = [];
const stats = [];

function appendLogLine(line) {
  logs.push(String(line));
  if (logs.length > MAX_LOG_LINES) {
    logs.shift();
  }
  const el = document.getElementById("console_logs");
  if (el) {
    el.textContent = logs.join("\n");
    el.scrollTop = el.scrollHeight;
  }
}

function clearConsoleLogs() {
  logs.length = 0;
  const el = document.getElementById("console_logs");
  if (el) {
    el.textContent = "";
  }
}

function sendConsoleCmd() {
  const input = document.getElementById("console_cmd");
  if (!input) return;
  const raw = input.value.trim();
  if (!raw) return;
  do_cmd("cmd", raw);
  input.value = "";
}
```

## 5. Rückkanal-Befehle (Browser -> ESP)

| JSON-Befehl vom Browser | Auslöser in der UI | Erwartete Aktion auf dem ESP |
| --- | --- | --- |
| `{"cmd":"<text>"}` | Absenden über `#console_cmd` | Konsolenbefehl ausführen und Ergebnis über `log` zurückmelden |
| `{"console_refresh":"1"}` | Klick auf `Aktualisieren` | Aktuelle Statistik-Werte über `stat` senden |

## 6. ESP-Versand mit `ArduinoJson` v7

```cpp
#include <ArduinoJson.h>

void sendConsoleLog(AsyncWebSocket& ws, const char* level, const String& msg) {
  JsonDocument doc;
  doc["log_level"] = level;
  doc["log"] = msg;

  String out;
  serializeJson(doc, out);
  ws.textAll(out);
}

void sendConsoleStat(AsyncWebSocket& ws, const char* name, const String& value, uint32_t clientId = 0) {
  JsonDocument doc;
  doc["stat"] = String(name) + ":" + value;

  String out;
  serializeJson(doc, out);
  if (clientId != 0) {
    ws.text(clientId, out);
  } else {
    ws.textAll(out);
  }
}
```

## 7. Test-JSON-Sammlung für die Browser-Konsole

```js
const sim = (obj) => onMessage({ data: JSON.stringify(obj) });
window.do_cmd = (cmd, attr) => console.log("TX ->", JSON.stringify({ [cmd]: String(attr) }));

sim({ log_level: "system", log: "[SYS] WebSocket verbunden" });
sim({ log_level: "mqtt", log: "[MQTT] Broker bereit" });
sim({ stat: "free_heap:148320" });
sim({ stat: "ws_clients:1" });
```

## 8. Checkliste

1. `logs` und `stats` als `const`-Arrays anlegen und `logs` über `MAX_LOG_LINES` deckeln.
2. Log-Ausgaben immer über `textContent` statt `innerHTML` rendern, damit spitze Klammern in Debug-Meldungen kein HTML einschleusen.
3. Statistik-Updates nur bei Änderung oder auf Abruf (`console_refresh`) senden.
4. Vor dem Flashen mit den Konsolen-Snippets testen und danach `buildfs` / `uploadfs` ausführen.
