// ---------------------------------------------------------------------------
// web_dashboard.h
// Painel web embutido no firmware (HTML + CSS + JavaScript) servido pelo
// WebServer do ESP32 na porta 80. Este arquivo contém apenas o recurso
// estático do painel; toda a lógica de controle está em Analisador.ino.
// ---------------------------------------------------------------------------
#ifndef WEB_DASHBOARD_H
#define WEB_DASHBOARD_H

#include <pgmspace.h>

static const char webHTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32 Protetor de Tensão</title>
<style>
*{margin:0;padding:0;box-sizing:border-box}
body{font-family:Inter,Arial,sans-serif;background:#07101f;color:#e2ebf8;min-height:100vh}
.header{display:flex;justify-content:space-between;align-items:center;padding:14px 20px;background:#0b172b;border-bottom:1px solid #1a3558;flex-wrap:wrap;gap:10px}
.header h1{font-size:1.1rem;font-weight:600}
.header p{font-size:.75rem;color:#8ea4be}
.badges{display:flex;gap:8px;flex-wrap:wrap}
.badge{font-size:.7rem;padding:3px 10px;border-radius:20px;background:#0f1f3a;border:1px solid #1a3558;color:#8ea4be}
.badge.ok{border-color:#00e676;color:#00e676}
.badge.err{border-color:#ff1744;color:#ff1744}
.tabs{display:flex;overflow-x:auto;background:#0b172b;border-bottom:1px solid #1a3558}
.tab{padding:11px 18px;border:none;background:transparent;color:#8ea4be;font-size:.82rem;cursor:pointer;border-bottom:2px solid transparent;white-space:nowrap}
.tab.active{color:#00d4ff;border-bottom-color:#00d4ff;background:rgba(0,212,255,.06)}
main{padding:16px;max-width:1300px;margin:0 auto}
.section{display:none}.section.active{display:block;animation:fi .3s ease}
@keyframes fi{from{opacity:0;transform:translateY(6px)}to{opacity:1;transform:translateY(0)}}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(155px,1fr));gap:10px;margin-bottom:16px}
.card{background:#0f1f3a;border:1px solid #1a3558;border-radius:10px;padding:14px;text-align:center;transition:border-color .2s}
.card:hover{border-color:#2a5a8a}
.card .lbl{font-size:.65rem;color:#4a6a8a;text-transform:uppercase;letter-spacing:.08em;margin-bottom:4px}
.card .val{font-size:1.5rem;font-weight:700;color:#00d4ff;font-variant-numeric:tabular-nums}
.card .unit{font-size:.65rem;color:#8ea4be;margin-top:2px}
.bar-wrap{margin-bottom:10px}
.bar-hdr{display:flex;justify-content:space-between;font-size:.75rem;color:#8ea4be;margin-bottom:3px}
.bar{height:7px;background:#0a1527;border-radius:4px;overflow:hidden}
.bar-fill{height:100%;border-radius:4px;transition:width .5s,background .3s}
.info-row{display:flex;gap:16px;flex-wrap:wrap;font-size:.78rem;color:#8ea4be;margin-bottom:14px}
.info-row b{color:#e2ebf8}
.status-row{display:flex;gap:10px;flex-wrap:wrap;margin-bottom:16px}
.status-card{flex:1;min-width:140px;background:#0f1f3a;border:1px solid #1a3558;border-radius:8px;padding:10px 14px;display:flex;justify-content:space-between;align-items:center}
.status-card .slbl{font-size:.75rem;color:#8ea4be}
.status-card .sval{font-weight:700;font-size:.9rem}
.chart-box{background:linear-gradient(180deg,#102342,#0b172b);border:1px solid #1a3558;border-radius:14px;padding:14px;margin-bottom:14px;position:relative;box-shadow:0 10px 30px rgba(0,0,0,.18)}
.chart-head{display:flex;justify-content:space-between;align-items:center;gap:8px;margin-bottom:8px;flex-wrap:wrap}
.chart-title{font-size:.86rem;color:#e2ebf8;font-weight:700;display:flex;align-items:center;gap:8px}
.chart-sub{font-size:.66rem;color:#4a6a8a;margin-left:4px;font-weight:500}
.chart-tools{display:flex;align-items:center;gap:6px;flex-wrap:wrap}
.chart-pill{font-size:.65rem;border:1px solid #1a3558;background:#07101f;color:#8ea4be;border-radius:20px;padding:4px 8px}
.chart-btn{font-size:.66rem;border:1px solid #1a3558;background:#0f1f3a;color:#8ea4be;border-radius:7px;padding:5px 9px;cursor:pointer}
.chart-btn:hover{border-color:#00d4ff;color:#00d4ff}
.legend{display:flex;gap:8px;flex-wrap:wrap;margin:4px 0 8px;font-size:.64rem;color:#8ea4be}
.legend span{display:flex;align-items:center;gap:4px}.dot{width:8px;height:8px;border-radius:50%;display:inline-block}.d-ok{background:#00d4ff}.d-under{background:#ff9100}.d-over{background:#ff1744}.d-off{background:#8ea4be}
canvas{width:100%;display:block;touch-action:none;cursor:crosshair;border-radius:10px;background:#07101f}
.chart-tip{position:fixed;z-index:50;pointer-events:none;background:#07101f;border:1px solid #00d4ff;color:#e2ebf8;border-radius:8px;padding:7px 9px;font-size:.7rem;box-shadow:0 10px 25px rgba(0,0,0,.35);display:none;white-space:nowrap}

h2{font-size:1rem;margin-bottom:14px;font-weight:600}
h3{font-size:.9rem;margin:16px 0 10px;font-weight:500}
.form-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:16px;margin-bottom:20px;align-items:start}
@media(max-width:700px){.form-grid{grid-template-columns:1fr}}
.fg{display:flex;flex-direction:column;gap:6px;background:#0f1f3a;border:1px solid #1a3558;border-radius:10px;padding:14px;min-height:110px}
.fg label{font-size:.7rem;color:#8ea4be;text-transform:uppercase;letter-spacing:.08em;font-weight:600}
.fg input,.fg select{padding:10px 12px;background:#0a1527;border:1px solid #1a3558;border-radius:8px;color:#e2ebf8;font-size:1rem;font-weight:600;text-align:center;width:100%;box-sizing:border-box}
.fg input:focus,.fg select:focus{outline:none;border-color:#00d4ff;box-shadow:0 0 5px rgba(0,212,255,.3)}
.fg small{color:#4a6a8a;font-size:.65rem}
.actions{display:flex;gap:8px;flex-wrap:wrap;margin-top:8px}
.btn{padding:9px 22px;border:none;border-radius:7px;font-weight:600;font-size:.82rem;cursor:pointer;transition:opacity .2s}
.btn:hover{opacity:.85}
.btn-p{background:#00d4ff;color:#07101f}
.btn-w{background:#ff9100;color:#000}
.btn-d{background:#ff1744;color:#fff}
.btn-s{background:#00e676;color:#000}
.logs-hdr{display:flex;justify-content:space-between;align-items:center;margin-bottom:10px}
.btn-sm{padding:5px 12px;background:#0f1f3a;color:#8ea4be;border:1px solid #1a3558;border-radius:6px;font-size:.72rem;cursor:pointer}
.tbl-wrap{overflow-x:auto;border:1px solid #1a3558;border-radius:10px;background:#0f1f3a}
table{width:100%;border-collapse:collapse;font-size:.78rem}
th{padding:9px 13px;text-align:left;background:#0b172b;color:#4a6a8a;font-weight:600;text-transform:uppercase;font-size:.65rem;border-bottom:1px solid #1a3558}
td{padding:7px 13px;border-bottom:1px solid rgba(26,53,88,.4);color:#8ea4be}
tr:hover td{background:rgba(0,212,255,.03)}
.si{color:#00e676}.sw{color:#ff9100}.se{color:#ff1744}
.sys-grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(240px,1fr));gap:8px}
.sys-item{background:#0f1f3a;border:1px solid #1a3558;border-radius:8px;padding:10px 14px;display:flex;justify-content:space-between}
.sys-item .k{color:#4a6a8a;font-size:.78rem}
.sys-item .v{color:#e2ebf8;font-weight:600;font-size:.82rem}
.wifi-card{background:#0f1f3a;border:1px solid #1a3558;border-radius:10px;padding:16px;margin-bottom:16px}
.wifi-card h3{font-size:.9rem;margin-bottom:12px;color:#00d4ff}
.wifi-status{display:flex;align-items:center;gap:12px;margin-bottom:16px;padding:10px;background:#0a1527;border-radius:8px}
.wifi-status .status-badge{padding:4px 12px;border-radius:20px;font-size:.75rem;font-weight:600}
.wifi-status .connected{background:#00e67620;color:#00e676;border:1px solid #00e676}
.wifi-status .disconnected{background:#ff174420;color:#ff1744;border:1px solid #ff1744}
.scan-result{max-height:200px;overflow-y:auto;margin-bottom:16px;border:1px solid #1a3558;border-radius:8px}
.scan-item{padding:8px 12px;border-bottom:1px solid #1a3558;cursor:pointer;display:flex;justify-content:space-between;align-items:center}
.scan-item:hover{background:#0b172b}
.scan-item .ssid{font-weight:600}
.scan-item .signal{font-size:.7rem;color:#8ea4be}
footer{display:flex;justify-content:space-between;padding:10px 20px;border-top:1px solid #1a3558;font-size:.68rem;color:#4a6a8a;flex-wrap:wrap;gap:6px}
hr{border:none;border-top:1px solid #1a3558;margin:16px 0}
::-webkit-scrollbar{width:5px;height:5px}
::-webkit-scrollbar-track{background:#07101f}
::-webkit-scrollbar-thumb{background:#1a3558;border-radius:3px}
</style>
</head>
<body>
<div id="app">
<header class="header">
  <div>
    <h1>ESP32 Protetor de Tensão</h1>
    <p>Monitoramento e Proteção Elétrica — 1 Fase</p>
  </div>
  <div class="badges">
    <span class="badge" id="wifiBadge">WiFi: --</span>
    <span class="badge" id="uptimeBadge">Uptime: --</span>
  </div>
</header>
<nav class="tabs">
  <button class="tab active" onclick="showTab('dashboard',this)">Dashboard</button>
  <button class="tab" onclick="showTab('protection',this)">Proteções</button>
  <button class="tab" onclick="showTab('wifi',this)">WiFi</button>
  <button class="tab" onclick="showTab('logs',this)">Logs</button>
  <button class="tab" onclick="showTab('system',this)">Sistema</button>
</nav>
<main>
<div class="section active" id="s-dashboard">
  <div class="grid">
    <div class="card"><div class="lbl">Tensão</div><div class="val" id="m_v">--</div><div class="unit">Volts</div></div>
    <div class="card"><div class="lbl">Corrente</div><div class="val" id="m_i">--</div><div class="unit">Amperes</div></div>
    <div class="card"><div class="lbl">Frequência</div><div class="val" id="m_f">--</div><div class="unit">Hz</div></div>
    <div class="card"><div class="lbl">Potência</div><div class="val" id="m_p">--</div><div class="unit">Watts</div></div>
    <div class="card"><div class="lbl">Energia</div><div class="val" id="m_e">--</div><div class="unit">kWh</div></div>
    <div class="card"><div class="lbl">Fator Potência</div><div class="val" id="m_pf">--</div><div class="unit">cos(φ)</div></div>
  </div>
  <div class="bar-wrap">
    <div class="bar-hdr"><span>Qualidade da Rede</span><span id="qv">--%</span></div>
    <div class="bar"><div class="bar-fill" id="qf"></div></div>
  </div>
  <div class="info-row">
    <span>Tensão Mín: <b id="min_v">--</b> V</span>
    <span>Tensão Máx: <b id="max_v">--</b> V</span>
    <span>Corrente Pico: <b id="max_i">--</b> A</span>
    <span>Temperatura: <b id="temp">--</b> °C</span>
  </div>
  <div class="status-row">
    <div class="status-card" id="sc_relay"><span class="slbl">Relé Principal</span><span class="sval" id="relay_val">--</span></div>
    <div class="status-card" id="sc_cond"><span class="slbl">Condição</span><span class="sval" id="cond_val">--</span></div>
    <div class="status-card" id="sc_sensor"><span class="slbl">Sensor PZEM</span><span class="sval" id="sensor_val">--</span></div>
  </div>
  <div class="chart-box">
    <div class="chart-head">
      <div class="chart-title">📈 Tensão <span class="chart-sub">histórico real do ESP32</span></div>
      <div class="chart-tools">
        <span class="chart-pill" id="vRangeLbl">--</span>
        <select class="chart-btn" id="daySelect" onchange="onDayChange(this.value)"><option value="">Hoje / ao vivo</option></select>
        <button class="chart-btn" onclick="fetchHistory(document.getElementById('daySelect').value)">Atualizar</button>
        <button class="chart-btn" onclick="toggleLive()" id="liveBtn">Pausar</button>
      </div>
    </div>
    <div class="legend"><span><i class="dot d-ok"></i>Normal</span><span><i class="dot d-under"></i>Subtensão</span><span><i class="dot d-over"></i>Crítico</span><span><i class="dot d-off"></i>Falha/zero</span></div>
    <canvas id="cvV" height="190"></canvas>
  </div>
  <div class="chart-box">
    <div class="chart-head">
      <div class="chart-title">⚡ Corrente <span class="chart-sub">pico, limite e histórico</span></div>
      <div class="chart-tools"><span class="chart-pill" id="iRangeLbl">--</span></div>
    </div>
    <div class="legend"><span><i class="dot d-ok" style="background:#00e676"></i>Corrente</span><span><i class="dot d-over"></i>Acima do limite</span></div>
    <canvas id="cvI" height="190"></canvas>
  </div>
  <div id="chartTip" class="chart-tip"></div>
</div>

<div class="section" id="s-protection">
  <h2>⚙️ Configurações de Proteção</h2>
  <div class="form-grid">
    <div class="fg"><label>📉 TENSÃO MÍNIMA (V)</label><input type="number" id="c_uv" step="5" min="50" max="300" placeholder="190"><small>Múltiplo de 5</small></div>
    <div class="fg"><label>📈 TENSÃO MÁXIMA (V)</label><input type="number" id="c_ov" step="5" min="50" max="300" placeholder="235"><small>Múltiplo de 5</small></div>
    <div class="fg"><label>⏱️ DELAY RELIGAR (MIN)</label><input type="number" id="c_rd" step="0.5" min="0.5" placeholder="0.5"><small>Tempo de espera</small></div>
  </div>
  <div style="display:flex;gap:10px;margin-top:5px;"><button class="btn btn-p" onclick="saveConfig()" style="flex:1;">💾 Salvar Proteções</button></div>
  <hr style="margin:25px 0 20px 0;">
  <h3>🎮 Comandos do Sistema</h3>
  <div style="display:flex;gap:12px;flex-wrap:wrap;"><button class="btn btn-d" onclick="doRestart()" style="flex:1;">🔁 Reiniciar ESP32</button></div>
</div>

<div class="section" id="s-wifi">
  <div class="wifi-card">
    <h3>📡 Status da Rede</h3>
    <div class="wifi-status"><div class="status-badge disconnected" id="wifiStatusBadge">Desconectado</div><span id="wifiSsid">--</span><span id="wifiIp">--</span></div>
    <h3>🔍 Configurar Rede</h3>
    <div class="form-grid" style="grid-template-columns:1fr 1fr;">
      <div class="fg"><label>SSID</label><input type="text" id="w_ssid" placeholder="Nome da rede"></div>
      <div class="fg"><label>Senha</label><input type="password" id="w_pass" placeholder="Senha"></div>
    </div>
    <div class="actions">
      <button class="btn btn-p" onclick="saveWifi()">💾 Salvar e Conectar</button>
      <button class="btn btn-s" onclick="scanWifi()">📡 Escanear Redes</button>
      <button class="btn btn-d" onclick="resetToAPMode()">⚠️ Resetar para AP Mode</button>
    </div>
    <div id="scanResults" style="display:none;margin-top:16px"><h3>📶 Redes Encontradas</h3><div class="scan-result" id="networkList"></div></div>
  </div>
</div>

<div class="section" id="s-logs">
  <div class="logs-hdr">
    <h2>Eventos do Sistema</h2>
    <div style="display:flex;gap:8px;"><button class="btn-sm" onclick="fetchLogs()">🔄 Atualizar</button><button class="btn-sm" onclick="limparLogs()" style="color:#ff1744;border-color:#ff1744;">🗑️ Limpar Logs</button></div>
  </div>
  <div class="tbl-wrap">
    <table><thead><tr><th width="25%">Tempo</th><th width="15%">Tipo</th><th width="60%">Mensagem</th></tr></thead><tbody id="logsTbody"><tr><td colspan="3" style="text-align:center;padding:30px;color:#4a6a8a">Carregando...</td></tr></tbody></table>
  </div>
</div>

<div class="section" id="s-system">
  <h2>Informações do Sistema</h2>
  <div class="sys-grid" id="sysGrid"><p style="color:#4a6a8a">Carregando...</p></div>
</div>
</main>
<footer><span>ESP32 Protetor de Tensão v2.1</span><span id="lastUpdate">Atualizando...</span></footer>
</div>
<script>
const BUF = 240;
const bV = new Array(BUF).fill(0);
const bI = new Array(BUF).fill(0);
const bRelay = new Array(BUF).fill(false);
const bCond = new Array(BUF).fill(3);
const bTs = new Array(BUF).fill(0);
let cfgVMin = 190;
let cfgVMax = 235;
let cfgIMax = 50;
let livePaused = false;
let selectedHistoryDay = '';
let lastChartInfo = {};

function escapeHtml(text) {
  if (!text) return '';
  return String(text)
    .replace(/&/g, '&amp;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;')
    .replace(/'/g, '&#39;');
}

function showTab(id, el) {
  document.querySelectorAll('.section').forEach(s => s.classList.remove('active'));
  document.querySelectorAll('.tab').forEach(t => t.classList.remove('active'));
  document.getElementById('s-' + id).classList.add('active');
  if (el) el.classList.add('active');
  if (id === 'logs') fetchLogs();
  if (id === 'system') fetchSysInfo();
  if (id === 'wifi') fetchWifiStatus();
}

function updateUI(data) {
  document.getElementById('m_v').innerText  = (data.voltage   || 0).toFixed(0);
  document.getElementById('m_i').innerText  = (data.current   || 0).toFixed(2);
  document.getElementById('m_f').innerText  = (data.frequency || 0).toFixed(2);
  document.getElementById('m_p').innerText  = (data.power     || 0).toFixed(1);
  document.getElementById('m_e').innerText  = (data.energy    || 0).toFixed(3);
  document.getElementById('m_pf').innerText = (data.pf        || 0).toFixed(2);

  document.getElementById('min_v').innerText = (data.minVoltage || 0).toFixed(0);
  document.getElementById('max_v').innerText = (data.maxVoltage || 0).toFixed(0);
  document.getElementById('max_i').innerText = (data.maxCurrent || 0).toFixed(2);
  document.getElementById('temp').innerText  = (data.temp       || 0).toFixed(1);

  const quality = Math.min(100, Math.max(0, (data.voltage / 230) * 100));
  document.getElementById('qv').innerText = quality.toFixed(0) + '%';
  const qf = document.getElementById('qf');
  if (qf) {
    qf.style.width = quality + '%';
    qf.style.background = quality > 70 ? '#00e676' : (quality > 40 ? '#ff9100' : '#ff1744');
  }

  const relayEl = document.getElementById('relay_val');
  relayEl.innerText = data.relay ? 'LIGADO' : 'DESLIGADO';
  relayEl.style.color = data.relay ? '#00e676' : '#ff1744';
  document.getElementById('sc_relay').style.borderColor = data.relay ? '#00e676' : '#ff1744';

  const condEl = document.getElementById('cond_val');
  let condText = '', condColor = '';
  switch (data.condition) {
    case 'NORMAL': condText = 'NORMAL'; condColor = '#00e676'; break;
    case 'UNDER': condText = 'SUBTENSÃO'; condColor = '#ff9100'; break;
    case 'OVER': condText = 'SOBRETENSÃO'; condColor = '#ff1744'; break;
    case 'OVERCURRENT': condText = 'SOBRECORRENTE'; condColor = '#ff1744'; break;
    case 'SENSOR_FAIL': condText = 'FALHA SENSOR'; condColor = '#ff1744'; break;
    default: condText = data.condition || '--'; condColor = '#8ea4be';
  }
  condEl.innerText = condText;
  condEl.style.color = condColor;

  const sensorEl = document.getElementById('sensor_val');
  const sensorOk = data.voltage > 0 && data.voltage < 300;
  sensorEl.innerText = sensorOk ? 'OK' : 'FALHA';
  sensorEl.style.color = sensorOk ? '#00e676' : '#ff1744';

  document.getElementById('wifiBadge').innerText = data.wifiConnected ? 'WiFi: OK' : 'WiFi: OFF';
  document.getElementById('wifiBadge').className = 'badge ' + (data.wifiConnected ? 'ok' : 'err');
  document.getElementById('uptimeBadge').innerText = data.uptimeStr || 'Uptime: --';
  document.getElementById('lastUpdate').innerText = new Date().toLocaleTimeString();

  let condCode = 3;
  if (data.condition === 'NORMAL') condCode = 0;
  else if (data.condition === 'UNDER') condCode = 1;
  else if (data.condition === 'OVER') condCode = 2;
  else if (data.condition === 'OVERCURRENT') condCode = 4;

  if (!livePaused && !selectedHistoryDay) {
    bV.push(data.voltage || 0); bV.shift();
    bI.push(data.current || 0); bI.shift();
    bRelay.push(!!data.relay); bRelay.shift();
    bCond.push(condCode); bCond.shift();
    bTs.push(Math.floor(Date.now() / 1000)); bTs.shift();
  }

  drawChart('cvV', bV, 'Tensão (V)', '#00d4ff', 0, 300, bCond);
  drawChart('cvI', bI, 'Corrente (A)', '#00e676', 0, Math.max(10, cfgIMax * 1.4));
}

function formatHora(ts) {
  if (!ts || ts <= 0) return '--:--';
  const d = new Date(ts * 1000);
  return d.toLocaleTimeString('pt-BR', { hour: '2-digit', minute: '2-digit', second: '2-digit' });
}

function chartTimeLabel(idx) {
  return formatHora(bTs[idx]);
}

function drawChart(id, data, label, color, minVal, maxVal, conditionData) {
  const canvas = document.getElementById(id);
  if (!canvas) return;

  const w = Math.max(280, canvas.parentElement.clientWidth - 28);
  const h = 190;
  canvas.width = w;
  canvas.height = h;

  const ctx = canvas.getContext('2d');
  const padL = 38, padR = 12, padT = 12, padB = 26;
  const pw = w - padL - padR;
  const ph = h - padT - padB;

  const mxData = Math.max(...data, 1);
  let mn = minVal !== undefined ? minVal : 0;
  let mx = maxVal !== undefined ? maxVal : mxData * 1.2;

  if (id === 'cvV') {
    mn = 0;
    mx = Math.max(300, cfgVMax + 20, mxData * 1.08);
    const lbl = document.getElementById('vRangeLbl');
    if (lbl) lbl.innerText = 'Limites: ' + cfgVMin.toFixed(0) + '–' + cfgVMax.toFixed(0) + ' V';
  } else if (id === 'cvI') {
    mn = 0;
    mx = Math.max(5, cfgIMax * 1.35, mxData * 1.15);
    const lbl = document.getElementById('iRangeLbl');
    if (lbl) lbl.innerText = 'Máx: ' + cfgIMax.toFixed(1) + ' A';
  }

  const range = mx - mn || 1;
  const xAt = i => padL + (i / (data.length - 1)) * pw;
  const yAt = v => padT + ph - ((v - mn) / range) * ph;

  const gradBg = ctx.createLinearGradient(0, 0, 0, h);
  gradBg.addColorStop(0, '#0d1d36');
  gradBg.addColorStop(1, '#07101f');
  ctx.fillStyle = gradBg;
  ctx.fillRect(0, 0, w, h);

  ctx.font = '10px sans-serif';
  ctx.lineWidth = 1;
  for (let g = 0; g <= 4; g++) {
    const y = padT + (g / 4) * ph;
    const val = mx - (g / 4) * range;
    ctx.strokeStyle = 'rgba(74,106,138,.18)';
    ctx.beginPath();
    ctx.moveTo(padL, y);
    ctx.lineTo(w - padR, y);
    ctx.stroke();
    ctx.fillStyle = '#4a6a8a';
    ctx.textAlign = 'right';
    ctx.fillText(id === 'cvI' ? val.toFixed(1) : val.toFixed(0), padL - 6, y + 3);
  }

  for (let g = 0; g <= 4; g++) {
    const x = padL + (g / 4) * pw;
    ctx.strokeStyle = 'rgba(74,106,138,.12)';
    ctx.beginPath();
    ctx.moveTo(x, padT);
    ctx.lineTo(x, padT + ph);
    ctx.stroke();
    ctx.fillStyle = '#4a6a8a';
    ctx.textAlign = 'center';
    ctx.fillText(chartTimeLabel(Math.round((g / 4) * (data.length - 1))), x, h - 8);
  }

  function drawLimit(value, text, c) {
    if (value < mn || value > mx) return;
    const y = yAt(value);
    ctx.strokeStyle = c;
    ctx.setLineDash([6, 4]);
    ctx.beginPath();
    ctx.moveTo(padL, y);
    ctx.lineTo(w - padR, y);
    ctx.stroke();
    ctx.setLineDash([]);
    ctx.fillStyle = c;
    ctx.textAlign = 'left';
    ctx.fillText(text, padL + 5, y - 4);
  }

  if (id === 'cvV') {
    drawLimit(cfgVMin, 'MIN ' + cfgVMin.toFixed(0) + 'V', '#ff9100');
    drawLimit(cfgVMax, 'MAX ' + cfgVMax.toFixed(0) + 'V', '#ff1744');
  } else if (id === 'cvI') {
    drawLimit(cfgIMax, 'MAX ' + cfgIMax.toFixed(1) + 'A', '#ff1744');
  }

  function segColor(idx) {
    const v = data[idx];
    if (id === 'cvI') return v > cfgIMax ? '#ff1744' : color;
    if (conditionData) {
      const c = conditionData[idx];
      if (c === 1) return '#ff9100';
      if (c === 2 || c === 4) return '#ff1744';
      if (c === 3) return '#8ea4be';
    }
    return color;
  }

  const gradLine = ctx.createLinearGradient(0, padT, 0, padT + ph);
  gradLine.addColorStop(0, id === 'cvI' ? 'rgba(0,230,118,.30)' : 'rgba(0,212,255,.30)');
  gradLine.addColorStop(1, 'rgba(0,0,0,0)');
  ctx.beginPath();
  for (let i = 0; i < data.length; i++) {
    const x = xAt(i), y = yAt(data[i]);
    if (i === 0) ctx.moveTo(x, y);
    else ctx.lineTo(x, y);
  }
  ctx.lineTo(xAt(data.length - 1), padT + ph);
  ctx.lineTo(xAt(0), padT + ph);
  ctx.closePath();
  ctx.fillStyle = gradLine;
  ctx.fill();

  ctx.lineWidth = 2.2;
  ctx.lineJoin = 'round';
  ctx.lineCap = 'round';
  for (let i = 1; i < data.length; i++) {
    ctx.strokeStyle = segColor(i);
    ctx.beginPath();
    ctx.moveTo(xAt(i - 1), yAt(data[i - 1]));
    ctx.lineTo(xAt(i), yAt(data[i]));
    ctx.stroke();
  }

  for (let i = 0; i < data.length; i++) {
    const critical = id === 'cvV'
      ? (data[i] < cfgVMin || data[i] > cfgVMax || data[i] <= 1 || (conditionData && conditionData[i] !== 0))
      : data[i] > cfgIMax;
    if (!critical) continue;
    ctx.fillStyle = segColor(i);
    ctx.beginPath();
    ctx.arc(xAt(i), yAt(data[i]), 2.8, 0, Math.PI * 2);
    ctx.fill();
  }

  const hoverIdx = canvas._hoverIdx;
  if (hoverIdx !== undefined && hoverIdx >= 0 && hoverIdx < data.length) {
    const x = xAt(hoverIdx);
    const y = yAt(data[hoverIdx]);
    ctx.strokeStyle = 'rgba(255,255,255,.45)';
    ctx.setLineDash([3, 3]);
    ctx.beginPath();
    ctx.moveTo(x, padT);
    ctx.lineTo(x, padT + ph);
    ctx.stroke();
    ctx.setLineDash([]);
    ctx.fillStyle = '#fff';
    ctx.beginPath();
    ctx.arc(x, y, 4, 0, Math.PI * 2);
    ctx.fill();
  }

  const last = data[data.length - 1] || 0;
  ctx.textAlign = 'left';
  ctx.fillStyle = '#e2ebf8';
  ctx.font = 'bold 13px sans-serif';
  ctx.fillText(label + ': ' + (id === 'cvI' ? last.toFixed(2) : last.toFixed(0)), padL + 5, 16);

  lastChartInfo[id] = { mn, mx, padL, padR, padT, padB, pw, ph, w, h };
}

function toggleLive() {
  if (selectedHistoryDay) {
    selectedHistoryDay = '';
    const sel = document.getElementById('daySelect');
    if (sel) sel.value = '';
    livePaused = false;
    fetchHistory();
  } else {
    livePaused = !livePaused;
  }
  const b = document.getElementById('liveBtn');
  if (b) b.innerText = livePaused ? 'Continuar' : 'Pausar';
}

function setupChartInteraction(id, dataRef, unit, condRef) {
  const canvas = document.getElementById(id);
  const tip = document.getElementById('chartTip');
  if (!canvas || !tip) return;

  function move(ev) {
    const rect = canvas.getBoundingClientRect();
    const clientX = ev.touches ? ev.touches[0].clientX : ev.clientX;
    const x = clientX - rect.left;
    const info = lastChartInfo[id];
    if (!info) return;

    let idx = Math.round(((x - info.padL) / info.pw) * (BUF - 1));
    idx = Math.max(0, Math.min(BUF - 1, idx));
    canvas._hoverIdx = idx;

    const val = dataRef[idx] || 0;
    let status = 'Normal';
    if (id === 'cvV') {
      const c = condRef ? condRef[idx] : 0;
      if (val <= 1 || c === 3) status = 'Falha/queda';
      else if (val < cfgVMin) status = 'Subtensão';
      else if (val > cfgVMax) status = 'Sobretensão';
    } else {
      if (val > cfgIMax) status = 'Sobrecorrente';
    }

    tip.innerHTML = '<b>' + (id === 'cvV' ? 'Tensão' : 'Corrente') + '</b><br>' +
      val.toFixed(id === 'cvI' ? 2 : 0) + ' ' + unit + '<br>' +
      status + '<br>' + chartTimeLabel(idx);
    tip.style.left = (clientX + 12) + 'px';
    tip.style.top = ((ev.touches ? ev.touches[0].clientY : ev.clientY) + 12) + 'px';
    tip.style.display = 'block';

    drawChart('cvV', bV, 'Tensão (V)', '#00d4ff', 0, 300, bCond);
    drawChart('cvI', bI, 'Corrente (A)', '#00e676', 0, Math.max(10, cfgIMax * 1.4));
  }

  function leave() {
    canvas._hoverIdx = undefined;
    tip.style.display = 'none';
    drawChart('cvV', bV, 'Tensão (V)', '#00d4ff', 0, 300, bCond);
    drawChart('cvI', bI, 'Corrente (A)', '#00e676', 0, Math.max(10, cfgIMax * 1.4));
  }

  canvas.addEventListener('mousemove', move);
  canvas.addEventListener('touchmove', move, { passive: true });
  canvas.addEventListener('mouseleave', leave);
  canvas.addEventListener('touchend', leave);
}

function initCharts() {
  setupChartInteraction('cvV', bV, 'V', bCond);
  setupChartInteraction('cvI', bI, 'A', null);
}


async function fetchData() {
  try {
    const r = await fetch('/api/data', { cache: 'no-store' });
    const d = await r.json();
    updateUI(d);
  } catch (e) { console.log(e); }
}

async function fetchHistory(day = '') {
  try {
    selectedHistoryDay = day || '';
    const url = selectedHistoryDay ? ('/api/history?day=' + encodeURIComponent(selectedHistoryDay)) : '/api/history';
    const r = await fetch(url, { cache: 'no-store' });
    const d = await r.json();

    if (!d.points || d.points.length === 0) {
      bV.fill(0); bI.fill(0); bRelay.fill(false); bCond.fill(3); bTs.fill(0);
      drawChart('cvV', bV, 'Tensão (V)', '#00d4ff', 0, 300, bCond);
      drawChart('cvI', bI, 'Corrente (A)', '#00e676', 0, Math.max(10, cfgIMax * 1.4));
      return;
    }

    const pts = d.points.slice(-BUF);

    bV.fill(0);
    bI.fill(0);
    bRelay.fill(false);
    bCond.fill(3);
    bTs.fill(0);

    const offset = BUF - pts.length;
    const nowSec = Math.floor(Date.now() / 1000);
    const intervalSec = Math.max(1, Math.round((d.intervalMs || 1000) / 1000));

    pts.forEach((p, idx) => {
      const pos = offset + idx;
      bV[pos] = Number(p.v || 0);
      bI[pos] = Number(p.i || 0);
      bRelay[pos] = !!p.relay;
      bCond[pos] = Number(p.cond ?? 3);

      const ts = Number(p.ts || 0);
      bTs[pos] = ts > 1000000000 ? ts : (nowSec - ((pts.length - 1 - idx) * intervalSec));
    });

    drawChart('cvV', bV, 'Tensão (V)', '#00d4ff', 0, 300, bCond);
    drawChart('cvI', bI, 'Corrente (A)', '#00e676', 0, Math.max(10, cfgIMax * 1.4));
  } catch (e) {
    console.log('Erro ao carregar histórico:', e);
  }
}

async function fetchHistoryDays() {
  try {
    const r = await fetch('/api/history/days', { cache: 'no-store' });
    const d = await r.json();
    const sel = document.getElementById('daySelect');
    if (!sel || !d.days) return;

    const current = sel.value;
    sel.innerHTML = '<option value="">Hoje / ao vivo</option>';

    d.days.forEach(day => {
      const opt = document.createElement('option');
      opt.value = day;
      opt.textContent = day.split('-').reverse().join('/');
      sel.appendChild(opt);
    });

    if (current) sel.value = current;
  } catch (e) {
    console.log('Erro ao carregar dias:', e);
  }
}

function onDayChange(day) {
  selectedHistoryDay = day || '';
  livePaused = !!selectedHistoryDay;
  const b = document.getElementById('liveBtn');
  if (b) b.innerText = livePaused ? 'Continuar' : 'Pausar';
  fetchHistory(selectedHistoryDay);
}

async function fetchConfig() {
  try {
    const r = await fetch('/api/config', { cache: 'no-store' });
    const d = await r.json();
    let v_min = d.v_min || 190;
    let v_max = d.v_max || 235;
    v_min = Math.round(v_min / 5) * 5;
    v_max = Math.round(v_max / 5) * 5;
    if (v_min < 50) v_min = 50;
    if (v_max > 300) v_max = 300;
    if (v_min >= v_max) v_max = v_min + 5;
    cfgVMin = v_min;
    cfgVMax = v_max;
    cfgIMax = d.i_max || cfgIMax;
    document.getElementById('c_uv').value = v_min;
    document.getElementById('c_ov').value = v_max;
    document.getElementById('c_rd').value = d.delay || 1;
  } catch (e) {}
}

async function saveConfig() {
  let v_min = parseFloat(document.getElementById('c_uv').value);
  let v_max = parseFloat(document.getElementById('c_ov').value);
  let delay = parseFloat(document.getElementById('c_rd').value);
  if (isNaN(v_min) || isNaN(v_max) || isNaN(delay)) {
    alert('Preencha todos os campos com valores válidos'); return;
  }
  v_min = Math.round(v_min / 5) * 5;
  v_max = Math.round(v_max / 5) * 5;
  if (v_min < 50) v_min = 50;
  if (v_max > 300) v_max = 300;
  if (v_min >= v_max) { alert('Tensão mínima deve ser menor que a máxima!'); return; }
  document.getElementById('c_uv').value = v_min;
  document.getElementById('c_ov').value = v_max;
  try {
    const r = await fetch('/api/config', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ v_min, v_max, delay })
    });
    const d = await r.json();
    alert(d.success ? 'Configurações salvas!\nMín: ' + v_min + 'V  Máx: ' + v_max + 'V  Delay: ' + delay + ' min' : 'Erro ao salvar');
    fetchConfig();
  } catch (e) { alert('Erro: ' + e.message); }
}

async function doRestart() {
  if (confirm('Reiniciar o ESP32?')) {
    await fetch('/api/restart', { method: 'POST' });
    alert('Reiniciando...');
  }
}

async function fetchLogs() {
  try {
    const r = await fetch('/api/logs', { cache: 'no-store' });
    const logs = await r.json();
    const tbody = document.getElementById('logsTbody');
    if (!logs || logs.length === 0) {
      tbody.innerHTML = '<tr><td colspan="3" style="text-align:center;padding:30px;color:#4a6a8a">Nenhum log disponível</td></tr>';
      return;
    }
    let html = '';
    for (let i = 0; i < logs.length; i++) {
      const log = logs[i];
      let timeStr = '';
      if (log.ts && log.ts > 1000000000) {
        timeStr = new Date(log.ts * 1000).toLocaleString('pt-BR');
      } else if (log.ts) {
        const h = Math.floor(log.ts / 3600);
        const m = Math.floor((log.ts % 3600) / 60);
        const s = log.ts % 60;
        timeStr = 'Uptime: ' + String(h).padStart(2,'0') + ':' + String(m).padStart(2,'0') + ':' + String(s).padStart(2,'0');
      } else {
        timeStr = '--:--:--';
      }
      const sc = log.sev === 0 ? 'si' : (log.sev === 1 ? 'sw' : 'se');
      const stxt = log.sev === 0 ? 'INFO' : (log.sev === 1 ? 'WARN' : 'ERROR');
      html += `<tr><td style="white-space:nowrap">${timeStr}</td><td class="${sc}">${stxt}</td><td>${escapeHtml(log.msg)}</td></tr>`;
    }
    tbody.innerHTML = html;
  } catch (e) {
    document.getElementById('logsTbody').innerHTML = `<tr><td colspan="3" style="text-align:center;color:#ff1744">Erro: ${e.message}</td></tr>`;
  }
}

async function limparLogs() {
  if (confirm('Apagar todos os logs salvos?')) {
    await fetch('/api/logs/clear', { method: 'POST' });
    fetchLogs();
  }
}

async function fetchSysInfo() {
  try {
    const r = await fetch('/api/sysinfo', { cache: 'no-store' });
    const info = await r.json();
    const items = [
      ['Versão', info.version || '2.1'],
      ['Chip', info.chip || 'ESP32'],
      ['CPU', info.cpuFreq + ' MHz'],
      ['Heap Livre', (info.heapFree / 1024).toFixed(1) + ' KB'],
      ['Heap Mínimo', (info.heapMin / 1024).toFixed(1) + ' KB'],
      ['Flash', (info.flashSize / 1024 / 1024).toFixed(0) + ' MB'],
      ['MAC', info.mac || '--'],
      ['IP', info.ip || '--']
    ];
    document.getElementById('sysGrid').innerHTML = items.map(([k, v]) => `<div class="sys-item"><span class="k">${k}</span><span class="v">${v}</span></div>`).join('');
  } catch (e) {}
}

async function fetchWifiStatus() {
  try {
    const r = await fetch('/api/wifi/status', { cache: 'no-store' });
    const d = await r.json();
    const badge = document.getElementById('wifiStatusBadge');
    if (d.connected) {
      badge.className = 'status-badge connected';
      badge.innerText = 'Conectado';
      document.getElementById('wifiSsid').innerText = d.ssid;
      document.getElementById('wifiIp').innerText = d.ip;
    } else {
      badge.className = 'status-badge disconnected';
      badge.innerText = 'Desconectado';
      document.getElementById('wifiSsid').innerText = '--';
      document.getElementById('wifiIp').innerText = d.ip || '--';
    }
  } catch (e) {}
}

async function saveWifi() {
  const ssid = document.getElementById('w_ssid').value;
  const pass = document.getElementById('w_pass').value;
  if (!ssid) { alert('Digite o SSID da rede'); return; }
  try {
    const r = await fetch('/api/wifi/save', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ ssid, password: pass })
    });
    const d = await r.json();
    alert(d.message || (d.success ? 'Salvo!' : 'Erro'));
    setTimeout(fetchWifiStatus, 3000);
  } catch (e) { alert('Erro: ' + e.message); }
}

async function scanWifi() {
  const scanDiv = document.getElementById('scanResults');
  const networkList = document.getElementById('networkList');
  scanDiv.style.display = 'block';
  networkList.innerHTML = '<div style="padding:12px;text-align:center;color:#8ea4be">Iniciando escaneamento...</div>';

  const sleep = ms => new Promise(resolve => setTimeout(resolve, ms));

  try {
    let d = null;

    for (let tentativa = 0; tentativa < 45; tentativa++) {
      const r = await fetch('/api/wifi/scan?t=' + Date.now(), { cache: 'no-store' });
      d = await r.json();

      if (d.scanning) {
        const msg = d.message ? escapeHtml(d.message) : 'Escaneando redes';
        networkList.innerHTML = '<div style="padding:12px;text-align:center;color:#8ea4be">' + msg + '... ' + (tentativa + 1) + '</div>';
        await sleep(500);
        continue;
      }

      break;
    }

    if (!d) throw new Error('sem resposta');
    if (d.scanning) throw new Error('scan demorou demais, tente novamente em alguns segundos');
    if (d.success === false) throw new Error(d.error || 'falha no scan');

    if (d.networks && d.networks.length > 0) {
      networkList.innerHTML = d.networks.map(net => {
        const sigColor = net.rssi > -50 ? '#00e676' : (net.rssi > -70 ? '#ff9100' : '#ff1744');
        const safeSsid = escapeHtml(net.ssid || '(oculta)');
        const jsSsid = String(net.ssid || '').replace(/\\/g, '\\\\').replace(/'/g, "\\'");
        return `<div class="scan-item" onclick="selectNetwork('${jsSsid}')"><span class="ssid">${safeSsid}</span><span class="signal" style="color:${sigColor}">📶 ${net.rssi} dBm</span></div>`;
      }).join('');
    } else {
      networkList.innerHTML = '<div style="padding:12px;text-align:center;color:#8ea4be">Nenhuma rede encontrada</div>';
    }
  } catch (e) {
    networkList.innerHTML = '<div style="padding:12px;text-align:center;color:#ff1744">Erro ao escanear: ' + escapeHtml(e.message) + '</div>';
  }
}

function selectNetwork(ssid) {
  document.getElementById('w_ssid').value = ssid;
  document.getElementById('w_pass').focus();
  document.getElementById('scanResults').style.display = 'none';
}

async function resetToAPMode() {
  if (confirm('⚠️ Resetar configurações de WiFi e voltar para AP Mode?')) {
    await fetch('/api/wifi/reset', { method: 'POST' });
    alert('Modo AP ativado.');
    setTimeout(fetchWifiStatus, 2000);
  }
}

document.addEventListener('DOMContentLoaded', function () {
  const uvInput = document.getElementById('c_uv');
  const ovInput = document.getElementById('c_ov');
  function validateAndRound(input) {
    let value = parseFloat(input.value);
    if (!isNaN(value)) {
      let rounded = Math.round(value / 5) * 5;
      if (rounded < 50) rounded = 50;
      if (rounded > 300) rounded = 300;
      if (input.value != rounded) input.value = rounded;
    }
  }
  if (uvInput) {
    uvInput.addEventListener('change', function () {
      validateAndRound(this);
      let v_min = parseFloat(uvInput.value);
      let v_max = parseFloat(ovInput.value);
      if (!isNaN(v_min) && !isNaN(v_max) && v_min >= v_max) {
        ovInput.value = v_min + 5;
        if (ovInput.value > 300) ovInput.value = 300;
        validateAndRound(ovInput);
      }
    });
  }
  if (ovInput) {
    ovInput.addEventListener('change', function () {
      validateAndRound(this);
      let v_min = parseFloat(uvInput.value);
      let v_max = parseFloat(ovInput.value);
      if (!isNaN(v_min) && !isNaN(v_max) && v_max <= v_min) {
        uvInput.value = v_max - 5;
        if (uvInput.value < 50) uvInput.value = 50;
        validateAndRound(uvInput);
      }
    });
  }
});

initCharts();
fetchConfig();
fetchHistoryDays();
fetchHistory();
fetchData();
setInterval(fetchData, 700);
setInterval(() => { if (!selectedHistoryDay) fetchHistory(); }, 60000);
setInterval(fetchHistoryDays, 300000);
setInterval(fetchLogs, 30000);
setInterval(fetchSysInfo, 60000);
setInterval(fetchWifiStatus, 5000);
window.addEventListener('resize', () => {
  drawChart('cvV', bV, 'Tensão (V)', '#00d4ff', 0, 300, bCond);
  drawChart('cvI', bI, 'Corrente (A)', '#00e676', 0, Math.max(10, cfgIMax * 1.4));
});
</script>
</body>
</html>
)rawliteral";

#endif // WEB_DASHBOARD_H
