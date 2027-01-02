# Systeminfo inklusive WLAN-Scan in der ESPNode-Weboberfläche (Komplett-Dokumentation)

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
