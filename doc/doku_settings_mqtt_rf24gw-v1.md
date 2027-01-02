# Einstellungen (`mqtt` und `rf24gw`) in der ESPNode-Weboberfläche (Komplett-Dokumentation)

Diese Anleitung dokumentiert den Aufbau, das gemeinsame `savedSettings`-Objekt, die Änderungsprüfung in `store()`, das WebSocket-Protokoll sowie `ArduinoJson`-v7-Beispiele für die **MQTT-**, **RF24-Gateway-** und **Log-Einstellungen**.

## 1. Architektur-Überblick

Die Einstellungsseite speichert den zuletzt vom ESP gemeldeten Stand in einem einzigen `const`-Objekt (`savedSettings`). Beim Klick auf **Speichern** vergleicht `store()` jedes Formularfeld mit `savedSettings` und überträgt ausschließlich geänderte Felder über `do_cmd(...)` an den ESP.

1. **ESP-Firmware (C++)** sendet beim Öffnen der Einstellungsseite oder beim Verbindungsaufbau alle aktuellen Parameter als JSON.
2. **JavaScript (`web_src/espnode.js`)** trägt die Werte in die Formularfelder ein und spiegelt sie in `savedSettings`.
3. **Änderungsvergleich (`store()`)** verhindert unnötigen WebSocket-Verkehr und schützt vor versehentlichem Überschreiben unveränderter Felder.

## 2. Zentrales `savedSettings`-Objekt (`web_src/espnode.js`)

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

Die Port- und Nummernfelder (`rf24hubport`, `rf24gwport`, `rf24gwno`) starten bewusst als leerer String `""`, weil `el.value` aus HTML-`<input>`-Elementen immer ein String ist und der Vergleich mit `===` typgenau arbeitet.

## 3. WebSocket-Protokoll (ESP -> Browser und Rückkanal)

| Key | Typ | Bereich | Bedeutung |
| --- | --- | --- | --- |
| `mqtt_active` | `0` / `1` oder `bool` | MQTT | Aktiviert oder deaktiviert die MQTT-Verbindung |
| `mqttserver` | String | MQTT | Hostname oder IP-Adresse des MQTT-Brokers |
| `mqttclient` | String | MQTT | Eindeutige MQTT-Client-ID des ESP |
| `mqtttopicp2` | String | MQTT | Zweiter Topic-Präfix-Abschnitt |
| `rf24gw_active` | `0` / `1` oder `bool` | RF24-GW | Aktiviert oder deaktiviert das RF24-Gateway |
| `rf24hubname` | String | RF24-GW | Hostname oder IP des RF24-Hubs |
| `rf24hubport` | String / Zahl | RF24-GW | Zielport am RF24-Hub (`1`–`65535`) |
| `rf24gwport` | String / Zahl | RF24-GW | Lokaler Gateway-Port (`1`–`65535`) |
| `rf24gwno` | String / Zahl | RF24-GW | Gateway-Knotennummer |
| `log_module` | `0` / `1` oder `bool` | Logging | Modul-Meldungen aktivieren |
| `log_rf24` | `0` / `1` oder `bool` | Logging | RF24-Meldungen aktivieren |
| `log_mqtt` | `0` / `1` oder `bool` | Logging | MQTT-Meldungen aktivieren |
| `log_web` | `0` / `1` oder `bool` | Logging | WebServer-/WebSocket-Meldungen aktivieren |
| `log_system` | `0` / `1` oder `bool` | Logging | System-Meldungen aktivieren |
| `log_critical` | `0` / `1` oder `bool` | Logging | Kritische Fehler aktivieren |

## 4. Differenz-Speicherung in `store()` (`web_src/espnode.js`)

```js
function checkPort(val) {
  if (val === "") return true;
  const n = Number(val);
  return Number.isInteger(n) && n >= 1 && n <= 65535;
}

function syncTextSetting(key) {
  const el = document.getElementById(key);
  if (!el) return;
  const nextVal = el.value.trim();
  if (nextVal !== savedSettings[key]) {
    savedSettings[key] = nextVal;
    do_cmd(key, nextVal);
  }
}

function syncBoolSetting(key) {
  const el = document.getElementById(key);
  if (!el) return;
  const nextVal = Boolean(el.checked);
  if (nextVal !== savedSettings[key]) {
    savedSettings[key] = nextVal;
    do_cmd(key, nextVal ? "1" : "0");
  }
}

function store() {
  ["rf24hubport", "rf24gwport"].forEach((portKey) => {
    const el = document.getElementById(portKey);
    if (el && !checkPort(el.value.trim())) {
      el.focus();
      return;
    }
    syncTextSetting(portKey);
  });

  ["mqttserver", "mqttclient", "mqtttopicp2", "rf24hubname", "rf24gwno"].forEach(syncTextSetting);
  [
    "mqtt_active",
    "rf24gw_active",
    "log_module",
    "log_rf24",
    "log_mqtt",
    "log_web",
    "log_system",
    "log_critical"
  ].forEach(syncBoolSetting);
}
```

## 5. ESP-Versand und Übernahme mit `ArduinoJson` v7

```cpp
#include <ArduinoJson.h>

struct NodeSettings {
  bool mqttActive = true;
  String mqttServer = "192.168.178.10";
  String mqttClient = "espnode_flur";
  String mqttTopicP2 = "flur";
  bool rf24gwActive = false;
  String rf24HubName = "";
  String rf24HubPort = "7001";
  String rf24GwPort = "7002";
  String rf24GwNo = "1";
  bool logModule = true;
  bool logRf24 = false;
  bool logMqtt = true;
  bool logWeb = false;
  bool logSystem = true;
  bool logCritical = true;
};

void sendSettings(AsyncWebSocket& ws, const NodeSettings& cfg, uint32_t clientId) {
  JsonDocument doc;
  doc["mqtt_active"] = cfg.mqttActive ? 1 : 0;
  doc["mqttserver"] = cfg.mqttServer;
  doc["mqttclient"] = cfg.mqttClient;
  doc["mqtttopicp2"] = cfg.mqttTopicP2;
  doc["rf24gw_active"] = cfg.rf24gwActive ? 1 : 0;
  doc["rf24hubname"] = cfg.rf24HubName;
  doc["rf24hubport"] = cfg.rf24HubPort;
  doc["rf24gwport"] = cfg.rf24GwPort;
  doc["rf24gwno"] = cfg.rf24GwNo;
  doc["log_module"] = cfg.logModule ? 1 : 0;
  doc["log_rf24"] = cfg.logRf24 ? 1 : 0;
  doc["log_mqtt"] = cfg.logMqtt ? 1 : 0;
  doc["log_web"] = cfg.logWeb ? 1 : 0;
  doc["log_system"] = cfg.logSystem ? 1 : 0;
  doc["log_critical"] = cfg.logCritical ? 1 : 0;

  String out;
  serializeJson(doc, out);
  ws.text(clientId, out);
}
```

## 6. Test-JSON-Sammlung für die Browser-Konsole

```js
const sim = (obj) => onMessage({ data: JSON.stringify(obj) });
window.do_cmd = (cmd, attr) => console.log("TX ->", JSON.stringify({ [cmd]: String(attr) }));

sim({
  mqtt_active: 1,
  mqttserver: "192.168.178.10",
  mqttclient: "espnode_flur",
  mqtttopicp2: "flur",
  rf24gw_active: 1,
  rf24hubname: "192.168.178.20",
  rf24hubport: "7001",
  rf24gwport: "7002",
  rf24gwno: "1",
  log_system: 1,
  log_critical: 1
});
```

## 7. Checkliste

1. Alle alten `*_old`-Einzelvariablen durch `savedSettings.<key>` ersetzen.
2. IDs der HTML-Eingabefelder identisch zu den JSON-Keys benennen.
3. Port-Felder vor dem Versand mit `checkPort(...)` prüfen.
4. Auf dem ESP geänderte Werte dauerhaft speichern (`Preferences` auf ESP32 bzw. `LittleFS` auf ESP8266) und bei Bedarf neu verbinden.
