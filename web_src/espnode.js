const htmlversion = "2.0.00.d (Dec 31 2026)";
const gateway = `ws://${window.location.hostname}/ws`;

let ledmatrix_active = 0;
let ledmatrix_x = 8;
let ledmatrix_y = 8;
let websocket = null;
let tab_active = 1;
let audio_apps = 0;

const savedSettings = {
  tz_info: "",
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
const logs = Array.of();
const logfileLines = Array.of();
const stats = Array.of();

const switchRegistry = new Map();
const sensorRegistry = new Map();
const textRegistry = new Map();
let diaTooltipState = null;
let diaTooltipTimer = null;

const show = (id) => document.getElementById(id)?.classList.remove("hidden");
const hide = (id) => document.getElementById(id)?.classList.add("hidden");

const setButtonState = (btn, active) => {
  if (!btn) return;
  btn.classList.toggle("is-active", active);
  btn.innerHTML = active ? "ein" : "aus";
};

window.addEventListener("load", onLoad);

function initWebSocket() {
  console.log("Trying to open a WebSocket connection...");
  websocket = new WebSocket(gateway);
  websocket.onopen = onOpen;
  websocket.onclose = onClose;
  websocket.onmessage = onMessage;
}

function onOpen(event) {
  console.log("Connection opened");
  if (event.data) {
    onMessage(event);
  }
}

function onClose() {
  console.log("Connection closed");
}

const DYNAMIC_CONTAINERS = [
  "switches_container",
  "sensors_container",
  "texts_container"
];

function updateContainerVisibility(id) {
  const container = document.getElementById(id);
  if (!container) return;

  const hasVisibleChild = Array.from(container.children).some(
    (child) => !child.classList.contains("hidden")
  );

  if (hasVisibleChild) {
    show(id);
  } else {
    hide(id);
  }
}

function updateAllDynamicContainers() {
  DYNAMIC_CONTAINERS.forEach(updateContainerVisibility);
}

function onMessage(event) {
  let msg;
  try {
    msg = JSON.parse(event.data);
  } catch (err) {
    console.error("WS JSON-Fehler:", err, event.data);
    return;
  }

  if (!msg || typeof msg !== "object") return;

  const swBatch = {};
  const sensorBatch = {};
  const textBatch = {};

  Object.entries(msg).forEach(([key, val]) => {
    if (key.startsWith("sw_") && val && typeof val === "object") {
      const swName = val.name || key.slice(3);
      swBatch[swName] = val;
      return;
    }
    if (key.startsWith("sens_") && val && typeof val === "object") {
      const sensorName = val.name || key.slice(5);
      sensorBatch[sensorName] = val;
      return;
    }
    if (key.startsWith("text_") && val && typeof val === "object") {
      const textName = val.name || key.slice(5);
      textBatch[textName] = val;
      return;
    }
    if (key.startsWith("audio_radio_add_stn")) {
      prozessJS("audio_radio_add_stn", val);
    } else if (key.startsWith("audio_media_add_album")) {
      prozessJS("audio_media_add_album", val);
    } else if (/^stat\d*$/.test(key)) {
      prozessJS("stat", val);
    } else if (key.startsWith("tab_head")) {
      prozessJS("tab_head", val);
    } else if (key.startsWith("tab_line")) {
      prozessJS("tab_line", val);
    } else {
      prozessJS(key, val);
    }
  });

  if (Object.keys(swBatch).length > 0) {
    handleNamedSwitches(swBatch);
  }
  if (Object.keys(sensorBatch).length > 0) {
    handleNamedSensors(sensorBatch);
  }
  if (Object.keys(textBatch).length > 0) {
    handleNamedTexts(textBatch);
  }
}

function onLoad() {
  initWebSocket();
}

function do_cmd(cmd, attr) {
  if (!cmd || !websocket || websocket.readyState !== WebSocket.OPEN) return;
  websocket.send(JSON.stringify({ [cmd]: String(attr) }));
}

function setActiveTab(activeNum) {
  Array.of(1, 2, 3).forEach((num) => {
    const tab = document.getElementById(`console_tab${num}`);
    if (tab) {
      tab.classList.toggle("tab_active", num === activeNum);
      tab.classList.toggle("tab_passive", num !== activeNum);
    }
  });
  tab_active = activeNum;
}

const show_tab1 = () => setActiveTab(1);
const show_tab2 = () => setActiveTab(2);
const show_tab3 = () => setActiveTab(3);

const formatMinutes = (mins) => {
  const m = Math.max(0, Math.floor(mins));
  if (m < 60) return `${m} min`;
  const h = Math.floor(m / 60);
  const rest = m % 60;
  return rest > 0 ? `${h} h ${rest} min` : `${h} h`;
};

function ensureSwitchCard(swName) {
  const container = document.getElementById("switches_container");
  if (!container) return null;

  let entry = switchRegistry.get(swName);
  if (entry) return entry;

  const card = document.createElement("div");
  card.className = "card";
  card.dataset.swName = swName;

  const controlRow = document.createElement("div");
  controlRow.style.cssText = "display:flex;gap:8px;align-items:center;";

  const toggleBtn = document.createElement("button");
  toggleBtn.type = "button";
  toggleBtn.className = "button";

  const modeSelect = document.createElement("select");
  modeSelect.className = "custom-select";
  modeSelect.setAttribute("aria-label", "Einschaltdauer");

  Array.of(
    { value: "1", text: "Dauerhaft" },
    { value: "1h", text: "1 Stunde" },
    { value: "2h", text: "2 Stunden" },
    { value: "3h", text: "3 Stunden" },
    { value: "4h", text: "4 Stunden" },
    { value: "5h", text: "5 Stunden" },
    { value: "6h", text: "6 Stunden" }
  ).forEach(({ value, text }) => {
    const opt = document.createElement("option");
    opt.value = value;
    opt.textContent = text;
    modeSelect.appendChild(opt);
  });

  toggleBtn.addEventListener("click", () => {
    const cur = switchRegistry.get(swName);
    const nextVal = cur && cur.val ? "0" : modeSelect.value;
    do_cmd(swName, nextVal);
  });

  controlRow.append(toggleBtn, modeSelect);

  const timerInfo = document.createElement("div");
  timerInfo.className = "hidden";
  const timerText = document.createElement("div");
  const timerBar = document.createElement("div");
  timerBar.className = "sw_prg_box";
  const timerBarFill = document.createElement("div");
  timerBarFill.className = "sw_prg_bar";
  timerBarFill.style.width = "0%";
  timerBar.appendChild(timerBarFill);
  timerInfo.append(timerText, timerBar);
  const setSliderPct = (inputEl) => {
    const min = Number(inputEl.min || 0);
    const max = Number(inputEl.max || 100);
    const val = Number(inputEl.value || 0);
    const pct = max > min ? ((val - min) / (max - min)) * 100 : 0;
    inputEl.style.setProperty("--slider-pct", `${Math.max(0, Math.min(100, pct))}%`);
  };

  const sliderWrap = document.createElement("div");
  sliderWrap.className = "sw_slider_wrap hidden";
  const sliderLabelEl = document.createElement("label");
  const sliderInput = document.createElement("input");
  sliderInput.type = "range";
  sliderInput.className = "sw_slider";

  sliderInput.addEventListener("input", () => {
    setSliderPct(sliderInput);
    const cur = switchRegistry.get(swName);
    if (!cur?.slider) return;
    cur.slider.val = sliderInput.value;
    sliderLabelEl.textContent = cur.slider.label
      ? `${cur.slider.label}: ${sliderInput.value}`
      : String(sliderInput.value);
  });

  sliderInput.addEventListener("change", () => {
    const cur = switchRegistry.get(swName);
    if (!cur?.slider?.name) return;
    do_cmd(cur.slider.name, sliderInput.value);
  });

  sliderWrap.append(sliderLabelEl, sliderInput);
  card.append(controlRow, timerInfo, sliderWrap);
  container.appendChild(card);

  entry = {
    name: swName,
    label: swName,
    val: 0,
    dia: "",
    slider: null,
    el: {
      card,
      toggleBtn,
      modeSelect,
      timerInfo,
      timerText,
      timerBarFill,
      sliderWrap,
      sliderLabelEl,
      sliderInput
    }
  };
  switchRegistry.set(swName, entry);
  return entry;
}

function handleNamedSwitches(swMap) {
  let diaChanged = false;

  Object.entries(swMap).forEach(([swName, cfg]) => {
    if (!cfg || typeof cfg !== "object") return;
    const entry = ensureSwitchCard(swName);
    if (!entry) return;

    if (cfg.label !== undefined) {
      entry.label = String(cfg.label);
    }

    if (cfg.val !== undefined) {
      entry.val = Number(cfg.val) ? 1 : 0;
      setButtonState(entry.el.toggleBtn, entry.val === 1);
      entry.el.toggleBtn.textContent = `${entry.label}: ${entry.val ? "ein" : "aus"}`;
      entry.el.modeSelect.classList.toggle("hidden", entry.val === 1);
    }

    if (cfg.timer !== undefined || cfg.progress !== undefined) {
      const remMin = Number(cfg.timer ?? 0);
      const prog = Math.max(0, Math.min(100, Number(cfg.progress ?? 0)));
      if (remMin > 0 && entry.val === 1) {
        entry.el.timerText.textContent = `Timer: ${formatMinutes(remMin)}`;
        entry.el.timerBarFill.style.width = `${prog}%`;
        entry.el.timerInfo.classList.remove("hidden");
      } else {
        entry.el.timerInfo.classList.add("hidden");
      }
    }

    if (cfg.slider && typeof cfg.slider === "object") {
      entry.slider = {
        name: cfg.slider.name ?? entry.slider?.name ?? "",
        label: cfg.slider.label ?? entry.slider?.label ?? "",
        min: cfg.slider.min ?? entry.slider?.min ?? 0,
        max: cfg.slider.max ?? entry.slider?.max ?? 100,
        val: cfg.slider.val ?? entry.slider?.val ?? 0
      };
      entry.el.sliderWrap.classList.remove("hidden");
      entry.el.sliderInput.min = String(entry.slider.min);
      entry.el.sliderInput.max = String(entry.slider.max);
      entry.el.sliderInput.value = String(entry.slider.val);
      const sMin = Number(entry.slider.min);
      const sMax = Number(entry.slider.max);
      const sVal = Number(entry.slider.val);
      const sPct = sMax > sMin ? ((sVal - sMin) / (sMax - sMin)) * 100 : 0;
      entry.el.sliderInput.style.setProperty("--slider-pct", `${Math.max(0, Math.min(100, sPct))}%`);

      entry.el.sliderLabelEl.textContent = entry.slider.label
        ? `${entry.slider.label}: ${entry.slider.val}`
        : String(entry.slider.val);
    }

    if (typeof cfg.dia === "string") {
      entry.dia = cfg.dia;
      diaChanged = true;
    }
  });

  if (diaChanged) {
    draw_sw_diagramm();
  }
  updateContainerVisibility("switches_container");
}

function ensureSensorRow(sensorName) {
  const container = document.getElementById("sensors_container");
  if (!container) return null;

  let entry = sensorRegistry.get(sensorName);
  if (entry) return entry;

  const row = document.createElement("div");
  row.className = "sensor_row";
  row.dataset.sensorName = sensorName;

  const labelEl = document.createElement("span");
  labelEl.className = "sensor_label";

  const valueEl = document.createElement("span");
  valueEl.className = "sensor_value";

  row.append(labelEl, valueEl);
  container.appendChild(row);

  entry = {
    name: sensorName,
    label: sensorName,
    unit: "",
    el: { row, labelEl, valueEl }
  };
  sensorRegistry.set(sensorName, entry);
  return entry;
}

function updateContainerVisibility(id) {
  const container = document.getElementById(id);
  if (!container) return;
  if (container.children.length > 0) {
    show(id);
  } else {
    hide(id);
  }
}

function handleNamedSensors(sensorMap) {
  Object.entries(sensorMap).forEach(([sensorName, cfg]) => {
    if (!cfg || typeof cfg !== "object") return;
    const entry = ensureSensorRow(sensorName);
    if (!entry) return;

    if (cfg.label !== undefined) {
      entry.label = String(cfg.label);
      entry.el.labelEl.textContent = entry.label;
    }
    if (cfg.unit !== undefined) {
      entry.unit = String(cfg.unit);
    }
    if (cfg.val !== undefined) {
      entry.el.valueEl.textContent = entry.unit
        ? `${cfg.val} ${entry.unit}`
        : String(cfg.val);
    }
  });
  updateContainerVisibility("sensors_container");
}

function ensureTextRow(textName) {
  const container = document.getElementById("texts_container");
  if (!container) return null;

  let entry = textRegistry.get(textName);
  if (entry) return entry;

  const row = document.createElement("div");
  row.className = "sensor_row";
  row.dataset.textName = textName;

  const labelEl = document.createElement("span");
  labelEl.className = "sensor_label hidden";

  const valueEl = document.createElement("span");
  valueEl.className = "sensor_value";
  valueEl.style.whiteSpace = "pre-wrap";

  row.append(labelEl, valueEl);
  container.appendChild(row);

  entry = {
    name: textName,
    label: "",
    el: { row, labelEl, valueEl }
  };
  textRegistry.set(textName, entry);
  return entry;
}

function handleNamedTexts(textMap) {
  const container = document.getElementById("texts_container");

  Object.entries(textMap).forEach(([textName, cfg]) => {
    if (!cfg || typeof cfg !== "object") return;
    const entry = ensureTextRow(textName);
    if (!entry) return;

    if (cfg.label !== undefined) {
      entry.label = String(cfg.label);
      entry.el.labelEl.textContent = entry.label;
      entry.el.labelEl.classList.toggle("hidden", entry.label === "");
    }
    if (cfg.val !== undefined) {
      const text = String(cfg.val);
      entry.el.valueEl.textContent = text;
      entry.el.row.classList.toggle("hidden", text === "");
    }
  });

  if (container) {
    const hasVisibleRow = Array.from(textRegistry.values()).some(
      (entry) => !entry.el.row.classList.contains("hidden")
    );
    container.classList.toggle("hidden", !hasVisibleRow);
  }
  updateContainerVisibility("texts_container");
}

function prozessJS(key, val) {
//  alert(`prozessJS: ${key}: ${val}`);
  const $ = (id) => document.getElementById(id);
  const setHtml = (id, html) => { const el = $(id); if (el) el.innerHTML = html; };
  const setVal = (id, v) => { const el = $(id); if (el) el.value = v; };
  const setChecked = (id, state) => { const el = $(id); if (el) el.checked = state; };
  const setCss = (id, prop, v) => { const el = $(id); if (el) el.style[prop] = v; };

  const updateAudioMsg = (num, v, fontSize = null) => {
    if (v === "") {
      hide(`audiomsg${num}div`);
    } else {
      show(`audiomsg${num}div`);
      setHtml(`audiomsg${num}`, v);
      if (fontSize) setCss(`audiomsg${num}`, "fontSize", fontSize);
    }
  };

  switch (key) {
    case "titel1":
      setHtml("titel1", val);
      setHtml("titel", `${val}`);
      break;
    case "titel2":
      setHtml("titel2", val);
      show("titel2");
      break;

    case "dia_set": {
      const h = Math.max(40, Number.parseInt(val, 10) || 0);
      if (h > 0) {
        const c = $("myCanvas");
        if (c) {
          c.dataset.baseHeight = String(h);
          c.setAttribute("height", String(h));
        }
        draw_sw_diagramm();
      }
      break;
    }

    case "matrix_x": ledmatrix_x = val; break;
    case "matrix_y": ledmatrix_y = val; break;
    case "matrix": {
      const display = $("display");
      if (display) display.dataset.matrix = String(val);
      const isLight = document.body.classList.contains("light-mode");
      const dotOn = isLight ? "#0f172a" : "#f8fafc";
      const dotOff = isLight ? "#cbd5e1" : "#334155";
      for (let i = 0; i < val.length; i++) {
        setCss(`disp_dot_${i}`, "background", val.charAt(i) === "1" ? dotOn : dotOff);
      }
      break;
    }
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

    case "audio_show": show("audio_div"); break;
    case "audio_settings": val > 0.5 ? show("audio_settings") : hide("audio_settings"); break;
    case "audio_trebas_enable": val > 0.5 ? show("audio_trebas_enable") : hide("audio_trebas_enable"); break;
    case "audio_radio_show":
      if (val > 0.5) {
        show("audio_radio_txt");
        show("audio_radio_but");
        audio_apps++;
        if (audio_apps > 1) show("audio_sel");
      }
      break;
    case "audio_radio_sw": {
      const active = val > 0.5;
      hide("audio_settings");
      setButtonState($("audio_radio_but"), active);
      active ? show("audio_radio_settings") : hide("audio_radio_settings");
      break;
    }
    case "audio_media_show":
      if (val > 0.5) {
        show("audio_media_txt");
        show("audio_media_but");
        audio_apps++;
        if (audio_apps > 1) show("audio_sel");
      }
      break;
    case "audio_media_sw": {
      const active = val > 0.5;
      hide("audio_settings");
      if (active) audio_mediaswitch("audio_media");
      setButtonState($("audio_media_but"), active);
      active ? show("audio_media_settings") : hide("audio_media_settings");
      setHtml("audio_media_alben", " ");
      break;
    }
    case "audio_media_add_album": {
      const AlbumData = val.split("#");
      const fontSize = AlbumData[3].length > 40 ? "14px" : "16px";
      if (AlbumData[0] === "A") {
        const albenEl = $("audio_media_alben");
        if (albenEl) {
          albenEl.insertAdjacentHTML(
            "beforeend",
            `<hr><img id='mp_album${AlbumData[1]}_play' src='play.png' height='50px' width='50px'>` +
            `<img id='mp_album${AlbumData[1]}_img' src='dir_close.png' height='50px' width='50px'>` +
            `<div style='width: 200px; height: 50px; float: right; font-size: ${fontSize};'>${AlbumData[3]}</div>` +
            `<div id='mp_album${AlbumData[1]}' class='hidden'></div>`
          );
        }
        $(`mp_album${AlbumData[1]}_img`)?.addEventListener("click", () => {
          const albumContainer = $(`mp_album${AlbumData[1]}`);
          const img = $(`mp_album${AlbumData[1]}_img`);
          const playImg = $(`mp_album${AlbumData[1]}_play`);
          if (albumContainer && albumContainer.classList.contains("hidden")) {
            if (img) img.src = "dir_open.png";
            show(`mp_album${AlbumData[1]}`);
            if (playImg) playImg.src = "leer.png";
            do_cmd("audio_media_get_songs", AlbumData[1]);
          } else if (albumContainer) {
            if (img) img.src = "dir_close.png";
            hide(`mp_album${AlbumData[1]}`);
            if (playImg) playImg.src = "play.png";
          }
        });
        $(`mp_album${AlbumData[1]}_play`)?.addEventListener("click", () => {
          alert(`Album: Play_Song: ${AlbumData[2]}`);
          do_cmd("audio_media_play", AlbumData[2]);
        });
      } else {
        const albumDiv = $(`mp_album${AlbumData[1]}`);
        if (albumDiv) {
          albumDiv.insertAdjacentHTML(
            "beforeend",
            `<img id='mp_d${AlbumData[1]}f${AlbumData[2]}_play' src='play.png' height='50px' width='50px'>` +
            `<img src='leer.png' height='50px' width='20px'>` +
            `<img id='mp_d${AlbumData[1]}f${AlbumData[2]}_img' src='mp3file.png' height='50px' width='50px'>` +
            `<div style='width: 200px; float: right; font-size: ${fontSize};'>${AlbumData[3]}</div><br>`
          );
        }
        $(`mp_d${AlbumData[1]}f${AlbumData[2]}_play`)?.addEventListener("click", () => {
          alert(`Song: Play_Song: ${AlbumData[2]}`);
          do_cmd("audio_media_play", AlbumData[2]);
        });
      }
      break;
    }
    case "audio_speak_show":
      if (val > 0.5) {
        show("audio_speak_txt");
        show("audio_speak_but");
        audio_apps++;
        if (audio_apps > 1) show("audio_sel");
      }
      break;
    case "audio_speak_sw":
      if (val > 0.5) {
        setButtonState($("audio_speak_but"), true);
        show("audio_speak_settings");
      }
      break;
    case "audio_vol": setVal("audio_vol", val); break;
    case "audio_tre": setVal("audio_tre", val); break;
    case "audio_bas": setVal("audio_bas", val); break;
    case "audiomsg1": updateAudioMsg(1, val); break;
    case "audiomsg2": updateAudioMsg(2, val); break;
    case "audiomsg3": updateAudioMsg(3, val); break;
    case "audiomsg4": updateAudioMsg(4, val, "10px"); break;
    case "audio_radio_del_stn": setHtml("audio_radio_sel", ""); break;
    case "audio_radio_add_stn": {
      const valArray = val.split(";");
      const select = $("audio_radio_sel");
      if (select) {
        const opt = document.createElement("option");
        opt.value = valArray[0];
        opt.text = valArray[1];
        select.appendChild(opt);
      }
      break;
    }
    case "audio_radio_stn_name": setVal("audio_radio_stn_name", val); break;
    case "audio_radio_stn_url": setVal("audio_radio_stn_url", val); break;
    case "logfile":
      logfileLines.push(val);
      if (tab_active === 1) setHtml("console", logfileLines.join("\r\n"));
      break;
    case "log":
      logs.push(val);
      if (tab_active === 2) setHtml("console", logs.join("\r\n"));
      break;
    case "logclear":
      if (tab_active === 2) setHtml("console", " ");
      logs.length = 0;
      break;
    case "stat":
      show_tab3();
      stats.push(val);
      if (tab_active === 3) setHtml("console", stats.join("\r\n"));
      break;
    case "clear_stat":
      if (tab_active === 3) setHtml("console", " ");
      stats.length = 0;
      break;

    case "set_rf24gw_enable": {
      const enabled = Number(val) !== 0 && val !== false && val !== "false";
      const fs = $("rf24gw_fs");
      if (fs) {
        fs.classList.toggle("hidden", !enabled);
      }
      const checkbox = $("rf24gw");
      if (checkbox) {
        const row = checkbox.closest(".check_row");
        if (row && (!fs || !fs.contains(row))) {
          row.classList.toggle("hidden", !enabled);
        }
        if (!enabled) {
          checkbox.checked = false;
        }
      }
      if (!enabled) {
        hide("rf24gw_div");
        hide("rf24log_div");
      }
      break;
    }
    case "set_rf24gw_active": {
      const active = val == 1;
      savedSettings.rf24gw_active = active;
      active ? show("rf24gw_div") : hide("rf24gw_div");
      active ? show("rf24log_div") : hide("rf24log_div");
      setChecked("rf24gw", active);
      break;
    }
    case "set_RF24HUB-Server": savedSettings.rf24hubname = val; setVal("rf24hubname", val); break;
    case "set_RF24HUB-Port": savedSettings.rf24hubport = val; setVal("rf24hubport", val); break;
    case "set_RF24GW-Port": savedSettings.rf24gwport = val; setVal("rf24gwport", val); break;
    case "set_RF24GW-No": savedSettings.rf24gwno = val; setVal("rf24gwno", val); break;

    case "set_mqtt_enable":
      if (val == 1) {
        show("mqtt_fs");
      } else {
        hide("mqtt_fs");
        hide("mqttlog_div");
      }
      break;
    case "set_mqtt_active": {
      const active = val == 1;
      savedSettings.mqtt_active = active;
      active ? show("mqtt_div") : hide("mqtt_div");
      active ? show("mqttlog_div") : hide("mqttlog_div");
      setChecked("mqtt", active);
      break;
    }
    case "set_mqttserver": savedSettings.mqttserver = val; setVal("mqttserver", val); break;
    case "set_mqttclient": savedSettings.mqttclient = val; setVal("mqttclient", val); break;
    case "set_mqtttopicp2": savedSettings.mqtttopicp2 = val; setVal("mqtttopicp2", val); break;
    case "log_module": savedSettings.log_module = val == 1; setChecked("log_module", val == 1); break;
    case "log_rf24": savedSettings.log_rf24 = val == 1; setChecked("log_rf24", val == 1); break;
    case "log_mqtt": savedSettings.log_mqtt = val == 1; setChecked("log_mqtt", val == 1); break;
    case "log_web": savedSettings.log_web = val == 1; setChecked("log_web", val == 1); break;
    case "log_system": savedSettings.log_system = val == 1; setChecked("log_system", val == 1); break;
    case "log_critical": savedSettings.log_critical = val == 1; setChecked("log_critical", val == 1); break;

    case "set_tz_info": {
      const tzVal = String(val ?? "");
      savedSettings.tz_info = tzVal;
      const tzEl = $("tz_info");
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

    case "wifi_network": {
      const text = String(val ?? "").replace(/<[^>]*>/g, "").trim();
      if (text === "Scan not finished") {
        setTimeout(() => do_cmd("wifishow", "1"), 1000);
        break;
      }
      const nw2 = document.getElementById("wifinw2");
      if (nw2 && text) {
        const row = document.createElement("div");
        row.textContent = text;
        nw2.appendChild(row);
      }
      break;
    }

    case "wifi_networks": {
      const nw2 = document.getElementById("wifinw2");
      if (!nw2 || !Array.isArray(val)) break;
      nw2.innerHTML = "";
      if (val.length === 0) {
        nw2.textContent = "Keine Netze gefunden";
        break;
      }
      const header = document.createElement("div");
      header.textContent = `${val.length} Networks:`;
      nw2.appendChild(header);
      val.forEach((entry) => {
        const row = document.createElement("div");
        row.textContent = String(entry ?? "").replace(/<[^>]*>/g, "").trim();
        nw2.appendChild(row);
      });
      break;
    }

    case "Platform":
    case "Cores":
    case "Hostname":
    case "CpuFreq":
    case "FlashSize":
    case "FlashFreq":
    case "Sketchsize":
    case "Freespace":
    case "Heap_free":
    case "Heap_max":
    case "Heap_frag":
    case "PSRamSize":
    case "PsRamFree":
    case "ResetReason":
    case "Vcc":
    case "MBTemp":
    case "UpTime":
    case "IP":
    case "SubNetMask":
    case "GW-IP":
    case "DnsIP":
    case "SSID":
    case "Channel":
    case "BSSID":
    case "MAC":
    case "IdeVer":
    case "CoreVer":
    case "SdkVer":
    case "SW": {
      const tab = document.getElementById("Tab");
      if (!tab) break;

      const sectionHeads = {
        Platform: "Host:",
        IP: "Network:",
        IdeVer: "Build System:"
      };

      const labels = {
        Platform: "Platform:",
        Cores: "Cores:",
        Hostname: "Hostname:",
        CpuFreq: "CPU Speed:",
        FlashSize: "Flash Size:",
        FlashFreq: "Flash Speed:",
        Sketchsize: "Sketch Size:",
        Freespace: "Free Space:",
        Heap_free: "Heap Free:",
        Heap_max: "Heap Max:",
        Heap_frag: "Heap Fragmentation:",
        PSRamSize: "PSRAM Size:",
        PsRamFree: "PSRAM Free:",
        ResetReason: "Reset Reason:",
        Vcc: "Vcc:",
        MBTemp: "Board Temp:",
        UpTime: "Uptime:",
        IP: "IP Address:",
        SubNetMask: "Sub Net Mask:",
        "GW-IP": "Gateway IP:",
        DnsIP: "DNS Server IP:",
        SSID: "SSID:",
        Channel: "Channel:",
        BSSID: "BSSID:",
        MAC: "MAC Address:",
        IdeVer: "IDE Version:",
        CoreVer: "Core Version:",
        SdkVer: "SDK Version:",
        SW: "Software Version:"
      };

      if (sectionHeads[key]) {
        const headRow = tab.insertRow();
        const headCell = headRow.insertCell();
        headCell.colSpan = 2;
        headCell.className = "tab_head";
        headCell.textContent = sectionHeads[key];
      }

      const row = tab.insertRow();
      const cellLeft = row.insertCell();
      cellLeft.className = "tab_left";
      cellLeft.textContent = labels[key];

      const cellRight = row.insertCell();
      cellRight.className = "tab_right";
      cellRight.innerHTML = key === "MBTemp" ? `${val}&deg;C` : val;

      if (key === "SW") {
        const htmlRow = tab.insertRow();
        const htmlLeft = htmlRow.insertCell();
        htmlLeft.className = "tab_left";
        htmlLeft.textContent = "HTML Version:";

        const htmlRight = htmlRow.insertCell();
        htmlRight.className = "tab_right";
        htmlRight.textContent = htmlversion;
      }
      break;
    }

    case "tab_head": {
      const tabTarget = $("Tab")?.querySelector("tbody") || $("Tab");
      tabTarget?.insertAdjacentHTML("beforeend", `<tr><td colspan="2" class="tab_head">${val}</td></tr>`);
      break;
    }
    case "tab_line": {
      const lineStr = val === "HTML" ? `HTML Version:#${htmlversion}` : val;
      const tabline = lineStr.split("#");
      const tabTarget = $("Tab")?.querySelector("tbody") || $("Tab");
      tabTarget?.insertAdjacentHTML("beforeend", `<tr><td class="tab_left">${tabline[0]}</td><td class="tab_right">${tabline[1]}</td></tr>`);
      break;
    }
    case "alert": alert(val); break;
    default: break;
  }
}
function clearDiaTooltip() {
  clearTimeout(diaTooltipTimer);
  diaTooltipTimer = null;
  if (diaTooltipState && diaTooltipState.active) {
    diaTooltipState.active = null;
    draw_sw_diagramm();
  }
}

function bindDiaTooltip(canvas) {
  if (canvas.dataset.tooltipBound === "1") return;
  canvas.dataset.tooltipBound = "1";

  const showAt = (clientX, clientY) => {
    if (!diaTooltipState) return;
    const rect = canvas.getBoundingClientRect();
    const x = clientX - rect.left;
    const y = clientY - rect.top;
    const { x_off, graphH, graphs, anchorMs } = diaTooltipState;

    if (x < x_off || x >= x_off + 192 || y < 0 || y >= graphs.length * graphH) {
      clearDiaTooltip();
      return;
    }

    const col = Math.max(0, Math.min(191, Math.floor(x - x_off)));
    const slotIdx = 191 - col;
    const rowIdx = Math.max(0, Math.min(graphs.length - 1, Math.floor(y / graphH)));
    const slotMs = anchorMs - slotIdx * 7.5 * 60 * 1000;
    const slotDate = new Date(slotMs);
    const hh = String(slotDate.getHours()).padStart(2, "0");
    const mm = String(slotDate.getMinutes()).padStart(2, "0");
    const isOn = graphs[rowIdx].data.charAt(slotIdx) === "1";

    diaTooltipState.active = {
      x: x_off + col,
      label: `${hh}:${mm} · ${isOn ? "EIN" : "AUS"}`
    };
    draw_sw_diagramm();

    clearTimeout(diaTooltipTimer);
    diaTooltipTimer = window.setTimeout(clearDiaTooltip, 4000);
  };

  canvas.addEventListener("pointerdown", (e) => {
    showAt(e.clientX, e.clientY);
  });
}

function draw_sw_diagramm() {
  const c = document.getElementById("myCanvas");
  if (!c) return;
  show("dia_section");
  show("myCanvas");
  bindDiaTooltip(c);

  const isLight = document.body.classList.contains("light-mode");
  const palette = isLight
    ? {
        bg: "#e2e8f0",
        grid: "#475569",
        text: "#0f172a",
        noData: "#dc2626",
        tipBg: "#0f172a",
        tipText: "#f8fafc",
        series: new Array("#dc2626", "#16a34a", "#2563eb", "#334155")
      }
    : {
        bg: "#1e293b",
        grid: "#475569",
        text: "#e2e8f0",
        noData: "#f87171",
        tipBg: "#f8fafc",
        tipText: "#0f172a",
        series: new Array("#f87171", "#4ade80", "#60a5fa", "#cbd5e1")
      };

  const baseW = Number(c.dataset.baseWidth || c.getAttribute("width") || c.width || 320);
  const baseH = Number(c.dataset.baseHeight || c.getAttribute("height") || c.height || 120);
  c.dataset.baseWidth = String(baseW);
  c.dataset.baseHeight = String(baseH);

  const dpr = Math.max(1, window.devicePixelRatio || 1);
  if (c.width !== Math.round(baseW * dpr) || c.height !== Math.round(baseH * dpr)) {
    c.width = Math.round(baseW * dpr);
    c.height = Math.round(baseH * dpr);
    c.style.width = `${baseW}px`;
    c.style.height = `${baseH}px`;
  }

  const ctx = c.getContext("2d");
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  ctx.textBaseline = "middle";

  const x_off = baseW - 192;
  const y_off = 22;
  const plotH = baseH - y_off;

  const graphs = Array.from(switchRegistry.values())
    .filter((entry) => entry.dia && entry.dia.length > 0)
    .map((entry, idx) => ({
      data: entry.dia,
      label: entry.label,
      color: palette.series.at(idx % palette.series.length)
    }));

  ctx.fillStyle = palette.bg;
  ctx.fillRect(0, 0, baseW, baseH);

  if (graphs.length === 0) {
    clearTimeout(diaTooltipTimer);
    diaTooltipTimer = null;
    diaTooltipState = null;
    ctx.font = "bold 28px system-ui, sans-serif";
    ctx.fillStyle = palette.noData;
    ctx.textAlign = "center";
    ctx.fillText("No DATA", baseW / 2, baseH / 2);
    ctx.textAlign = "left";
    return;
  }

  const slotMinutes = new Array(0, 8, 15, 23, 30, 38, 45, 53);
  const now = new Date();
  let lastSlotMin = 0;
  for (const m of slotMinutes) {
    if (now.getMinutes() >= m) lastSlotMin = m;
  }
  const anchor = new Date(now.getTime());
  anchor.setMinutes(lastSlotMin, 0, 0);
  const slotMs = 7.5 * 60 * 1000;
  const anchorMs = anchor.getTime();
  const windowStartMs = anchorMs - 191 * slotMs;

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

  const graphH = Math.floor(plotH / graphs.length);
  const prevActive = diaTooltipState?.active || null;
  diaTooltipState = {
    x_off,
    plotH,
    graphH,
    graphs,
    anchorMs,
    active: prevActive
  };

  ctx.strokeStyle = palette.grid;
  ctx.lineWidth = 1;
  ctx.beginPath();
  ticks.forEach(({ x }) => {
    const lineX = Math.min(baseW - 0.5, Math.round(x) + 0.5);
    ctx.moveTo(lineX, 0);
    ctx.lineTo(lineX, plotH + 4);
  });
  for (let i = 1; i <= graphs.length; i++) {
    const y = i * graphH + 0.5;
    ctx.moveTo(i === graphs.length ? 0 : x_off, y);
    ctx.lineTo(baseW, y);
  }
  ctx.stroke();

  ctx.font = "11px system-ui, -apple-system, sans-serif";
  ctx.fillStyle = palette.text;
  ctx.textAlign = "left";
  ctx.fillText("Zeit →", 8, plotH + 12);

  ticks.forEach(({ x, label }) => {
    if (x < x_off + 18) {
      ctx.textAlign = "left";
      ctx.fillText(label, x_off + 2, plotH + 12);
    } else if (x > baseW - 18) {
      ctx.textAlign = "right";
      ctx.fillText(label, baseW - 2, plotH + 12);
    } else {
      ctx.textAlign = "center";
      ctx.fillText(label, x, plotH + 12);
    }
  });
  ctx.textAlign = "left";

  ctx.font = "600 12px system-ui, -apple-system, sans-serif";
  graphs.forEach((g, idx) => {
    const yTop = idx * graphH;
    ctx.fillStyle = g.color;
    ctx.fillText(g.label || "", 8, yTop + graphH / 2);

    const len = Math.min(g.data.length, 192);
    for (let i = 0; i < len; i++) {
      if (g.data.charAt(i) === "1") {
        const x = x_off + (191 - i);
        ctx.fillRect(x, yTop + 1, 1, Math.max(1, graphH - 1));
      }
    }
  });

  if (diaTooltipState.active) {
    const { x, label } = diaTooltipState.active;
    ctx.strokeStyle = palette.text;
    ctx.lineWidth = 1;
    ctx.beginPath();
    ctx.moveTo(x + 0.5, 0);
    ctx.lineTo(x + 0.5, graphs.length * graphH);
    ctx.stroke();

    ctx.font = "600 11px system-ui, -apple-system, sans-serif";
    const padX = 6;
    const boxW = ctx.measureText(label).width + padX * 2;
    const boxH = 18;
    const boxX = Math.max(x_off, Math.min(baseW - boxW - 2, x - boxW / 2));
    const boxY = 3;

    ctx.fillStyle = palette.tipBg;
    ctx.fillRect(boxX, boxY, boxW, boxH);
    ctx.fillStyle = palette.tipText;
    ctx.textAlign = "left";
    ctx.fillText(label, boxX + padX, boxY + boxH / 2);
  }
}

function hide_all() {
  Array.of(
    "page_main", "page_console", "page_settings", "page_sysinfo", "page_logfile",
    "but_main", "but_cons", "but_sett", "but_stor", "but_logd",
    "but_uhtm", "but_boot", "but_sysi", "but_logs"
  ).forEach((id) => hide(id));
}

function show_ids(ids) {
  ids.forEach((id) => show(id));
}

function switch_main() {
  hide_all();
  show_ids(Array.of("page_main", "but_cons", "but_sett", "but_sysi"));
}

function switch_console() {
  hide_all();
  show_ids(Array.of("page_console", "but_main", "but_sett", "but_sysi"));
  const consoleEl = document.getElementById("console");
  if (consoleEl) consoleEl.innerHTML = logs.join("\r\n");
  show_tab2();
}

function switch_settings() {
  hide_all();
  show_ids(Array.of(
    "page_settings", "but_main", "but_cons", "but_stor",
    "but_uhtm", "but_boot", "but_sysi", "but_logs", "but_logd"
  ));
}

function switch_update() {
  window.location.pathname = "/update";
}

function switch_ap() {
  window.location.pathname = "/ap.html";
}

function switch_sysinfo() {
  hide_all();
  const tab = document.getElementById("Tab");
  if (tab) {
    tab.innerHTML =
      '<tr><td colspan="2" class="tab_head">WiFi Networks</td></tr>' +
      '<tr><td colspan="2"><div id="wifinw2"></div></td></tr>' +
      '<tr><td colspan="2" class="tab_right"><div id="wifinw1"><button id="wifiscan" class="button bg_gr">Scan</button></div></td></tr>';
  }
  let sysinfoScanTimer = null;
  document.getElementById("wifiscan")?.addEventListener("click", () => {
    clearTimeout(sysinfoScanTimer);
    do_cmd("wifiscan", "1");
    const nw2 = document.getElementById("wifinw2");
    if (nw2) nw2.textContent = "Scanning ... please wait";
    show("wifinw2");
    hide("wifinw1");
    sysinfoScanTimer = window.setTimeout(() => {
      show("wifinw1");
      do_cmd("wifishow", "1");
    }, 2000);
  });
  show_ids(Array.of("page_sysinfo", "but_main", "but_cons", "but_sett"));
  do_cmd("ws_sysinfo", "1");
}

function store() {
  const $ = (id) => document.getElementById(id);
  const payload = {};

  const checkPort = (id, key, oldVal, errMsg) => {
    const el = $(id);
    if (!el || oldVal === el.value) return oldVal;
    if (Number(el.value) < 65536) {
      payload[key] = String(el.value);
      return el.value;
    }
    el.value = oldVal;
    alert(errMsg);
    return oldVal;
  };

  if ($("rf24gw")?.checked) {
    if (!savedSettings.rf24gw_active) {
      payload.rf24gw_active = "1";
      savedSettings.rf24gw_active = true;
    }
    const hubName = $("rf24hubname")?.value;
    if (hubName !== undefined && savedSettings.rf24hubname !== hubName) {
      payload.rf24hubname = String(hubName);
      savedSettings.rf24hubname = hubName;
    }
    savedSettings.rf24hubport = checkPort("rf24hubport", "rf24hubport", savedSettings.rf24hubport, "RF24 Hub Port > 65535");
    savedSettings.rf24gwport = checkPort("rf24gwport", "rf24gwport", savedSettings.rf24gwport, "RF24 GW Port > 65535");
    savedSettings.rf24gwno = checkPort("rf24gwno", "rf24gwno", savedSettings.rf24gwno, "RF24 Gateway No > 65535");
  } else {
    if (savedSettings.rf24gw_active) payload.rf24gw_active = "0";
    savedSettings.rf24gw_active = false;
  }

  if ($("mqtt")?.checked) {
    if (!savedSettings.mqtt_active) {
      payload.mqtt_active = "1";
      savedSettings.mqtt_active = true;
    }
    const client = $("mqttclient")?.value;
    if (client !== undefined && savedSettings.mqttclient !== client) {
      payload.mqttclient = String(client);
      savedSettings.mqttclient = client;
    }
    const server = $("mqttserver")?.value;
    if (server !== undefined && savedSettings.mqttserver !== server) {
      payload.mqttserver = String(server);
      savedSettings.mqttserver = server;
    }
    const topic = $("mqtttopicp2")?.value;
    if (topic !== undefined && savedSettings.mqtttopicp2 !== topic) {
      payload.mqtttopicp2 = String(topic);
      savedSettings.mqtttopicp2 = topic;
    }
  } else {
    if (savedSettings.mqtt_active) payload.mqtt_active = "0";
    savedSettings.mqtt_active = false;
  }

  const syncCheckbox = (id, oldState) => {
    const checked = Boolean($(id)?.checked);
    if (checked !== oldState) payload[id] = checked ? "1" : "0";
    return checked;
  };

  savedSettings.log_rf24 = syncCheckbox("log_rf24", savedSettings.log_rf24);
  savedSettings.log_module = syncCheckbox("log_module", savedSettings.log_module);
  savedSettings.log_mqtt = syncCheckbox("log_mqtt", savedSettings.log_mqtt);
  savedSettings.log_web = syncCheckbox("log_web", savedSettings.log_web);
  savedSettings.log_system = syncCheckbox("log_system", savedSettings.log_system);
  savedSettings.log_critical = syncCheckbox("log_critical", savedSettings.log_critical);

  const tzVal = $("tz_info")?.value;
  if (tzVal !== undefined && tzVal !== "" && savedSettings.tz_info !== tzVal) {
    payload.tz_info = String(tzVal);
    savedSettings.tz_info = tzVal;
  }

  if (Object.keys(payload).length === 0) {
    alert("Keine Änderungen vorhanden");
    return;
  }

  if (!websocket || websocket.readyState !== WebSocket.OPEN) {
    alert("Keine WebSocket-Verbindung zum ESP");
    return;
  }

  websocket.send(JSON.stringify(payload));
  alert("Werte gespeichert");
}

function do_restart() {
  if (confirm("Wirklich neustarten?")) {
    do_cmd("restart", "1");
    setTimeout(() => window.location.reload(), 15000);
  }
}

function dellog() {
  if (confirm("Logfile löschen?")) {
    logfileLines.length = 0;
    if (tab_active === 1) {
      const con = document.getElementById("console");
      if (con) con.innerHTML = "";
    }
    do_cmd("dellogfile", "1");
    if (tab_active === 1) {
      setTimeout(() => do_cmd("getlogfile", "1"), 200);
    }
  }
}

function audio_trebas() {
  const btn = document.getElementById("audio_trebas");
  if (!btn) return;
  btn.classList.toggle("change") ? show("audio_trebas_settings") : hide("audio_trebas_settings");
}

function audio_menu() {
  const btn = document.getElementById("audio_menu");
  if (!btn) return;
  if (btn.classList.toggle("change")) {
    show("audio_settings");
    const alben = document.getElementById("audio_media_alben");
    const radioSel = document.getElementById("audio_radio_sel");
    if (alben) alben.innerHTML = " ";
    if (radioSel) radioSel.innerHTML = "";
    do_cmd("audio_get_settings", "1");
  } else {
    hide("audio_settings");
  }
}

function audio_mediaswitch(myapp) {
  const setAppBtn = (prefix, active) => {
    setButtonState(document.getElementById(`${prefix}_but`), active);
    active ? show(`${prefix}_settings`) : hide(`${prefix}_settings`);
  };

  setAppBtn("audio_radio", myapp === "audio_radio");
  setAppBtn("audio_media", myapp === "audio_media");
  setAppBtn("audio_speak", myapp === "audio_speak");

  document.getElementById("audio_trebas")?.classList.remove("change");
  document.getElementById("audio_menu")?.classList.remove("change");

  Array.of(
    "audiomsg1div", "audiomsg2div", "audiomsg3div", "audiomsg4div",
    "audio_trebas_settings", "audio_settings",
    "audio_radio_settings", "audio_media_settings", "audio_speak_settings"
  ).forEach((id) => hide(id));
}

function audio_radio_stn_update() {
  const name = document.getElementById("audio_radio_stn_name")?.value ?? "";
  const url = document.getElementById("audio_radio_stn_url")?.value ?? "";
  const sel = document.getElementById("audio_radio_sel");
  do_cmd("audio_radio_save_stn_name", name);
  do_cmd("audio_radio_save_stn_url", url);
  if (sel) sel.innerHTML = "";
  do_cmd("audio_get_settings", "1");
}

document.addEventListener("DOMContentLoaded", () => {
  const $ = (id) => document.getElementById(id);

  const themeBtn = $("theme_toggle");
  const applyTheme = (mode) => {
    const isLight = mode === "light";
    document.body.classList.toggle("light-mode", isLight);
    if (themeBtn) themeBtn.textContent = isLight ? "🌙 Dunkel" : "☀️ Hell";
    const canvas = $("myCanvas");
    if (canvas && !canvas.classList.contains("hidden") && canvas.style.display !== "none") {
      draw_sw_diagramm();
    }
    const display = $("display");
    if (display?.dataset.matrix) {
      prozessJS("matrix", display.dataset.matrix);
    }
  };

  applyTheme(localStorage.getItem("espnode_theme") || "dark");

  themeBtn?.addEventListener("click", () => {
    const next = document.body.classList.contains("light-mode") ? "dark" : "light";
    localStorage.setItem("espnode_theme", next);
    applyTheme(next);
  });

  $("console_tab1")?.addEventListener("click", () => {
    show_tab1();
    logfileLines.length = 0;
    const con = $("console");
    if (con) con.innerHTML = "";
    do_cmd("getlogfile", "1");
  });

  $("console_tab2")?.addEventListener("click", () => {
    show_tab2();
    const con = $("console");
    if (con) con.innerHTML = logs.join("\r\n");
  });

  $("console_tab3")?.addEventListener("click", () => {
    show_tab3();
    const con = $("console");
    if (con) con.innerHTML = stats.join("\r\n");
  });

  $("console_cmd")?.addEventListener("keydown", (e) => {
    if (e.key === "Enter") {
      e.preventDefault();
      const input = e.target;
      const raw = input.value.trim();
      if (raw !== "") {
        const sep = raw.search(/[:=]/);
        if (sep > 0) {
          do_cmd(raw.slice(0, sep).trim(), raw.slice(sep + 1).trim());
        } else {
          do_cmd(raw, "1");
        }
        input.value = "";
      }
    }
  });

  $("audio_radio_but")?.addEventListener("click", () => {
    const active = $("audio_radio_but")?.innerHTML === "ein";
    do_cmd("audio_radio_sw", active ? "0" : "1");
  });

  $("audio_media_but")?.addEventListener("click", () => {
    const active = $("audio_media_but")?.innerHTML === "ein";
    do_cmd("audio_media_sw", active ? "0" : "1");
  });

  $("audio_speak_but")?.addEventListener("click", () => {
    const active = $("audio_speak_but")?.innerHTML === "ein";
    do_cmd("audio_speak_sw", active ? "0" : "1");
  });

  $("audio_radio_sel")?.addEventListener("change", (e) => {
    do_cmd("audio_radio_sel_stn", e.target.value);
  });

  $("rf24gw")?.addEventListener("change", (e) => {
    if (e.target.checked) {
      show("rf24gw_div");
      show("rf24log_div");
    } else {
      hide("rf24gw_div");
      hide("rf24log_div");
    }
  });

  $("mqtt")?.addEventListener("change", (e) => {
    if (e.target.checked) {
      show("mqtt_div");
      show("mqttlog_div");
    } else {
      hide("mqtt_div");
      hide("mqttlog_div");
    }
  });

  updateAllDynamicContainers();
  switch_main();
});
