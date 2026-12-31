#pragma once

#include <pgmspace.h>

static const char WEB_UI_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32-C3 SPI Display Tester</title>
<style>
:root{--bg:#0f172a;--card:#1e293b;--border:#334155;--fg:#f1f5f9;--muted:#94a3b8;--accent:#38bdf8;--ok:#34d399;--warn:#f59e0b;--danger:#ef4444}
*{box-sizing:border-box}
body{margin:0;padding:14px;font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;background:var(--bg);color:var(--fg);line-height:1.4}
.wrap{max-width:760px;margin:0 auto;display:grid;gap:14px}
header{display:flex;flex-wrap:wrap;justify-content:space-between;align-items:center;gap:8px;padding-bottom:6px;border-bottom:1px solid var(--border)}
h1{margin:0;font-size:1.2rem;font-weight:700}
h2{margin:0 0 10px;font-size:1rem;color:var(--accent)}
.pill{font-size:.78rem;padding:4px 10px;border-radius:999px;background:#0b1220;border:1px solid var(--border);color:var(--muted)}
.pill.ok{border-color:var(--ok);color:var(--ok)}
.pill.warn{border-color:var(--warn);color:var(--warn)}
.card{background:var(--card);border:1px solid var(--border);border-radius:10px;padding:14px}
.row{display:flex;flex-wrap:wrap;gap:8px;align-items:center}
.grid2{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:10px}
.grid3{display:grid;grid-template-columns:repeat(auto-fit,minmax(115px,1fr));gap:8px}
label{display:flex;flex-direction:column;gap:4px;font-size:.82rem;color:var(--muted)}
label.chk{flex-direction:row;align-items:center;gap:8px;color:var(--fg);cursor:pointer;margin-top:4px}
select,input[type=number],input[type=text],input[type=password]{width:100%;padding:8px 10px;border-radius:7px;border:1px solid var(--border);background:#0f172a;color:var(--fg);font-size:.9rem}
input[type=range]{width:100%;accent-color:var(--accent)}
button{padding:9px 12px;border-radius:7px;border:1px solid var(--border);background:#0f172a;color:var(--fg);font-size:.86rem;font-weight:600;cursor:pointer;transition:.12s}
button:hover{border-color:var(--accent)}
button.primary{background:var(--accent);border-color:var(--accent);color:#082f49}
button.warn{background:#451a03;border-color:var(--warn);color:#fde68a}
button.danger{background:#450a0a;border-color:var(--danger);color:#fecaca}
button.active{background:#0c4a6e;border-color:var(--accent);color:#e0f2fe}
details{margin-top:10px;border-top:1px solid var(--border);padding-top:10px}
summary{cursor:pointer;font-size:.86rem;color:var(--muted);font-weight:600;user-select:none}
.swatches{display:flex;flex-wrap:wrap;gap:6px;margin-top:8px;align-items:center}
.sw{width:30px;height:30px;border-radius:6px;border:2px solid var(--border);padding:0}
.toast{position:fixed;bottom:14px;right:14px;background:#020617;border:1px solid var(--accent);padding:10px 14px;border-radius:8px;font-size:.84rem;display:none;max-width:90vw;z-index:20}
.mono{font-family:ui-monospace,SFMono-Regular,Menlo,monospace;font-size:.8rem;color:#cbd5e1;background:#0b1220;padding:8px 10px;border-radius:7px;margin-top:8px;display:none;white-space:pre-wrap}
.dirty-note{font-size:.78rem;color:var(--warn);display:none}
</style>
</head>
<body>
<div class="wrap">
  <header>
    <h1>SPI Display Viewing-Angle Tester</h1>
    <div class="row">
      <span id="dispPill" class="pill">Loading...</span>
      <span id="wifiPill" class="pill">WiFi...</span>
    </div>
  </header>

  <section class="card">
    <h2>1. Display Setup</h2>
    <div class="row" style="margin-bottom:10px">
      <label style="flex:1;min-width:220px">Module Preset
        <select id="presetSel"></select>
      </label>
    </div>
    <div class="row">
      <button id="btnInit" class="primary" onclick="initDisplay()">Initialize Display</button>
      <button class="warn" onclick="enterStandby()">Safe Swap (Hi-Z)</button>
      <button onclick="hardReset()">HW Reset</button>
      <button onclick="probeSpi()">Probe SPI ID</button>
    </div>
    <div id="probeOut" class="mono"></div>

    <div class="grid2" style="margin-top:12px">
      <div>
        <div style="font-size:.82rem;color:var(--muted);margin-bottom:4px">Rotation (Check 6h/12h TN Axis)</div>
        <div class="row">
          <button id="rot0" onclick="setRot(0)">0&deg;</button>
          <button id="rot1" onclick="setRot(1)">90&deg;</button>
          <button id="rot2" onclick="setRot(2)">180&deg;</button>
          <button id="rot3" onclick="setRot(3)">270&deg;</button>
        </div>
      </div>
      <div>
        <div style="font-size:.82rem;color:var(--muted);margin-bottom:4px">Quick Color Fixes (Live)</div>
        <div class="row">
          <button id="btnInvert" onclick="toggleInvert()">Invert: OFF</button>
          <button id="btnRgb" onclick="toggleRgb()">Order: BGR</button>
        </div>
      </div>
    </div>

    <div style="margin-top:12px">
      <div style="font-size:.82rem;color:var(--muted);margin-bottom:4px">Backlight PWM: <b id="blVal">80%</b></div>
      <input id="blSlider" type="range" min="0" max="100" value="80" oninput="onBlInput(this.value)">
    </div>

    <details>
      <summary>Advanced Panel &amp; Bus Overrides <span id="dirtyBadge" class="dirty-note"> (unapplied edits)</span></summary>
      <div class="grid2" style="margin-top:10px">
        <label>Controller
          <select id="ctrl" onchange="onAdvChange(true)">
            <option value="ST7789">ST7789</option>
            <option value="ILI9341">ILI9341</option>
            <option value="ILI9342">ILI9342</option>
            <option value="ST7735S">ST7735S</option>
            <option value="ILI9163">ILI9163</option>
            <option value="ILI9488">ILI9488</option>
          </select>
        </label>
        <label>SPI Frequency
          <select id="freq" onchange="onAdvChange(true)">
            <option value="10000000">10 MHz (Long wires)</option>
            <option value="20000000" selected>20 MHz (Balanced)</option>
            <option value="40000000">40 MHz (Fast)</option>
          </select>
        </label>
        <label>Width (px)<input id="w" type="number" min="32" max="480" value="240" oninput="markDirty()" onchange="onAdvChange(true)"></label>
        <label>Height (px)<input id="h" type="number" min="32" max="480" value="240" oninput="markDirty()" onchange="onAdvChange(true)"></label>
        <label>Offset X<input id="ox" type="number" min="-128" max="256" value="0" oninput="markDirty()" onchange="onAdvChange(true)"></label>
        <label>Offset Y<input id="oy" type="number" min="-128" max="256" value="0" oninput="markDirty()" onchange="onAdvChange(true)"></label>
      </div>
      <div class="grid2" style="margin-top:8px">
        <label class="chk"><input id="inv" type="checkbox" onchange="onInvertCheckbox()">Invert Colors (IPS)</label>
        <label class="chk"><input id="rgb" type="checkbox" onchange="onAdvChange(true)">RGB Order (off = BGR)</label>
        <label class="chk"><input id="cs" type="checkbox" checked onchange="onAdvChange(true)">CS Pin Enabled (off = Mode 3)</label>
        <label class="chk"><input id="miso" type="checkbox" checked onchange="onAdvChange(true)">Use MISO (GPIO1)</label>
        <label class="chk"><input id="blinv" type="checkbox" onchange="onAdvChange(true)">Invert Backlight PWM</label>
      </div>
      <div class="row" style="margin-top:10px">
        <button class="primary" onclick="initDisplay()">Apply Overrides</button>
      </div>
    </details>
  </section>

  <section class="card">
    <h2>2. Viewing-Angle Test Patterns</h2>
    <div class="grid3">
      <button id="pat_dashboard" onclick="setPattern('dashboard')">Viewing Dashboard</button>
      <button id="pat_grayscale" onclick="setPattern('grayscale')">Grayscale &amp; Gamma</button>
      <button id="pat_colors" onclick="setPattern('colors')">Color &amp; Skin Chart</button>
      <button id="pat_text_dark" onclick="setPattern('text_dark')">UI / Text (Dark)</button>
      <button id="pat_text_light" onclick="setPattern('text_light')">UI / Text (Light)</button>
      <button id="pat_solid" onclick="setPattern('solid')">Solid Fill</button>
      <button id="pat_grid" onclick="setPattern('grid')">Pixel &amp; Grid</button>
    </div>

    <div class="swatches">
      <span style="font-size:.82rem;color:var(--muted);margin-right:4px">Solid:</span>
      <button class="sw" style="background:#000000" title="Black (Bleed / IPS glow)" onclick="setSolid('#000000')"></button>
      <button class="sw" style="background:#262626" title="15% Gray" onclick="setSolid('#262626')"></button>
      <button class="sw" style="background:#808080" title="50% Gray (Uniformity)" onclick="setSolid('#808080')"></button>
      <button class="sw" style="background:#ffffff" title="White" onclick="setSolid('#ffffff')"></button>
      <button class="sw" style="background:#ff0000" title="Red" onclick="setSolid('#ff0000')"></button>
      <button class="sw" style="background:#00ff00" title="Green" onclick="setSolid('#00ff00')"></button>
      <button class="sw" style="background:#0000ff" title="Blue" onclick="setSolid('#0000ff')"></button>
      <input id="solidPicker" type="color" value="#808080" onchange="setSolid(this.value)" style="width:36px;height:30px;padding:0;border:none;background:none;cursor:pointer">
    </div>

    <div class="row" style="margin-top:12px;justify-content:space-between">
      <label class="chk"><input id="overlay" type="checkbox" checked onchange="sendPatternOpts()">Show Info Overlay</label>
      <div class="row">
        <label class="chk"><input id="autocycle" type="checkbox" onchange="sendPatternOpts()">Auto-Cycle</label>
        <input id="cycleSec" type="number" min="2" max="60" value="5" style="width:64px" onchange="sendPatternOpts()">
        <span style="font-size:.8rem;color:var(--muted)">sec</span>
      </div>
    </div>
  </section>

  <section class="card">
    <details>
      <summary>3. WiFi Settings</summary>
      <div class="grid2" style="margin-top:10px">
        <label>WiFi SSID<input id="wifiSsid" type="text" placeholder="Your network name"></label>
        <label>WiFi Password<input id="wifiPass" type="password" placeholder="Password"></label>
      </div>
      <div class="row" style="margin-top:10px">
        <button class="primary" onclick="saveWifi()">Save &amp; Reboot</button>
        <button class="danger" onclick="clearWifi()">Clear WiFi (AP Mode)</button>
      </div>
    </details>
  </section>
</div>
<div id="toast" class="toast"></div>

<script>
let presets = [];
let curState = { pattern: 'dashboard', solid: '#808080', rotation: 0, initialized: false, invert: false, rgb_order: false };
let formDirty = false;
let blTimer = null;

const $ = id => document.getElementById(id);

function toast(msg) {
  const t = $('toast');
  t.textContent = msg;
  t.style.display = 'block';
  clearTimeout(t._tm);
  t._tm = setTimeout(() => t.style.display = 'none', 2800);
}

function setDirty(d) {
  formDirty = d;
  $('dirtyBadge').style.display = d ? 'inline' : 'none';
}

function markDirty() {
  setDirty(true);
}

async function api(url, method = 'GET', body = null) {
  const opts = { method, headers: {} };
  if (body !== null) {
    opts.headers['Content-Type'] = 'application/json';
    opts.body = JSON.stringify(body);
  }
  const r = await fetch(url, opts);
  return r.json();
}

function applyPreset(id) {
  const p = presets.find(x => x.id === id);
  if (!p) return;
  $('ctrl').value = p.controller;
  $('w').value = p.width;
  $('h').value = p.height;
  $('ox').value = p.offset_x;
  $('oy').value = p.offset_y;
  $('inv').checked = p.invert;
  $('rgb').checked = p.rgb_order;
  $('cs').checked = p.cs_enabled;
  $('freq').value = String(p.spi_freq_hz);
  setDirty(true);
  if (curState.initialized) {
    initDisplay();
  } else {
    toast('Preset loaded — click Initialize Display');
  }
}

function syncUI(st, syncForm = false) {
  curState.pattern = st.pattern.type;
  curState.solid = st.pattern.solid;
  curState.rotation = st.display.rotation;
  curState.initialized = st.display.initialized;
  curState.invert = st.display.invert;
  curState.rgb_order = st.display.rgb_order;

  const dp = $('dispPill');
  if (st.display.standby) {
    dp.textContent = 'Standby (Hi-Z)';
    dp.className = 'pill warn';
  } else if (st.display.initialized) {
    dp.textContent = `${st.display.controller} ${st.display.width}x${st.display.height}`;
    dp.className = 'pill ok';
  } else {
    dp.textContent = 'Not Initialized';
    dp.className = 'pill';
  }

  const wp = $('wifiPill');
  wp.textContent = st.wifi.ap_mode
    ? `AP: ${st.wifi.ssid} (${st.wifi.ip})`
    : `${st.wifi.ssid} (${st.wifi.ip}, ${st.wifi.rssi} dBm)`;
  wp.className = st.wifi.ap_mode ? 'pill warn' : 'pill ok';

  // Quick live toggles always reflect active display state
  $('btnInvert').textContent = 'Invert: ' + (st.display.invert ? 'ON' : 'OFF');
  $('btnInvert').className = st.display.invert ? 'active' : '';
  $('btnRgb').textContent = 'Order: ' + (st.display.rgb_order ? 'RGB' : 'BGR');
  $('btnRgb').className = st.display.rgb_order ? 'active' : '';

  // Only overwrite Advanced form fields when explicitly requested (boot / after init)
  if (syncForm && !formDirty) {
    $('ctrl').value = st.display.controller;
    $('w').value = st.display.width;
    $('h').value = st.display.height;
    $('ox').value = st.display.offset_x;
    $('oy').value = st.display.offset_y;
    $('inv').checked = st.display.invert;
    $('rgb').checked = st.display.rgb_order;
    $('cs').checked = st.display.cs_enabled;
    $('miso').checked = st.display.use_miso;
    $('blinv').checked = st.display.bl_invert;
    $('freq').value = String(st.display.spi_freq_hz);
  }

  $('blSlider').value = st.display.brightness;
  $('blVal').textContent = st.display.brightness + '%';

  for (let i = 0; i < 4; i++) {
    $('rot' + i).className = (i === st.display.rotation) ? 'active' : '';
  }

  ['dashboard','grayscale','colors','text_dark','text_light','solid','grid'].forEach(k => {
    $('pat_' + k).className = (k === st.pattern.type) ? 'active' : '';
  });

  $('solidPicker').value = st.pattern.solid;
  $('overlay').checked = st.pattern.show_overlay;
  $('autocycle').checked = st.pattern.auto_cycle;
  $('cycleSec').value = st.pattern.cycle_sec;
}

async function initDisplay() {
  const payload = {
    controller: $('ctrl').value,
    width: parseInt($('w').value, 10),
    height: parseInt($('h').value, 10),
    offset_x: parseInt($('ox').value, 10),
    offset_y: parseInt($('oy').value, 10),
    rotation: curState.rotation,
    invert: $('inv').checked,
    rgb_order: $('rgb').checked,
    cs_enabled: $('cs').checked,
    use_miso: $('miso').checked,
    bl_invert: $('blinv').checked,
    spi_freq_hz: parseInt($('freq').value, 10),
    brightness: parseInt($('blSlider').value, 10),
  };
  setDirty(false);
  const res = await api('/api/init', 'POST', payload);
  if (res.status) syncUI(res.status, true);
  toast(res.ok ? 'Display initialized!' : 'Init failed!');
}

async function toggleInvert() {
  const next = !curState.invert;
  $('inv').checked = next;
  if (curState.initialized) {
    const res = await api('/api/invert', 'POST', { invert: next });
    if (res.status) syncUI(res.status, false);
    toast('Invert Colors: ' + (next ? 'ON' : 'OFF'));
  } else {
    curState.invert = next;
    $('btnInvert').textContent = 'Invert: ' + (next ? 'ON' : 'OFF');
    $('btnInvert').className = next ? 'active' : '';
    setDirty(true);
  }
}

async function onInvertCheckbox() {
  const next = $('inv').checked;
  if (curState.initialized) {
    const res = await api('/api/invert', 'POST', { invert: next });
    if (res.status) syncUI(res.status, false);
    toast('Invert Colors: ' + (next ? 'ON' : 'OFF'));
  } else {
    curState.invert = next;
    $('btnInvert').textContent = 'Invert: ' + (next ? 'ON' : 'OFF');
    $('btnInvert').className = next ? 'active' : '';
    setDirty(true);
  }
}

async function toggleRgb() {
  const next = !curState.rgb_order;
  $('rgb').checked = next;
  if (curState.initialized) {
    await initDisplay();
  } else {
    curState.rgb_order = next;
    $('btnRgb').textContent = 'Order: ' + (next ? 'RGB' : 'BGR');
    $('btnRgb').className = next ? 'active' : '';
    setDirty(true);
  }
}

function onAdvChange(autoApply) {
  setDirty(true);
  if (autoApply && curState.initialized) {
    initDisplay();
  }
}

async function enterStandby() {
  const res = await api('/api/standby', 'POST', {});
  if (res.status) syncUI(res.status, false);
  toast('SPI released & pins Hi-Z. Safe to swap display.');
}

async function hardReset() {
  const res = await api('/api/reset', 'POST', {});
  if (res.status) syncUI(res.status, false);
  toast(res.ok ? 'Hardware reset complete.' : 'Reset failed.');
}

async function probeSpi() {
  const out = $('probeOut');
  out.style.display = 'block';
  out.textContent = 'Probing SPI (0x04 / 0xD3)...';
  const res = await api('/api/probe');
  out.textContent = `0x04 (RDDID): ${res.reg04}\n0xD3 (ID4):   ${res.regd3}\nGuess:        ${res.guess}\nNote:         ${res.note}`;
}

async function setRot(r) {
  curState.rotation = r;
  const res = await api('/api/rotation', 'POST', { rotation: r });
  if (res.status) syncUI(res.status, false);
}

function onBlInput(val) {
  $('blVal').textContent = val + '%';
  clearTimeout(blTimer);
  blTimer = setTimeout(() => {
    api('/api/backlight', 'POST', { brightness: parseInt(val, 10) });
  }, 60);
}

async function setPattern(p) {
  curState.pattern = p;
  await sendPatternOpts();
}

async function setSolid(hex) {
  curState.pattern = 'solid';
  curState.solid = hex;
  $('solidPicker').value = hex;
  await sendPatternOpts();
}

async function sendPatternOpts() {
  const res = await api('/api/pattern', 'POST', {
    type: curState.pattern,
    solid: curState.solid,
    show_overlay: $('overlay').checked,
    auto_cycle: $('autocycle').checked,
    cycle_sec: parseInt($('cycleSec').value, 10) || 5,
  });
  if (res.status) syncUI(res.status, false);
}

async function saveWifi() {
  const ssid = $('wifiSsid').value.trim();
  const password = $('wifiPass').value;
  if (!ssid) { toast('Enter an SSID first.'); return; }
  await api('/api/wifi', 'POST', { action: 'save', ssid, password });
  toast('WiFi saved! Rebooting...');
}

async function clearWifi() {
  if (!confirm('Clear saved WiFi and reboot into AP mode?')) return;
  await api('/api/wifi', 'POST', { action: 'clear' });
  toast('WiFi cleared! Rebooting into AP mode...');
}

async function boot() {
  const pData = await api('/api/presets');
  presets = pData.presets || [];
  const sel = $('presetSel');
  sel.innerHTML = '<option value="">-- Select Preset to Load --</option>';
  presets.forEach(p => {
    const o = document.createElement('option');
    o.value = p.id;
    o.textContent = p.name;
    sel.appendChild(o);
  });
  sel.onchange = () => applyPreset(sel.value);

  const st = await api('/api/status');
  syncUI(st, true);
}

boot().catch(() => toast('Failed to connect to tester API'));
</script>
</body>
</html>
)rawliteral";
