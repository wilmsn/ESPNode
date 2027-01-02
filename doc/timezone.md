# ESPNode – Dynamische Zeitzone (`tz_info`) über Webinterface & Kommando

Stand: 02.01.2027

## 1. Überblick & Datenfluss

Die Zeit wird intern weiterhin in UTC geführt (NTP und optional DS3231). Die lokale Darstellung erfolgt über die POSIX-Zeitzone in der Laufzeit-Variablen `tz_info`, die beim Erststart und bei abweichender `MAGICNO` aus dem Makro `TZ_INFO` vorbelegt wird.

- **Laden (ESP → Browser):** `handleWebSocketInit()` sendet `"set_tz_info":"<POSIX-String>"` → `onMessage()` → `prozessJS("set_tz_info", val)` aktualisiert `savedSettings.tz_info` und `<select id="tz_info">`.
- **Speichern (Browser → ESP):** Klick auf Speichern ruft `store()` auf → sendet `{"tz_info":"<POSIX-String>"}` per WebSocket → `handleWebSocketMessage()` → `dispatchWsCmd()` → `prozess_cmd()`.
- **Übernahme auf dem ESP:** `prozess_cmd()` speichert `"tz_info"` im Namespace `"settings"` und schaltet die Zeitzone sofort per `setenv("TZ", tz_info.c_str(), 1); tzset();` sowie `localtime_r(&now, &timeinfo);` ohne Neustart um. Durch die Behandlung in `prozess_cmd()` funktionieren WebSocket und serielle Konsole identisch.

## 2. Firmware-Änderungen

### `common.h` und `wifimanager.cpp` (Variable)

```cpp
// common.h
extern String tz_info;

// wifimanager.cpp (bei wifi_ssid / wifi_pass)
String tz_info = TZ_INFO;
```

### Preferences (`prefs_init`, `load_prefs`, `store_prefs`)

```cpp
// In prefs_init() vor preferences.begin("settings", false)
tz_info = TZ_INFO;

// In load_prefs()
tz_info = preferences.getString("tz_info", TZ_INFO);

// In store_prefs()
preferences.putString("tz_info", tz_info);
```

### Laufzeit-Zeitzone & WebSocket-Init (`wifimanager.cpp`)

```cpp
// In wifiManager_init() unter #if WIFI_OPTIONAL_RTC_CLOCK
setenv("TZ", tz_info.c_str(), 1);
tzset();

// In getNTPTime()
#ifdef ESP32
  configTzTime(tz_info.c_str(), ntp_server);
#else
  configTime(tz_info.c_str(), ntp_server);
#endif

// In handleWebSocketInit()
myjson = String("{\"titel1\":\"") + String(HOSTNAME) + String("\"") +
         String(",\"wifi_ssid\":\"") + wifi_ssid + String("\"") +
         String(",\"wifi_pass\":\"") + wifi_pass + String("\"") +
         String(",\"set_tz_info\":\"") + tz_info + String("\"");
```

### Kommando-Verarbeitung (`prozess_cmd`)

`dispatchWsCmd()` bleibt unverändert.

```cpp
  if ( cmd == "tz_info" || cmd == "set_tz_info" ) {
    String newTz = value;
    newTz.trim();
    if ( newTz.length() > 0 && newTz.length() < 64 && tz_info != newTz ) {
      tz_info = newTz;
      preferences.begin("settings", false);
      preferences.putString("tz_info", tz_info);
      preferences.end();
      setenv("TZ", tz_info.c_str(), 1);
      tzset();
      time(&now);
      localtime_r(&now, &timeinfo);
    }
    cmd_valid = true;
    cmd_no++;
  }
```

## 3. Webinterface (`index.html` & `web_src/espnode.js`)

### `index.html` (in `#page_settings` unter `#wifi`)

```html
    <fieldset id="tz_fs" class="card">
      <legend>Zeitzone</legend>
      <div class="form_row">
        <label for="tz_info">Zeitzone (POSIX)</label>
        <select name="tz_info" id="tz_info">
          <option value="WIB-7">Thailand / Indochina (UTC+7)</option>
          <option value="CET-1CEST,M3.5.0,M10.5.0/3">Deutschland (MEZ/MESZ)</option>
          <option value="UTC0">UTC</option>
        </select>
      </div>
    </fieldset>
```
#### Erweiterung von zusätzlichen Zeitzonen:
Weitere Auswahlmöglichkeiten werden direkt in `index.html` innerhalb von `<select name="tz_info" id="tz_info">` als zusätzliche `<option>`-Zeilen eingetragen. Jede neue `<option>` erscheint automatisch im Pulldown und wird von `espnode.js` ohne weitere Code-Änderung übernommen.

- **`value` vs. Anzeigetext:** In `prozess_cmd()` landet exakt der Inhalt von `value="..."` (gültiger POSIX-String, östlich von UTC mit Minuszeichen, z. B. `WIB-7` für `UTC+7`). Der Text zwischen `<option ...>` und `</option>` dient nur der Anzeige.
- **Vorauswahl beim Laden:** Maßgeblich ist nicht die Reihenfolge im HTML, sondern der Wert, den der ESP in `handleWebSocketInit()` als `set_tz_info` sendet (aus `Preferences` oder beim Erststart bzw. `MAGICNO`-Reset aus `TZ_INFO` in `config.h` / `Node_settings.h`). Steht dort ein String, der in `<select>` fehlt, hängt `prozessJS()` ihn automatisch als `Benutzerdefiniert (<Wert>)` an.
- **Deployment nach Listenänderungen:** Da `index.html` im Dateisystem liegt, müssen Änderungen an der Liste per `Upload Filesystem Image` (bzw. neu erzeugter `.gz`-Datei bei komprimierter Auslieferung) ins LittleFS übertragen werden.

### `web_src/espnode.js`

1. In `savedSettings`: `tz_info: ""` ergänzen.
2. In `prozessJS(key, val)`:

```js
    case "set_tz_info": {
      const tzVal = String(val ?? "");
      savedSettings.tz_info = tzVal;
      const tzEl = \$("tz_info");
      if (tzEl && tzVal !== "") {
        const hasOption = Array.from(tzEl.options).some((opt) => opt.value === tzVal);
        if (!hasOption) {
          const customOpt = document.createElement("option");
          customOpt.value = tzVal;
          customOpt.textContent = `Benutzerdefiniert (${tzVal})`;
          tzEl.appendChild(customOpt);
        }
        tzEl.value = tzVal;
      }
      break;
    }
```

3. In `store()` vor `if (Object.keys(payload).length === 0)`:

```js
  const tzVal = \$("tz_info")?.value;
  if (tzVal !== undefined && tzVal !== "" && savedSettings.tz_info !== tzVal) {
    payload.tz_info = String(tzVal);
    savedSettings.tz_info = tzVal;
  }
```

## 4. Betriebshinweise

- **POSIX-Vorzeichen:** Östlich von UTC ist negativ (`WIB-7` entspricht `UTC+7`).
- **Abweichende Strings:** Steht in den Preferences oder in `TZ_INFO` ein anderer POSIX-String als in den festen `<option>`-Einträgen, legt `prozessJS()` automatisch eine Option `Benutzerdefiniert (<Wert>)` an.
- **Deployment:** Nach Änderungen an `index.html` oder `espnode.js` das LittleFS-Image neu hochladen (`Upload Filesystem Image`).
