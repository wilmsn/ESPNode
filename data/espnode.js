var title = "Hauptmenü";
var htmlversion = "2.0.00.a (Dec 27 2026)";
var ledmatrix_active = 0;
var mqtt_active = 0;
var rf24gw_active = 0;
var ledmatrix_x = 8;
var ledmatrix_y = 8;
var gateway = `ws://${window.location.hostname}/ws`;
var websocket;
var sw1_diadata = "", sw1_label;
var sw2_diadata = "", sw2_label;
var sw3_diadata = "", sw3_label;
var sw4_diadata = "", sw4_label;
var slider1val, slider1name, slider1label;
var slider2val, slider2name, slider2label;
var slider3val, slider3name, slider3label;
var temp;
var mqtt_active_old, mqttserver_old, mqttclient_old, mqtttopicp2_old;
var log_module_old, log_web_old, log_system_old, log_critical_old, log_mqtt_old;
var rf24hubname_old, rf24hubport_old, rf24gw_active_old, rf24gwno_old, rf24gwport_old, log_rf24_old;
var tab_active;
var audio_apps = 0;
const logs = [];
const stats = [];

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
    JSON.parse(event.data, (key, val) => prozessJS(key, val));
  }
}

function onClose(event) {
  console.log("Connection closed");
}

function onMessage(event) {
  JSON.parse(event.data, (key, val) => {
    if (key === "" || /^\d+$/.test(key)) return val;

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
    return val;
  });
}

function onLoad() {
  initWebSocket();
}

function do_cmd(cmd, attr) {
  if (!websocket || websocket.readyState !== WebSocket.OPEN) return;
  websocket.send(JSON.stringify({ [cmd]: String(attr) }));
}

function setActiveTab(activeNum) {
  [1, 2, 3].forEach((num) => {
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

function prozessJS(key, val) {
  const $ = (id) => document.getElementById(id);
  const setHtml = (id, html) => { const el = $(id); if (el) el.innerHTML = html; };
  const setVal = (id, v) => { const el = $(id); if (el) el.value = v; };
  const setChecked = (id, state) => { const el = $(id); if (el) el.checked = state; };
  const setCss = (id, prop, v) => { const el = $(id); if (el) el.style[prop] = v; };

  const updateSwitch = (num, v) => {
    const active = v > 0.5;
    setButtonState($(`sw${num}_but`), active);
    if (!active) hide(`sw${num}_prg_box`);
  };

  const updateSwitchProgress = (num, v) => {
    if (parseInt(v) > 0) {
      show(`sw${num}_prg_box`);
      setCss(`sw${num}_prg_bar`, "width", `${v}%`);
    } else {
      hide(`sw${num}_prg_box`);
    }
  };

  const initSlider = (num, nameVar) => {
    show(`slider${num}div`);
    const slider = $(`slider${num}`);
    if (slider) {
      slider.onchange = function () {
        do_cmd(nameVar, this.value);
      };
    }
  };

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
      setHtml("titel", `${val} - ${title}`);
      break;
    case "titel2":
      setHtml("titel2", val);
      show("titel2");
      break;
    case "out1": setHtml("out1", val); show("out1div"); break;
    case "out2": setHtml("out2", val); show("out2div"); break;
    case "out3": setHtml("out3", val); show("out3div"); break;
    case "out4": setHtml("out4", val); show("out4div"); break;

    case "sw1": updateSwitch(1, val); break;
    case "sw1_format": setCss("sw1_div", "width", "100%"); show("sw1_div"); break;
    case "sw1_label": sw1_label = val; setHtml("sw1_lab", sw1_label); break;
    case "sw1_dia": sw1_diadata = val; draw_sw_diagramm(); break;
    case "sw1_progress": updateSwitchProgress(1, val); break;
    case "sw1_timer": if (parseInt(val) > 0) setHtml("sw1_prg_txt", `${val} h`); break;

    case "sw2": updateSwitch(2, val); break;
    case "sw2_format":
      setCss("sw1_div", "width", "48%");
      setCss("sw2_div", "width", "48%");
      show("sw2_div");
      break;
    case "sw2_label": sw2_label = val; setHtml("sw2_lab", sw2_label); break;
    case "sw2_dia": sw2_diadata = val; draw_sw_diagramm(); break;
    case "sw2_progress": updateSwitchProgress(2, val); break;
    case "sw2_timer": if (parseInt(val) > 0) setHtml("sw2_prg_txt", `${val} h`); break;

    case "sw3": updateSwitch(3, val); break;
    case "sw3_format":
      ["sw1_div", "sw2_div", "sw3_div"].forEach((id) => setCss(id, "width", "31%"));
      show("sw3_div");
      break;
    case "sw3_label": sw3_label = val; setHtml("sw3_lab", sw3_label); break;
    case "sw3_dia": sw3_diadata = val; draw_sw_diagramm(); break;
    case "sw3_progress": updateSwitchProgress(3, val); break;
    case "sw3_timer": if (parseInt(val) > 0) setHtml("sw3_prg_txt", `${val} h`); break;

    case "sw4": updateSwitch(4, val); break;
    case "sw4_format":
      ["sw1_div", "sw2_div", "sw3_div", "sw4_div"].forEach((id) => setCss(id, "width", "23%"));
      show("sw4_div");
      break;
    case "sw4_label": sw4_label = val; setHtml("sw4_lab", sw4_label); break;
    case "sw4_dia": sw4_diadata = val; draw_sw_diagramm(); break;
    case "sw4_progress": updateSwitchProgress(4, val); break;
    case "sw4_timer": if (parseInt(val) > 0) setHtml("sw4_prg_txt", `${val} h`); break;

    case "slider1": initSlider(1, slider1name); break;
    case "slider1name": slider1name = val; break;
    case "slider1label": slider1label = val; setHtml("slider1label", val); break;
    case "slider1max": $("slider1")?.setAttribute("max", val); break;
    case "slider1val":
      slider1val = val;
      setVal("slider1", val);
      setHtml("slider1label", `${slider1label}: ${slider1val}`);
      break;

    case "slider2": initSlider(2, slider2name); break;
    case "slider2name": slider2name = val; break;
    case "slider2label": slider2label = val; setHtml("slider2label", val); break;
    case "slider2max": $("slider2")?.setAttribute("max", val); break;
    case "slider2val":
      slider2val = val;
      setVal("slider2", val);
      setHtml("slider2label", `${slider2label}: ${slider2val}`);
      break;

    case "slider3": initSlider(3, slider3name); break;
    case "slider3name": slider3name = val; break;
    case "slider3label": slider3label = val; setHtml("slider3label", val); break;
    case "slider3max": $("slider3")?.setAttribute("max", val); break;
    case "slider3val":
      slider3val = val;
      setVal("slider3", val);
      setHtml("slider3label", `${slider3label}: ${slider3val}`);
      break;

    case "matrix_x": ledmatrix_x = val; break;
    case "matrix_y": ledmatrix_y = val; break;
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
    }
    break;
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
    }
    break;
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

    case "set_rf24gw_enable": val == 1 ? show("rf24gw_fs") : hide("rf24gw_fs"); break;
    case "set_rf24gw_active": {
      const active = val == 1;
      rf24gw_active = active;
      rf24gw_active_old = active;
      active ? show("rf24gw_div") : hide("rf24gw_div");
      active ? show("rf24log_div") : hide("rf24log_div");
      setChecked("rf24gw", active);
      break;
    }
    case "set_RF24HUB-Server": rf24hubname_old = val; setVal("rf24hubname", val); break;
    case "set_RF24HUB-Port": rf24hubport_old = val; setVal("rf24hubport", val); break;
    case "set_RF24GW-Port": rf24gwport_old = val; setVal("rf24gwport", val); break;
    case "set_RF24GW-No": rf24gwno_old = val; setVal("rf24gwno", val); break;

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
      mqtt_active_old = active;
      mqtt_active = active;
      active ? show("mqtt_div") : hide("mqtt_div");
      active ? show("mqttlog_div") : hide("mqttlog_div");
      setChecked("mqtt", active);
      break;
    }
    case "set_mqttserver": mqttserver_old = val; setVal("mqttserver", val); break;
    case "set_mqttclient": mqttclient_old = val; setVal("mqttclient", val); break;
    case "set_mqtttopicp2": mqtttopicp2_old = val; setVal("mqtttopicp2", val); break;

    case "log_module": log_module_old = val == 1; setChecked("log_module", val == 1); break;
    case "log_rf24": log_rf24_old = val == 1; setChecked("log_rf24", val == 1); break;
    case "log_mqtt": log_mqtt_old = val == 1; setChecked("log_mqtt", val == 1); break;
    case "log_web": log_web_old = val == 1; setChecked("log_web", val == 1); break;
    case "log_system": log_system_old = val == 1; setChecked("log_system", val == 1); break;
    case "log_critical": log_critical_old = val == 1; setChecked("log_critical", val == 1); break;

    // Ab hier für Sysinfo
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

function draw_sw_diagramm() {
  const c = document.getElementById("myCanvas");
  if (!c) return;
  show("myCanvas");
  const ctx = c.getContext("2d");
  const c_w = c.width, c_h = c.height;
  const x_off = c_w - 192, y_off = 20;

  const graphs = [
    { data: sw1_diadata, label: sw1_label, color: "red" },
    { data: sw2_diadata, label: sw2_label, color: "green" },
    { data: sw3_diadata, label: sw3_label, color: "blue" },
    { data: sw4_diadata, label: sw4_label, color: "#444444" }
  ].filter((g) => g.data.length > 0);

  const num_graph = graphs.length;
  ctx.fillStyle = "#c6c6c6";
  ctx.fillRect(0, 0, c_w, c_h);

  if (num_graph > 0) {
    const graph_hight = parseInt((c_h - 20) / num_graph);
    ctx.beginPath();
    ctx.font = "10px Arial";
    ctx.strokeStyle = "black";
    ctx.strokeText("Zeit -->", x_off - 60, c_h - y_off + 15);

    ["jetzt", "-6 h", "-12 h", "-18 h", ""].forEach((text, idx) => {
      const x = x_off + idx * 48;
      ctx.moveTo(x, 0);
      ctx.lineTo(x, c_h - y_off + 5);
      if (text) ctx.strokeText(text, x + 2, c_h - y_off + 15);
    });

    for (let i = 1; i < num_graph; i++) {
      ctx.moveTo(x_off, i * graph_hight);
      ctx.lineTo(c_w, i * graph_hight);
    }
    ctx.moveTo(0, num_graph * graph_hight);
    ctx.lineTo(c_w, num_graph * graph_hight);
    ctx.stroke();

    ctx.font = "lighter 12px serif";
    graphs.forEach((g, idx) => {
      const act_graph = idx + 1;
      ctx.beginPath();
      ctx.strokeStyle = g.color;
      ctx.fillStyle = g.color;
      ctx.strokeText(g.label, 10, act_graph * graph_hight - 4);
      for (let i = 0; i < g.data.length; i++) {
        if (g.data.charAt(i) === "1") {
          ctx.fillRect(x_off + i, (act_graph - 1) * graph_hight, 1, graph_hight);
        }
      }
      ctx.stroke();
    });
  } else {
    ctx.beginPath();
    ctx.font = "50px Arial";
    ctx.strokeStyle = "red";
    ctx.fillStyle = "red";
    ctx.fillText("No DATA", 70, c_h / 2 + 15);
    ctx.stroke();
  }
}

function hide_all() {
  [
    "page_main", "page_console", "page_settings", "page_sysinfo", "page_logfile",
    "but_main", "but_cons", "but_sett", "but_stor", "but_logd",
    "but_uhtm", "but_boot", "but_sysi", "but_logs"
  ].forEach((id) => hide(id));
}

function show_ids(ids) {
  ids.forEach((id) => show(id));
}

function switch_main() {
  hide_all();
  show_ids(["page_main", "but_cons", "but_sett", "but_sysi"]);
}

function switch_console() {
  hide_all();
  show_logs = 1;
  show_ids(["page_console", "but_main", "but_sett", "but_sysi"]);
  const consoleEl = document.getElementById("console");
  if (consoleEl) consoleEl.innerHTML = logs.join("\r\n");
  show_tab2();
}

function switch_settings() {
  hide_all();
  show_ids([
    "page_settings", "but_main", "but_cons", "but_stor",
    "but_uhtm", "but_boot", "but_sysi", "but_logs", "but_logd"
  ]);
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
  show_ids(["page_sysinfo", "but_main", "but_cons", "but_sett"]);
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
    if (!rf24gw_active_old) {
      payload.rf24gw_active = "1";
      rf24gw_active_old = true;
    }
    const hubName = $("rf24hubname")?.value;
    if (hubName !== undefined && rf24hubname_old !== hubName) {
      payload.rf24hubname = String(hubName);
      rf24hubname_old = hubName;
    }
    rf24hubport_old = checkPort("rf24hubport", "rf24hubport", rf24hubport_old, "RF24 Hub Port > 65535");
    rf24gwport_old = checkPort("rf24gwport", "rf24gwport", rf24gwport_old, "RF24 GW Port > 65535");
    rf24gwno_old = checkPort("rf24gwno", "rf24gwno", rf24gwno_old, "RF24 Gateway No > 65535");
  } else {
    if (rf24gw_active_old) payload.rf24gw_active = "0";
    rf24gw_active_old = false;
  }

  if ($("mqtt")?.checked) {
    if (!mqtt_active_old) {
      payload.mqtt_active = "1";
      mqtt_active_old = true;
    }
    const client = $("mqttclient")?.value;
    if (client !== undefined && mqttclient_old !== client) {
      payload.mqttclient = String(client);
      mqttclient_old = client;
    }
    const server = $("mqttserver")?.value;
    if (server !== undefined && mqttserver_old !== server) {
      payload.mqttserver = String(server);
      mqttserver_old = server;
    }
    const topic = $("mqtttopicp2")?.value;
    if (topic !== undefined && mqtttopicp2_old !== topic) {
      payload.mqtttopicp2 = String(topic);
      mqtttopicp2_old = topic;
    }
  } else {
    if (mqtt_active_old) payload.mqtt_active = "0";
    mqtt_active_old = false;
  }

  const syncCheckbox = (id, oldState) => {
    const checked = Boolean($(id)?.checked);
    if (checked !== oldState) payload[id] = checked ? "1" : "0";
    return checked;
  };

  log_rf24_old = syncCheckbox("log_rf24", log_rf24_old);
  log_module_old = syncCheckbox("log_module", log_module_old);
  log_mqtt_old = syncCheckbox("log_mqtt", log_mqtt_old);
  log_web_old = syncCheckbox("log_web", log_web_old);
  log_system_old = syncCheckbox("log_system", log_system_old);
  log_critical_old = syncCheckbox("log_critical", log_critical_old);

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
  if (confirm("Logfile löschen?")) do_cmd("dellogfile", "1");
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

  [
    "audiomsg1div", "audiomsg2div", "audiomsg3div", "audiomsg4div",
    "audio_trebas_settings", "audio_settings",
    "audio_radio_settings", "audio_media_settings", "audio_speak_settings"
  ].forEach((id) => hide(id));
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

  // Dark / Light Mode Umschalter
  const themeBtn = $("theme_toggle");
  const applyTheme = (mode) => {
    const isLight = mode === "light";
    document.body.classList.toggle("light-mode", isLight);
    if (themeBtn) themeBtn.textContent = isLight ? "🌙 Dunkel" : "☀️ Hell";
  };

  applyTheme(localStorage.getItem("espnode_theme") || "dark");

  themeBtn?.addEventListener("click", () => {
    const next = document.body.classList.contains("light-mode") ? "dark" : "light";
    localStorage.setItem("espnode_theme", next);
    applyTheme(next);
  });

  // Konsolen-Tabs
  $("console_tab1")?.addEventListener("click", () => {
    show_tab1();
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

  // Befehl per Enter-Taste in der Konsole absenden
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

  // Audio-Modus Buttons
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

  // Senderliste auswählen
  $("audio_radio_sel")?.addEventListener("change", (e) => {
    do_cmd("audio_radio_sel_stn", e.target.value);
  });

  // Unterbereiche in den Einstellungen ein-/ausblenden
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

  // Startansicht aktivieren
  switch_main();
});
