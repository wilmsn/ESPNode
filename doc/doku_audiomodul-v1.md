# Audiomodul in der ESPNode-Weboberfläche (Komplett-Dokumentation)

Diese Anleitung dokumentiert den vollständigen Aufbau, das WebSocket-Protokoll und die Erweiterung des **Audiomoduls** in `espnode.js`. Sie deckt alle drei Betriebsarten (**Webradio**, **Media-Player** für Alben/Titel und **Sprachausgabe**), Klangregelung (`vol`, `tre`, `bas`), Statusmeldungen (`audiomsg1` bis `audiomsg4`), den Versand mit **`ArduinoJson` v7** auf dem ESP, den **Rückkanal** über `do_cmd` sowie eine **Test-JSON-Sammlung** für die Browser-Konsole ab.

## 1. Architektur-Überblick

Das Audiomodul arbeitet über flache WebSocket-Keys in `prozessJS(key, val)` sowie zwei Präfix-Keys, die bereits in `onMessage(event)` normalisiert werden:

1. **ESP-Firmware (C++)** sendet beim Verbindungsaufbau die Freischalt-Flags (`audio_show`, `audio_*_show`), aktuelle Pegel und danach laufend Sender-, Album- oder Statusmeldungen über `/ws`.
2. **HTML (`web_src/index.html`)** hält den Hauptcontainer `#audio_div`, die Betriebsarten-Auswahl `#audio_sel`, Klang- und Einstellungsbereiche sowie vier Meldungszeilen (`#audiomsg1div` bis `#audiomsg4div`) – alle initial mit `class="hidden"`.
3. **JavaScript (`web_src/espnode.js`)** zählt über `let audio_apps = 0;` mit, wie viele Audio-Betriebsarten aktiv sind, blendet `#audio_sel` ab `audio_apps > 1` ein und schaltet Bereiche per `show(...)`, `hide(...)` und `setButtonState(...)`.
4. **Rückkanal (`do_cmd`)** sendet Benutzeraktionen als JSON-Objekt `{ "<befehl>": "<wert>" }` zurück an `/ws`.

Besonderheit in `onMessage(event)`: Eingehende Keys mit dem Präfix `audio_radio_add_stn` (z. B. `audio_radio_add_stn0`, `audio_radio_add_stn1`) und `audio_media_add_album` (z. B. `audio_media_add_album0`, `audio_media_add_album1`) werden automatisch auf `prozessJS("audio_radio_add_stn", val)` bzw. `prozessJS("audio_media_add_album", val)` abgebildet. Dadurch lassen sich mehrere Sender oder Alben nummeriert in einem einzigen JSON-Paket übertragen.

## 2. WebSocket-Protokoll (ESP -> Browser)

### 2.1 Grundsteuerung, Klangregelung und Statuszeilen

| JSON-Key | Beispielwert | Wirkung in `espnode.js` |
| --- | --- | --- |
| `audio_show` | `1` | Ruft `show("audio_div")` auf und macht das Audiomodul sichtbar |
| `audio_settings` | `1` / `0` | Blendet `#audio_settings` ein (`> 0.5`) oder aus |
| `audio_trebas_enable` | `1` / `0` | Blendet `#audio_trebas_enable` ein (`> 0.5`) oder aus |
| `audio_vol` | `12` | Setzt den Wert (`value`) von `#audio_vol` |
| `audio_tre` | `2` | Setzt den Wert (`value`) von `#audio_tre` |
| `audio_bas` | `4` | Setzt den Wert (`value`) von `#audio_bas` |
| `audiomsg1` | `"Bayern 3"` | Leerer String `""` versteckt `#audiomsg1div`; Text zeigt es und setzt `innerHTML` von `#audiomsg1` |
| `audiomsg2` | `"Interpret - Titel"` | Wie `audiomsg1` für `#audiomsg2div` / `#audiomsg2` |
| `audiomsg3` | `"128 kbps MP3"` | Wie `audiomsg1` für `#audiomsg3div` / `#audiomsg3` |
| `audiomsg4` | `"Stream aktiv"` | Wie `audiomsg1` für `#audiomsg4div` / `#audiomsg4`, setzt zusätzlich `fontSize = "10px"` |

### 2.2 Betriebsarten: Radio, Media-Player und Sprachausgabe

| JSON-Key | Beispielwert | Wirkung in `espnode.js` |
| --- | --- | --- |
| `audio_radio_show` | `1` | Bei `> 0.5`: zeigt `#audio_radio_txt` und `#audio_radio_but`, erhöht `audio_apps`, zeigt ab `audio_apps > 1` `#audio_sel` |
| `audio_radio_sw` | `1` / `0` | Versteckt `#audio_settings`, setzt Button-Status auf `#audio_radio_but` (`ein`/`aus`) und schaltet `#audio_radio_settings` |
| `audio_radio_del_stn` | `1` | Leert die Senderliste `#audio_radio_sel` (`innerHTML = ""`) |
| `audio_radio_add_stn*` | `"0;Bayern 3"` | Trennt an `;` (`id;name`) und hängt ein `<option value="id">name</option>` an `#audio_radio_sel` |
| `audio_radio_stn_name` | `"Bayern 3"` | Setzt `value` im Eingabefeld `#audio_radio_stn_name` |
| `audio_radio_stn_url` | `"https://..."` | Setzt `value` im Eingabefeld `#audio_radio_stn_url` |
| `audio_media_show` | `1` | Bei `> 0.5`: zeigt `#audio_media_txt` und `#audio_media_but`, erhöht `audio_apps`, zeigt ab `audio_apps > 1` `#audio_sel` |
| `audio_media_sw` | `1` / `0` | Versteckt `#audio_settings`, ruft bei `> 0.5` `audio_mediaswitch("audio_media")` auf, setzt `#audio_media_but`, schaltet `#audio_media_settings` und leert `#audio_media_alben` |
| `audio_media_add_album*` | `"A#1#10#Albumname"` | Trennt an `#` in 4 Felder (`Typ#AlbumId#ZielId#Titel`); Details siehe Abschnitt 2.3 |
| `audio_speak_show` | `1` | Bei `> 0.5`: zeigt `#audio_speak_txt` und `#audio_speak_but`, erhöht `audio_apps`, zeigt ab `audio_apps > 1` `#audio_sel` |
| `audio_speak_sw` | `1` | Bei `> 0.5`: setzt `#audio_speak_but` auf aktiv (`ein`) und zeigt `#audio_speak_settings` |

### 2.3 Format von `audio_media_add_album*`

Jeder Eintrag besteht aus vier mit `#` getrennten Feldern (`AlbumData = val.split("#")`). Ist `AlbumData[3].length > 40`, wird automatisch `14px` statt `16px` als Schriftgröße gewählt:

* **Album-Zeile (`AlbumData[0] === "A"`):** `A#<albumId>#<startSongId>#<albumTitel>` erzeugt im Container `#audio_media_alben` ein Play-Bild (`mp_album<albumId>_play`), ein Ordner-Bild (`mp_album<albumId>_img`), den Titel und den zunächst versteckten Untercontainer `mp_album<albumId>`. Ein Klick auf das Ordner-Bild klappt den Container auf (`dir_open.png`, `leer.png`) und fordert die Titel über `do_cmd("audio_media_get_songs", albumId)` an.
* **Titel-Zeile (jeder andere Wert in `AlbumData[0]`, z. B. `"F"`):** `F#<albumId>#<songId>#<songTitel>` hängt den Titel mit Play-Icon (`mp_d<albumId>f<songId>_play`) direkt in den Untercontainer `#mp_album<albumId>` ein.

## 3. Benötigte HTML-Struktur (`web_src/index.html`)

Alle IDs, auf die `espnode.js` direkt zugreift, müssen im Hauptbereich vorhanden und initial mit `class="hidden"` versehen sein:

```html
<section id="audio_div" class="card hidden">
  <div id="audio_sel" class="hidden">
    <span id="audio_radio_txt" class="hidden">Radio</span>
    <button id="audio_radio_but" type="button" class="button hidden">aus</button>

    <span id="audio_media_txt" class="hidden">Media</span>
    <button id="audio_media_but" type="button" class="button hidden">aus</button>

    <span id="audio_speak_txt" class="hidden">Sprache</span>
    <button id="audio_speak_but" type="button" class="button hidden">aus</button>
  </div>

  <button id="audio_menu" type="button" class="button" onclick="audio_menu()">Menü</button>
  <button id="audio_trebas" type="button" class="button" onclick="audio_trebas()">Klang</button>

  <div id="audiomsg1div" class="hidden"><span id="audiomsg1"></span></div>
  <div id="audiomsg2div" class="hidden"><span id="audiomsg2"></span></div>
  <div id="audiomsg3div" class="hidden"><span id="audiomsg3"></span></div>
  <div id="audiomsg4div" class="hidden"><span id="audiomsg4"></span></div>

  <div id="audio_trebas_settings" class="hidden">
    <input id="audio_vol" type="range" min="0" max="21" onchange="do_cmd('audio_vol', this.value)">
    <div id="audio_trebas_enable" class="hidden">
      <input id="audio_tre" type="range" min="-10" max="10" onchange="do_cmd('audio_tre', this.value)">
      <input id="audio_bas" type="range" min="-10" max="10" onchange="do_cmd('audio_bas', this.value)">
    </div>
  </div>

  <div id="audio_settings" class="hidden">
    <div id="audio_radio_settings" class="hidden">
      <select id="audio_radio_sel"></select>
      <input id="audio_radio_stn_name" type="text" placeholder="Sendername">
      <input id="audio_radio_stn_url" type="text" placeholder="Stream-URL">
      <button type="button" class="button" onclick="audio_radio_stn_update()">Speichern</button>
    </div>
    <div id="audio_media_settings" class="hidden">
      <div id="audio_media_alben"></div>
    </div>
    <div id="audio_speak_settings" class="hidden"></div>
  </div>
</section>
```

Hinweis für den Media-Player: Die dynamisch erzeugten `<img>`-Tags verweisen auf `play.png`, `dir_close.png`, `dir_open.png`, `leer.png` und `mp3file.png`. Diese fünf Bilddateien müssen im Web-Root (`web_src/` -> `data/`) liegen und dürfen in `web_src/.webignore` nicht mit `skip:` ausgeschlossen sein.

## 4. Globale Variablen, Hilfsfunktionen und Event-Listener (`web_src/espnode.js`)

### 4.1 Globaler Zähler

Am Dateikopf wird genau eine globale Variable für das Audiomodul benötigt:

```js
let audio_apps = 0;
```

Hinweis: Falls der ESP `audio_radio_show: 1` mehrfach während derselben Browser-Sitzung sendet (z. B. nach einem Reconnect), würde `audio_apps++` wiederholt hochzählen. Bei mehr als einer freigeschalteten App hat das keinen negativen Effekt, weil `audio_apps > 1` wahr bleibt; bei nur einer App sollte der ESP `audio_*_show` jeweils nur einmal beim Verbindungsaufbau senden.

### 4.2 Bestehende Audio-Funktionen im Überblick

* `audio_trebas()` schaltet die Klasse `change` auf `#audio_trebas` um und zeigt bzw. versteckt `#audio_trebas_settings`.
* `audio_menu()` schaltet die Klasse `change` auf `#audio_menu` um; beim Öffnen zeigt es `#audio_settings`, leert `#audio_media_alben` sowie `#audio_radio_sel` und sendet `do_cmd("audio_get_settings", "1")`.
* `audio_mediaswitch(myapp)` markiert den aktiven Modus-Button (`audio_radio`, `audio_media` oder `audio_speak`), entfernt `change` von `#audio_trebas` und `#audio_menu` und versteckt danach alle Meldungs-, Klang- und Einstellungs-Container (`audiomsg1div`–`audiomsg4div`, `audio_trebas_settings`, `audio_settings`, `audio_radio_settings`, `audio_media_settings`, `audio_speak_settings`).
* `audio_radio_stn_update()` liest `#audio_radio_stn_name` und `#audio_radio_stn_url` aus, sendet beide über `do_cmd`, leert `#audio_radio_sel` und fordert mit `do_cmd("audio_get_settings", "1")` die aktualisierte Senderliste an.

### 4.3 Verdrahtete Event-Listener in `DOMContentLoaded`

* Klick auf `#audio_radio_but`: prüft, ob `innerHTML === "ein"`, und sendet `do_cmd("audio_radio_sw", active ? "0" : "1")`.
* Klick auf `#audio_media_but`: prüft, ob `innerHTML === "ein"`, und sendet `do_cmd("audio_media_sw", active ? "0" : "1")`.
* Klick auf `#audio_speak_but`: prüft, ob `innerHTML === "ein"`, und sendet `do_cmd("audio_speak_sw", active ? "0" : "1")`.
* Änderung an `#audio_radio_sel`: sendet `do_cmd("audio_radio_sel_stn", e.target.value)`.

## 5. Rückkanal-Befehle (Browser -> ESP)

Alle Benutzeraktionen laufen über `do_cmd(cmd, attr)` und landen als einzeiliges JSON-Objekt auf `/ws`:

| JSON-Befehl vom Browser | Auslöser in der UI | Erwartete Aktion auf dem ESP |
| --- | --- | --- |
| `{"audio_radio_sw":"1"}` / `"0"` | Klick auf `#audio_radio_but` | Webradio starten/stoppen und `audio_radio_sw` zurückmelden |
| `{"audio_media_sw":"1"}` / `"0"` | Klick auf `#audio_media_but` | Media-Modus umschalten und `audio_media_sw` zurückmelden |
| `{"audio_speak_sw":"1"}` / `"0"` | Klick auf `#audio_speak_but` | Sprachausgabe umschalten und `audio_speak_sw` zurückmelden |
| `{"audio_get_settings":"1"}` | Öffnen von `#audio_menu` oder nach Sender-Speichern | Senderliste (`audio_radio_del_stn` + `audio_radio_add_stn*`) bzw. Alben (`audio_media_add_album*`) senden |
| `{"audio_radio_sel_stn":"<id>"}` | Auswahl in `#audio_radio_sel` | Sender `<id>` aktivieren, Name/URL und `audiomsg*` senden |
| `{"audio_radio_save_stn_name":"..."}` | Klick in `audio_radio_stn_update()` | Neuen Sendernamen übernehmen |
| `{"audio_radio_save_stn_url":"..."}` | Klick in `audio_radio_stn_update()` | Neue Stream-URL übernehmen |
| `{"audio_media_get_songs":"<albumId>"}` | Klick auf Ordner-Icon eines Albums | Titelzeilen `F#<albumId>#<songId>#<titel>` über `audio_media_add_album*` senden |
| `{"audio_media_play":"<id>"}` | Klick auf Play-Icon eines Albums oder Titels | Wiedergabe starten und `audiomsg*` aktualisieren |

## 6. ESP-Versand und Befehlsauswertung mit `ArduinoJson` v7

### 6.1 Initialisierung und Senderliste an den Browser senden

```cpp
#include <ArduinoJson.h>

struct RadioStation {
  uint8_t id;
  const char* name;
  const char* url;
};

RadioStation stations[] = {
  { 0, "Bayern 3", "https://dispatcher.rndfnk.com/br/br3/live/mp3/mid" },
  { 1, "DLF", "https://st01.sslstream.dlf.de/dlf/01/128/mp3/stream.mp3" }
};

void sendAudioInit(AsyncWebSocket& ws, uint32_t clientId) {
  JsonDocument doc;
  doc["audio_show"] = 1;
  doc["audio_trebas_enable"] = 1;
  doc["audio_radio_show"] = 1;
  doc["audio_media_show"] = 1;
  doc["audio_speak_show"] = 1;
  doc["audio_vol"] = 12;
  doc["audio_tre"] = 0;
  doc["audio_bas"] = 2;

  String out;
  serializeJson(doc, out);
  ws.text(clientId, out);
}

void sendRadioStations(AsyncWebSocket& ws, uint32_t clientId = 0) {
  JsonDocument doc;
  doc["audio_radio_del_stn"] = 1;

  size_t idx = 0;
  for (const RadioStation& st : stations) {
    String key = String("audio_radio_add_stn") + String(idx++);
    doc[key] = String(st.id) + ";" + st.name;
  }

  String out;
  serializeJson(doc, out);
  if (clientId != 0) {
    ws.text(clientId, out);
  } else {
    ws.textAll(out);
  }
}
```

### 6.2 Alben und Titel für den Media-Player senden

```cpp
void sendMediaAlbums(AsyncWebSocket& ws, uint32_t clientId = 0) {
  JsonDocument doc;
  doc["audio_media_add_album0"] = "A#1#101#Hörspiel Folge 1";
  doc["audio_media_add_album1"] = "A#2#201#Instrumental Favoriten";

  String out;
  serializeJson(doc, out);
  if (clientId != 0) {
    ws.text(clientId, out);
  } else {
    ws.textAll(out);
  }
}

void sendAlbumSongs(AsyncWebSocket& ws, int albumId, uint32_t clientId = 0) {
  JsonDocument doc;
  if (albumId == 1) {
    doc["audio_media_add_album0"] = "F#1#101#01 - Kapitel Eins";
    doc["audio_media_add_album1"] = "F#1#102#02 - Kapitel Zwei";
  }

  String out;
  serializeJson(doc, out);
  if (clientId != 0) {
    ws.text(clientId, out);
  } else {
    ws.textAll(out);
  }
}
```

### 6.3 Eingehende Audio-Befehle im WebSocket-Handler auswerten

```cpp
void handleAudioCommand(AsyncWebSocket& ws, const char* key, const String& val, uint32_t clientId) {
  if (strcmp(key, "audio_radio_sw") == 0) {
    bool active = (val == "1");
    JsonDocument doc;
    doc["audio_radio_sw"] = active ? 1 : 0;
    doc["audiomsg1"] = active ? stations[0].name : "";
    String out;
    serializeJson(doc, out);
    ws.textAll(out);
    if (active) {
      sendRadioStations(ws);
    }
  } else if (strcmp(key, "audio_media_sw") == 0) {
    bool active = (val == "1");
    JsonDocument doc;
    doc["audio_media_sw"] = active ? 1 : 0;
    String out;
    serializeJson(doc, out);
    ws.textAll(out);
    if (active) {
      sendMediaAlbums(ws);
    }
  } else if (strcmp(key, "audio_media_get_songs") == 0) {
    sendAlbumSongs(ws, val.toInt(), clientId);
  } else if (strcmp(key, "audio_get_settings") == 0) {
    sendRadioStations(ws, clientId);
  }
}
```

## 7. Test-JSON-Sammlung für die Browser-Konsole (ohne ESP-Hardware)

In den Browser-DevTools (Tab **Console**) kannst du alle Audio-Zustände direkt über `onMessage` durchspielen:

```js
const sim = (obj) => onMessage({ data: JSON.stringify(obj) });
window.do_cmd = (cmd, attr) => console.log("TX ->", JSON.stringify({ [cmd]: String(attr) }));
```

### 7.1 Audiomodul mit allen drei Betriebsarten freischalten

```js
sim({
  audio_show: 1,
  audio_trebas_enable: 1,
  audio_radio_show: 1,
  audio_media_show: 1,
  audio_speak_show: 1,
  audio_vol: 14,
  audio_tre: 2,
  audio_bas: 4
});
```

### 7.2 Webradio inkl. Senderliste und Statuszeilen testen

```js
sim({
  audio_radio_sw: 1,
  audio_radio_del_stn: 1,
  audio_radio_add_stn0: "0;Bayern 3",
  audio_radio_add_stn1: "1;DLF",
  audio_radio_stn_name: "Bayern 3",
  audio_radio_stn_url: "https://dispatcher.rndfnk.com/br/br3/live/mp3/mid",
  audiomsg1: "Bayern 3",
  audiomsg2: "Live-Stream",
  audiomsg3: "128 kbps MP3",
  audiomsg4: "Puffer: 98%"
});
```

### 7.3 Media-Player mit Album und Titeln testen

```js
sim({
  audio_media_sw: 1,
  audio_media_add_album0: "A#1#101#Hörspiel Folge 1"
});

sim({
  audio_media_add_album0: "F#1#101#01 - Kapitel Eins",
  audio_media_add_album1: "F#1#102#02 - Kapitel Zwei"
});
```

## 8. Checkliste für Inbetriebnahme und Erweiterung

1. Alle benötigten IDs (`audio_div`, `audio_sel`, `audio_*_but`, `audio_*_settings`, `audio_vol`, `audio_tre`, `audio_bas`, `audiomsg1div`–`audiomsg4div`) in `web_src/index.html` prüfen.
2. Bilddateien (`play.png`, `dir_close.png`, `dir_open.png`, `leer.png`, `mp3file.png`) in `web_src/` ablegen und nicht in `web_src/.webignore` ausschließen.
3. Beim Verbindungsaufbau `audio_show`, `audio_trebas_enable` und die gewünschten `audio_*_show`-Flags senden.
4. Für Listen (`audio_radio_add_stn*`, `audio_media_add_album*`) fortlaufende Suffixe (`0`, `1`, `2`, ...) verwenden, damit `onMessage` sie eindeutig trennen kann.
5. Vor dem Flashen mit den Snippets aus Kapitel 7 in der Browser-Konsole prüfen und anschließend `buildfs` / `uploadfs` ausführen.
