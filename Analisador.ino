#include <WiFi.h>
#include <PubSubClient.h>
#include <PZEM004Tv30.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Preferences.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <DNSServer.h>
#include <time.h>
#include <LittleFS.h>

#define NTP_SERVER "pool.ntp.org"
#define GMT_OFFSET_SEC -10800
#define DAYLIGHT_OFFSET_SEC 0
bool ntpSincronizado = false;

const byte DNS_PORT = 53;
DNSServer dnsServer;

SemaphoreHandle_t gPowerMutex;
SemaphoreHandle_t gConfigMutex;
SemaphoreHandle_t gBuzzerMutex;
SemaphoreHandle_t gLCDMutex;

WebServer server(80);

TaskHandle_t Task1;
TaskHandle_t Task2;
TaskHandle_t TaskLCD;
TaskHandle_t TaskBuzzer;
TaskHandle_t TaskBotoes;

LiquidCrystal_I2C lcd(0x27, 20, 4);
bool lcdOnline = true;

Preferences preferences;

String wifi_ssid = "";
String wifi_password = "";
bool wifi_configured = false;

String mqtt_server = "";
uint16_t mqtt_port = 1883;
String mqtt_user = "";
String mqtt_password = "";
bool mqtt_enabled = false;
const char* mqtt_topic_telemetry = "esp32/protector/telemetry";
const char* mqtt_topic_status    = "esp32/protector/status";
const char* mqtt_topic_config    = "esp32/protector/config";
const char* mqtt_topic_command   = "esp32/protector/command";
const char* mqtt_topic_alarm     = "esp32/protector/alarm";

#define PIN_RELE1       27
#define PIN_RELE2       32
#define PIN_RELE_UNDER  14
#define PIN_RELE_NORMAL  4
#define PIN_RELE_OVER   13

#define ZERO_CROSS_PIN 34
#define ZeroCrossRelay 26

#define PIN_BUZZER 18

#define BTN_UP     19
#define BTN_DOWN   33
#define BTN_SELECT 25

#define RXD2 16
#define TXD2 17
PZEM004Tv30 pzem(Serial2, RXD2, TXD2);

WiFiClient espClient;
PubSubClient client(espClient);

float v_min = 190.0;
float v_max = 235.0;
float i_min = 0.0;
float i_max = 50.0;
float delay_religar = 1;
unsigned long delayMs = 60000;
unsigned long startDelay = 0;

float currentValue = 0;
float powerValue = 0;
float energyValue = 0;
float frequencyValue = 0;
float powerFactorValue = 0;
float maxVoltage = 0;
float minVoltage = 999;
float maxCurrent = 0;
float lastGoodTensao = 0;

struct HistorySample {
  unsigned long timestamp;
  float voltage;
  float current;
  bool relay;
  uint8_t conditionCode;
};

const int HISTORY_SIZE = 240;
const unsigned long HISTORY_INTERVAL_MS = 1000;
HistorySample historyBuffer[HISTORY_SIZE];
int historyIndex = 0;
int historyCount = 0;
unsigned long lastHistorySample = 0;
unsigned long lastHistoryFileSave = 0;
const unsigned long HISTORY_FILE_INTERVAL_MS = 60000;
const int HISTORY_DAILY_MAX_POINTS = 240;

struct LogEntry {
  unsigned long timestamp;
  int severity;
  String type;
  String message;
};

const int MAX_LOGS = 30;
LogEntry logs[MAX_LOGS];
int logIndex = 0;
int logCount = 0;

bool logsDirty = false;
unsigned long ultimoSalveLogs = 0;
const unsigned long INTERVALO_SALVE_LOGS = 10000;

volatile unsigned long ultimoPulso = 0;
volatile unsigned long ultimoPulso1 = 0;
unsigned long timeout = 17;
unsigned long timeon = 10000;

int estado = 0;
bool sistemaLigado = false;
String condicao = "NORMAL";
bool sensorFalhou = false;
unsigned long lastSensorOkTime = 0;
unsigned long ultimoTripRapidoTensao = 0;
const unsigned long INTERVALO_LOG_TRIP_RAPIDO = 2000;

unsigned long lastReconnectAttempt = 0;

int buzzerComando = 0;
unsigned long buzzerInicio = 0;
unsigned long buzzerDuracao = 0;

enum MenuScreens {
  SCREEN_MAIN = 0,
  SCREEN_CONFIG,
  SCREEN_CONFIG_GROUP,
  SCREEN_EDITING,
  SCREEN_INFO,
  SCREEN_QUICK_MENU,
  SCREEN_CONFIRM
};

MenuScreens currentScreen = SCREEN_MAIN;
int selectedItemIndex = 0;
int configCategoryIndex = 0;
int quickMenuIndex = 0;
bool inEditMode = false;
bool menuDirty = true;
volatile unsigned long lastActivityTime = 0;
bool valuesChanged = false;

unsigned long saveNoticeUntil = 0;

volatile bool pularDelaySolicitado = false;
volatile bool bloqueioManual = false;   // true = operador desligou; nao religa sozinho

volatile bool lcdRecoveryRequested = false;
unsigned long lcdPauseUntil = 0;

const unsigned long DEBOUNCE_MS = 20;
const unsigned long LONG_PRESS_MS = 3000;
const unsigned long COMBO_WINDOW_MS = 200;
const unsigned long MENU_TIMEOUT = 10000;
const unsigned long SCREEN_UPDATE_INTERVAL = 80;

const unsigned long REPEAT_START_MS = 450;
const unsigned long REPEAT_INTERVAL_MS = 120;

QueueHandle_t buttonEventQueue;

struct ButtonEvent {
  uint8_t action;
  unsigned long timestamp;
};

enum ButtonEventCode : uint8_t {
  EVT_UP          = 1,
  EVT_DOWN        = 2,
  EVT_SELECT      = 3,
  EVT_LONG_SELECT = 4,
  EVT_COMBO       = 6
};

bool apModeActive = false;
bool webServerStarted = false;
bool scanInProgress = false;
unsigned long scanStartTime = 0;
unsigned long scanCooldownUntil = 0;
const unsigned long WIFI_SCAN_TIMEOUT = 15000;
const unsigned long WIFI_SCAN_COOLDOWN = 2500;
unsigned long lastWifiAttempt = 0;
int wifiTentativas = 0;
const int MAX_WIFI_TENTATIVAS = 3;
bool wifiTentativasExcedidas = false;
const unsigned long tempoTimeoutConexao = 15000;
bool wifiReconfigPending = false;
String pendingSSID = "";
String pendingPassword = "";

String lastDisplayLines[4];

unsigned long lastLCDRecovery = 0;
const unsigned long LCD_RECOVERY_INTERVAL = 30000;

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
    <div class="status-card"><span class="slbl">Acionamento</span>
      <button class="btn btn-s" id="relayBtn" onclick="toggleRelay()">--</button></div>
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

let relayAtual = false;
async function toggleRelay() {
  const querLigar = !relayAtual;
  if (!confirm(querLigar ? 'Ligar o contator?' : 'Desligar o contator?')) return;
  try {
    const r = await fetch('/api/relay', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ on: querLigar })
    });
    const d = await r.json();
    if (!d.success) alert(d.message || 'Comando recusado');
    fetchData();
  } catch (e) { alert('Erro: ' + e.message); }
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

  relayAtual = !!data.relay;
  const rb = document.getElementById('relayBtn');
  rb.innerText = data.relay ? 'DESLIGAR' : 'LIGAR';
  rb.className = 'btn ' + (data.relay ? 'btn-d' : 'btn-s');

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

void addLog(int severity, String type, String message);
void sincronizarNTP();
void salvarLogsLittleFS();
void carregarLogsLittleFS();
void salvarConfiguracoes();
void pularDelayELigar();
void resetLCDSafe();
void recuperarLCD();
void buzzerBeepCurto(unsigned long duracao);
void buzzerBeepLongo();
void buzzerDesligar();
void carregarConfig();
void salvarConfig();
void loadNetworkConfig();
void startAPMode();
void wifiLoop();
void startWebServer();
void handleRoot();
void handleAPIData();
void handleAPIConfig();
void handleAPIRestart();
void handleAPIRelay();
void handleAPILogs();
void handleAPILogsClear();
void handleAPIHistory();
void handleAPIHistoryDays();
void handleAPISysInfo();
void handleWifiStatus();
void handleWifiScan();
void handleWifiSave();
void handleWifiReset();
void mqttCallback(char* topic, byte* payload, unsigned int length);
void reconnectMQTT();
void enviarTelemetria(float tensao);
void enviarAlarme(int codigo, const char* mensagem);
void registrarHistorico(float tensao);
void salvarHistoricoDia(unsigned long ts, float tensao, float corrente, bool relay, uint8_t condCode);
void atualizarCondicao(float tensao, float corrente);
String tempoRestante();
unsigned long tempoRestanteSegundos();
void controlarBuzzer();
void controle(float tensao, float corrente);
void desligarReleRapidoPorTensao(float tensao);
void updateLCDLine(int line, String text);
void tarefaLCD(void* parameter);
void tarefaBuzzer(void* parameter);
void sinalizacao(float tensao);
void IRAM_ATTR zeroCrossISR();
void tarefaPZEM(void* parameter);
void tarefaPrincipal(void* parameter);
void tarefaZeroCross(void* parameter);
void tarefaBotoes(void* parameter);
void tarefaEventos(void* parameter);
void processWifiReconnect();
void processButtonEvent(uint8_t evento);

class MenuManager {
private:
  float editValue = 0;

  const char* getCategoryName(int cat) {
    switch (cat) {
      case 0: return "TENSAO";
      case 1: return "CORRENTE";
      case 2: return "TEMPO";
      default: return "CONFIG";
    }
  }

  int getFieldCount() {
    if (configCategoryIndex == 0) return 2;
    return 1;
  }

  const char* getFieldName(int field) {
    if (configCategoryIndex == 2) return "TEMPO";
    if (configCategoryIndex == 1) return "MAX";
    return field == 0 ? "MIN" : "MAX";
  }

  const char* getUnit() {
    if (configCategoryIndex == 0) return "V";
    if (configCategoryIndex == 1) return "A";
    return "min";
  }

  float getStep() {
    if (configCategoryIndex == 0) return 5.0;
    return 0.5;
  }

  float getMinAllowed() {
    if (configCategoryIndex == 0) return 50.0;
    if (configCategoryIndex == 1) return 0.5;
    return 0.5;
  }

  float getMaxAllowed() {
    if (configCategoryIndex == 0) return 300.0;
    if (configCategoryIndex == 1) return 100.0;
    return 120.0;
  }

  float* getValuePtr() {
    if (configCategoryIndex == 0) return selectedItemIndex == 0 ? &v_min : &v_max;
    if (configCategoryIndex == 1) return &i_max;
    return &delay_religar;
  }

  float getDisplayValue(int field) {
    if (inEditMode && field == selectedItemIndex) return editValue;

    if (configCategoryIndex == 0) return field == 0 ? v_min : v_max;
    if (configCategoryIndex == 1) return i_max;
    return delay_religar;
  }

  void clampEditValue() {
    float mn = getMinAllowed();
    float mx = getMaxAllowed();
    float step = getStep();

    if (editValue < mn) editValue = mn;
    if (editValue > mx) editValue = mx;

    editValue = round(editValue / step) * step;

    if (configCategoryIndex == 0) {
      if (selectedItemIndex == 0 && editValue >= v_max) editValue = v_max - 5;
      if (selectedItemIndex == 1 && editValue <= v_min) editValue = v_min + 5;
      if (editValue < 50) editValue = 50;
      if (editValue > 300) editValue = 300;
    } else if (configCategoryIndex == 1) {
      if (editValue < 0.5) editValue = 0.5;
      if (editValue > 100) editValue = 100;
    } else {
      if (editValue < 0.5) editValue = 0.5;
      if (editValue > 120) editValue = 120;
    }
  }

  void salvarCampoAtual() {
    clampEditValue();
    *getValuePtr() = editValue;

    if (v_min < 50) v_min = 50;
    if (v_max > 300) v_max = 300;
    if (v_min >= v_max) v_max = v_min + 5;
    if (v_max > 300) { v_max = 300; v_min = 295; }

    if (i_max < 0.5) i_max = 0.5;
    if (i_max > 100) i_max = 100;

    if (delay_religar < 0.5) delay_religar = 0.5;
    if (delay_religar > 120) delay_religar = 120;

    salvarConfiguracoes();
    delayMs = delay_religar * 60000;

    if (estado == 1) {
      startDelay = millis();
      sistemaLigado = false;
      digitalWrite(PIN_RELE1, LOW);
      addLog(0, "CONTROL", "Delay reiniciado apos alterar configuracao");
    }

    buzzerBeepCurto(100);
  }

public:
  void handleAction(uint8_t action) {
    switch (action) {
      case 1: handleUp(); break;
      case 2: handleDown(); break;
      case 3: handleSelect(); break;
      case 4: handleLongSelect(); break;
      case 5: handleCombination(); break;
    }
    menuDirty = true;
    lastActivityTime = millis();
  }

  void renderScreen() {
    switch (currentScreen) {
      case SCREEN_MAIN: renderMainScreen(); break;
      case SCREEN_CONFIG: renderConfigScreen(); break;
      case SCREEN_CONFIG_GROUP: renderConfigGroupScreen(); break;
      case SCREEN_EDITING: renderConfigGroupScreen(); break;
      case SCREEN_INFO: renderInfoScreen(); break;
      case SCREEN_QUICK_MENU: renderQuickMenuScreen(); break;
      case SCREEN_CONFIRM: renderConfirmScreen(); break;
    }
  }

private:
  void handleUp() {
    if (currentScreen == SCREEN_QUICK_MENU) {
      quickMenuIndex--;
      if (quickMenuIndex < 0) quickMenuIndex = 1;
      return;
    }

    if (currentScreen == SCREEN_INFO || currentScreen == SCREEN_CONFIRM) {
      currentScreen = SCREEN_MAIN;
      inEditMode = false;
      addLog(0, "MENU", "Voltou usando UP");
      return;
    }

    if (currentScreen == SCREEN_CONFIG) {
      selectedItemIndex++;
      if (selectedItemIndex > 2) selectedItemIndex = 0;
      return;
    }

    if (currentScreen == SCREEN_CONFIG_GROUP || currentScreen == SCREEN_EDITING) {
      if (inEditMode) {
        editValue += getStep();
        clampEditValue();
        valuesChanged = true;
      } else {
        selectedItemIndex++;
        if (selectedItemIndex >= getFieldCount()) selectedItemIndex = 0;
      }
      return;
    }
  }

  void handleDown() {
    if (currentScreen == SCREEN_QUICK_MENU) {
      quickMenuIndex++;
      if (quickMenuIndex > 1) quickMenuIndex = 0;
      return;
    }

    if (currentScreen == SCREEN_INFO || currentScreen == SCREEN_CONFIRM) {
      currentScreen = SCREEN_MAIN;
      inEditMode = false;
      addLog(0, "MENU", "Voltou usando DOWN");
      return;
    }

    if (currentScreen == SCREEN_CONFIG) {
      selectedItemIndex--;
      if (selectedItemIndex < 0) selectedItemIndex = 2;
      return;
    }

    if (currentScreen == SCREEN_CONFIG_GROUP || currentScreen == SCREEN_EDITING) {
      if (inEditMode) {
        editValue -= getStep();
        clampEditValue();
        valuesChanged = true;
      } else {
        selectedItemIndex--;
        if (selectedItemIndex < 0) selectedItemIndex = getFieldCount() - 1;
      }
      return;
    }
  }

  void handleSelect() {
    switch (currentScreen) {
      case SCREEN_MAIN:
        currentScreen = SCREEN_CONFIG;
        selectedItemIndex = 0;
        configCategoryIndex = 0;
        inEditMode = false;
        addLog(0, "MENU", "Entrou na configuracao");
        break;

      case SCREEN_CONFIG:
        configCategoryIndex = selectedItemIndex;
        selectedItemIndex = 0;
        inEditMode = false;
        valuesChanged = false;
        currentScreen = SCREEN_CONFIG_GROUP;
        addLog(0, "MENU", "Entrou em " + String(getCategoryName(configCategoryIndex)));
        break;

      case SCREEN_CONFIG_GROUP:
      case SCREEN_EDITING:
        if (!inEditMode) {
          editValue = *getValuePtr();
          clampEditValue();
          valuesChanged = false;
          inEditMode = true;
          currentScreen = SCREEN_CONFIG_GROUP;
          addLog(0, "MENU", "Editando " + String(getCategoryName(configCategoryIndex)) + " " + String(getFieldName(selectedItemIndex)));
        } else {
          if (valuesChanged) salvarCampoAtual();
          inEditMode = false;
          valuesChanged = false;
          currentScreen = SCREEN_CONFIG_GROUP;
        }
        break;

      case SCREEN_QUICK_MENU:
        if (quickMenuIndex == 0) {
          currentScreen = SCREEN_INFO;
          addLog(0, "MENU", "Menu rapido: mostrar IP");
        } else {
          if (estado == 1) {
            currentScreen = SCREEN_CONFIRM;
            addLog(0, "MENU", "Menu rapido: pular delay");
          } else {
            addLog(1, "MENU", "Pular delay indisponivel");
            buzzerBeepCurto(80);
          }
        }
        break;

      case SCREEN_CONFIRM:
        pularDelayELigar();
        currentScreen = SCREEN_MAIN;
        break;

      case SCREEN_INFO:
        break;
    }
  }

  void handleLongSelect() {
    addLog(0, "MENU", "Select longo ignorado");
  }

  void handleCombination() {
    if (currentScreen == SCREEN_CONFIG_GROUP || currentScreen == SCREEN_EDITING) {
      if (inEditMode) {
        inEditMode = false;
        valuesChanged = false;
        addLog(0, "MENU", "Edicao cancelada");
      } else {
        currentScreen = SCREEN_CONFIG;
        selectedItemIndex = configCategoryIndex;
        addLog(0, "MENU", "Voltou para categorias");
      }
      return;
    }

    if (currentScreen == SCREEN_CONFIG) {
      currentScreen = SCREEN_MAIN;
      inEditMode = false;
      addLog(0, "MENU", "Voltou para tela principal");
      return;
    }

    if (currentScreen == SCREEN_MAIN) {
      currentScreen = SCREEN_QUICK_MENU;
      quickMenuIndex = 0;
      addLog(0, "MENU", "Combinacao UP+DOWN - Menu rapido");
    }
  }

  void renderMainScreen() {
    char line0[21], line1[21], line2[21], line3[21];
    snprintf(line0, sizeof(line0), "TENSAO: %6.0f V", lastGoodTensao);
    snprintf(line1, sizeof(line1), "CORRENTE:%5.2f A", currentValue);

    if (estado == 1) {
      snprintf(line2, sizeof(line2), "RELIGA: %s", tempoRestante().c_str());
    } else {
      const char* status = sistemaLigado ? "LIGADO" : "DESLIG";
      snprintf(line2, sizeof(line2), "CONTATOR:%s", status);
    }

    if (estado == 1) snprintf(line3, sizeof(line3), "UP+DOWN=MENU");
    else snprintf(line3, sizeof(line3), "SEL=CFG UP+DN=MENU");

    updateLCDLine(0, line0);
    updateLCDLine(1, line1);
    updateLCDLine(2, line2);
    updateLCDLine(3, line3);
  }

  void renderConfigScreen() {
    if (millis() < saveNoticeUntil) updateLCDLine(0, "===== SALVO! =====");
    else updateLCDLine(0, "=== CONFIGURAR ===");

    char line1[21], line2[21], line3[21];
    snprintf(line1, sizeof(line1), "%s TENSAO",   selectedItemIndex == 0 ? ">" : " ");
    snprintf(line2, sizeof(line2), "%s CORRENTE", selectedItemIndex == 1 ? ">" : " ");
    snprintf(line3, sizeof(line3), "%s TEMPO",    selectedItemIndex == 2 ? ">" : " ");

    updateLCDLine(1, line1);
    updateLCDLine(2, line2);
    updateLCDLine(3, line3);
  }

  void renderConfigGroupScreen() {
    char line0[21], line1[21], line2[21], line3[21];
    snprintf(line0, sizeof(line0), "CONFIG %s", getCategoryName(configCategoryIndex));
    updateLCDLine(0, line0);

    bool blinkOn = ((millis() / 400) % 2) == 0;

    if (configCategoryIndex == 2) {
      const char* marker = " ";
      if (selectedItemIndex == 0) marker = (inEditMode && blinkOn) ? ">" : (inEditMode ? " " : ">");

      snprintf(line1, sizeof(line1), "%s TEMPO:%4.1f min", marker, getDisplayValue(0));
      snprintf(line2, sizeof(line2), "                    ");
    } else {
      const char* markerMin = " ";
      const char* markerMax = " ";

      if (selectedItemIndex == 0) markerMin = (inEditMode && blinkOn) ? ">" : (inEditMode ? " " : ">");
      if (selectedItemIndex == 1) markerMax = (inEditMode && blinkOn) ? ">" : (inEditMode ? " " : ">");

      if (configCategoryIndex == 0) {
        snprintf(line1, sizeof(line1), "%s MIN:%6.0f V", markerMin, getDisplayValue(0));
        snprintf(line2, sizeof(line2), "%s MAX:%6.0f V", markerMax, getDisplayValue(1));
      } else {
        snprintf(line1, sizeof(line1), "%s MAX:%5.1f A", markerMin, getDisplayValue(0));
        snprintf(line2, sizeof(line2), "                    ");
      }
    }

    if (inEditMode) snprintf(line3, sizeof(line3), "UP/DN AJUST SEL=OK");
    else snprintf(line3, sizeof(line3), "SEL=EDIT UP+DN=VOLT");

    updateLCDLine(1, line1);
    updateLCDLine(2, line2);
    updateLCDLine(3, line3);
  }

  void renderInfoScreen() {
    updateLCDLine(0, "=== INFO SISTEMA ===");
    char line1[21], line2[21], line3[21];
    String ipStr;
    if (WiFi.status() == WL_CONNECTED) ipStr = WiFi.localIP().toString();
    else ipStr = WiFi.softAPIP().toString();

    snprintf(line1, sizeof(line1), "IP: %s", ipStr.c_str());
    if (WiFi.status() == WL_CONNECTED) snprintf(line2, sizeof(line2), "WiFi: %s", WiFi.SSID().c_str());
    else snprintf(line2, sizeof(line2), "WiFi: AP MODE");

    snprintf(line3, sizeof(line3), "UP/DOWN=VOLTAR");
    updateLCDLine(1, line1);
    updateLCDLine(2, line2);
    updateLCDLine(3, line3);
  }

  void renderQuickMenuScreen() {
    updateLCDLine(0, "=== MENU RAPIDO ===");

    char line1[21], line2[21];
    const char* markerIp = (quickMenuIndex == 0) ? ">" : " ";
    const char* markerDelay = (quickMenuIndex == 1) ? ">" : " ";

    snprintf(line1, sizeof(line1), "%s MOSTRAR IP", markerIp);

    if (estado == 1) snprintf(line2, sizeof(line2), "%s PULAR DELAY", markerDelay);
    else snprintf(line2, sizeof(line2), "%s PULAR: INDISP", markerDelay);

    updateLCDLine(1, line1);
    updateLCDLine(2, line2);
    updateLCDLine(3, "UP/DOWN SEL=OK");
  }

  void renderConfirmScreen() {
    updateLCDLine(0, "== CONFIRMAR ===");
    updateLCDLine(1, "PULAR DELAY?");
    updateLCDLine(2, "SEL=CONFIRMAR");
    updateLCDLine(3, "UP/DOWN=VOLTAR");
  }
};

MenuManager menuManager;

void addLog(int severity, String type, String message) {
  struct tm timeinfo;

  if (ntpSincronizado && getLocalTime(&timeinfo, 100)) logs[logIndex].timestamp = mktime(&timeinfo);
  else logs[logIndex].timestamp = millis() / 1000;

  logs[logIndex].severity = severity;
  logs[logIndex].type = type;
  logs[logIndex].message = message;

  logIndex = (logIndex + 1) % MAX_LOGS;
  if (logCount < MAX_LOGS) logCount++;

  char timestampStr[32];
  if (ntpSincronizado && getLocalTime(&timeinfo, 100)) strftime(timestampStr, sizeof(timestampStr), "%H:%M:%S", &timeinfo);
  else snprintf(timestampStr, sizeof(timestampStr), "UP:%lu", millis() / 1000);

  Serial.printf("[LOG][%s][%s] %s: %s\n",
                timestampStr,
                severity == 0 ? "INFO" : (severity == 1 ? "WARN" : "ERROR"),
                type.c_str(), message.c_str());

  logsDirty = true;
}

void salvarLogsLittleFS() {
  File file = LittleFS.open("/logs.json", "w");
  if (!file) {
    Serial.println("[LOGS] Erro ao abrir arquivo para escrita");
    return;
  }

  DynamicJsonDocument doc(16384);
  doc["logIndex"] = logIndex;
  doc["logCount"] = logCount;
  JsonArray array = doc.createNestedArray("logs");

  for (int i = 0; i < MAX_LOGS; i++) {
    JsonObject obj = array.createNestedObject();
    obj["ts"] = logs[i].timestamp;
    obj["sev"] = logs[i].severity;
    obj["type"] = logs[i].type;
    obj["msg"] = logs[i].message;
  }

  serializeJson(doc, file);
  file.close();
  logsDirty = false;
  Serial.printf("[LOGS] %d logs salvos no LittleFS\n", logCount);
}

void carregarLogsLittleFS() {
  if (!LittleFS.exists("/logs.json")) {
    Serial.println("[LOGS] Nenhum log salvo encontrado");
    return;
  }

  File file = LittleFS.open("/logs.json", "r");
  if (!file) {
    Serial.println("[LOGS] Erro ao abrir arquivo de logs");
    return;
  }

  DynamicJsonDocument doc(16384);
  DeserializationError error = deserializeJson(doc, file);
  file.close();

  if (error) {
    Serial.println("[LOGS] Erro ao desserializar logs");
    return;
  }

  logIndex = doc["logIndex"] | 0;
  logCount = doc["logCount"] | 0;
  JsonArray array = doc["logs"];

  int i = 0;
  for (JsonObject obj : array) {
    if (i >= MAX_LOGS) break;
    logs[i].timestamp = obj["ts"] | (unsigned long)0;
    logs[i].severity = obj["sev"] | 0;
    logs[i].type = obj["type"] | String("");
    logs[i].message = obj["msg"] | String("");
    i++;
  }

  Serial.printf("[LOGS] %d logs carregados do LittleFS\n", logCount);
}

void sincronizarNTP() {
  if (WiFi.status() != WL_CONNECTED) return;

  configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER);

  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 5000)) {
    ntpSincronizado = true;
    addLog(0, "NTP", "Horario sincronizado");
  } else {
    addLog(1, "NTP", "Falha na sincronizacao");
  }
}

void resetLCDSafe() {
  if (!lcdOnline) return;

  if (gLCDMutex == NULL || xSemaphoreTake(gLCDMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
    lcd.clear();
    for (int i = 0; i < 4; i++) lastDisplayLines[i] = "";

    if (gLCDMutex != NULL) xSemaphoreGive(gLCDMutex);
  }
}

void updateLCDLine(int line, String text) {
  if (!lcdOnline) return;
  if (line < 0 || line > 3) return;

  while (text.length() < 20) text += " ";
  if (text.length() > 20) text = text.substring(0, 20);

  if (lastDisplayLines[line] != text) {
    if (gLCDMutex == NULL || xSemaphoreTake(gLCDMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      lcd.setCursor(0, line);
      lcd.print(text);
      lastDisplayLines[line] = text;

      if (gLCDMutex != NULL) xSemaphoreGive(gLCDMutex);
    }
  }
}

void recuperarLCD() {
  if (!lcdOnline) return;

  if (gLCDMutex == NULL || xSemaphoreTake(gLCDMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
    Wire.end();
    delay(20);
    Wire.begin();
    Wire.setClock(100000);

    lcd.init();
    lcd.backlight();
    lcd.clear();

    for (int i = 0; i < 4; i++) lastDisplayLines[i] = "";

    if (gLCDMutex != NULL) xSemaphoreGive(gLCDMutex);
  }

  menuDirty = true;
  Serial.println("[LCD] Recuperacao/reinicializacao do display");
}

void carregarConfig() {
  preferences.begin("protector", true);
  v_min = preferences.getFloat("v_min", 190.0);
  v_max = preferences.getFloat("v_max", 235.0);
  i_min = 0.0;
  i_max = preferences.getFloat("i_max", 50.0);
  delay_religar = preferences.getFloat("delay", 1.0);
  preferences.end();

  if (isnan(v_min) || v_min < 50 || v_min > 300) v_min = 190;
  if (isnan(v_max) || v_max < 50 || v_max > 300) v_max = 235;
  if (isnan(i_max) || i_max < 0.5 || i_max > 100) i_max = 50;
  if (isnan(delay_religar) || delay_religar < 0.5 || delay_religar > 120) delay_religar = 1;

  v_min = round(v_min / 5) * 5;
  v_max = round(v_max / 5) * 5;
  i_max = round(i_max / 0.5) * 0.5;

  if (v_min >= v_max) v_max = v_min + 5;
  if (v_max > 300) v_max = 300;
  if (v_min >= v_max) v_min = v_max - 5;

  if (i_max < 0.5) i_max = 0.5;
  if (i_max > 100) i_max = 100;

  delayMs = delay_religar * 60000;
}

void salvarConfig() {
  preferences.begin("protector", false);
  preferences.putFloat("v_min", v_min);
  preferences.putFloat("v_max", v_max);
  preferences.putFloat("i_max", i_max);
  preferences.putFloat("delay", delay_religar);
  preferences.end();
  delayMs = delay_religar * 60000;
}

void salvarConfiguracoes() {
  salvarConfig();
  addLog(0, "CONFIG", "Configuracoes salvas");

  saveNoticeUntil = millis() + 1200;
  menuDirty = true;
}

void pularDelayELigar() {
  if (estado == 1) {
    pularDelaySolicitado = true;

    lcdPauseUntil = millis() + 700;
    lcdRecoveryRequested = true;

    addLog(0, "CONTROL", "Solicitado pular delay");
    buzzerBeepCurto(120);
    menuDirty = true;
  }
}

void buzzerBeepCurto(unsigned long duracao) {
  if (xSemaphoreTake(gBuzzerMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
    buzzerComando = 1;
    buzzerInicio = millis();
    buzzerDuracao = duracao;
    xSemaphoreGive(gBuzzerMutex);
  }
}

void buzzerBeepLongo() {
  if (xSemaphoreTake(gBuzzerMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
    buzzerComando = 2;
    xSemaphoreGive(gBuzzerMutex);
  }
}

void buzzerDesligar() {
  if (xSemaphoreTake(gBuzzerMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
    buzzerComando = 0;
    xSemaphoreGive(gBuzzerMutex);
  }
}

void loadNetworkConfig() {
  preferences.begin("esp32prot", true);
  wifi_ssid = preferences.getString("wifi_ssid", "");
  wifi_password = preferences.getString("wifi_pass", "");
  mqtt_server = preferences.getString("mqtt_host", "10.96.72.218");
  mqtt_port = preferences.getUShort("mqtt_port", 1883);
  mqtt_user = preferences.getString("mqtt_user", "");
  mqtt_password = preferences.getString("mqtt_pass", "");
  mqtt_enabled = preferences.getBool("mqtt_enabled", true);
  preferences.end();

  wifi_configured = wifi_ssid.length() > 0;
}

void startWebServer() {
  if (webServerStarted) return;

  server.on("/", handleRoot);
  server.on("/api/data", HTTP_GET, handleAPIData);
  server.on("/api/config", HTTP_GET, handleAPIConfig);
  server.on("/api/config", HTTP_POST, handleAPIConfig);
  server.on("/api/restart", HTTP_POST, handleAPIRestart);
  server.on("/api/relay", HTTP_POST, handleAPIRelay);
  server.on("/api/logs", HTTP_GET, handleAPILogs);
  server.on("/api/logs/clear", HTTP_POST, handleAPILogsClear);
  server.on("/api/history", HTTP_GET, handleAPIHistory);
  server.on("/api/history/days", HTTP_GET, handleAPIHistoryDays);
  server.on("/api/sysinfo", HTTP_GET, handleAPISysInfo);
  server.on("/api/wifi/status", HTTP_GET, handleWifiStatus);
  server.on("/api/wifi/scan", HTTP_GET, handleWifiScan);
  server.on("/api/wifi/save", HTTP_POST, handleWifiSave);
  server.on("/api/wifi/reset", HTTP_POST, handleWifiReset);

  server.begin();
  webServerStarted = true;
  addLog(0, "WEB", "Servidor web iniciado");
}

void startAPMode() {
  String apName = "ESP32-PROTECT-" + String((uint32_t)ESP.getEfuseMac(), HEX).substring(0, 6);

  WiFi.setAutoReconnect(false);
  WiFi.disconnect(false, false);
  delay(100);
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(apName.c_str(), "12345678", 6, 0, 4);
  WiFi.setSleep(false);
  dnsServer.start(DNS_PORT, "*", WiFi.softAPIP());
  apModeActive = true;

  if (!webServerStarted) startWebServer();
  addLog(0, "WIFI", "Modo AP ativado: " + apName + " IP " + WiFi.softAPIP().toString());
}

void processWifiReconnect() {
  if (!wifiReconfigPending) return;

  wifiReconfigPending = false;

  if (WiFi.status() == WL_CONNECTED) WiFi.disconnect(true, true);
  delay(200);

  if (pendingSSID.length() > 0) {
    wifi_ssid = pendingSSID;
    wifi_password = pendingPassword;
    wifi_configured = true;
    wifiTentativas = 0;
    wifiTentativasExcedidas = false;
    apModeActive = false;

    WiFi.mode(WIFI_STA);
    WiFi.begin(wifi_ssid.c_str(), wifi_password.c_str());
    lastWifiAttempt = millis();
    addLog(0, "WIFI", "Reconectando para " + wifi_ssid);
  } else {
    wifi_ssid = "";
    wifi_password = "";
    wifi_configured = false;
    WiFi.disconnect(true, true);
    delay(200);
    startAPMode();
  }
}

void wifiLoop() {
  processWifiReconnect();

  if (apModeActive) dnsServer.processNextRequest();

  if (scanInProgress) return;

  static bool wasConnected = false;

  if (WiFi.status() == WL_CONNECTED) {
    if (!wasConnected) {
      wasConnected = true;
      wifiTentativas = 0;
      wifiTentativasExcedidas = false;
      WiFi.setSleep(false);
      if (!webServerStarted) startWebServer();
      sincronizarNTP();
      addLog(0, "WIFI", "Conectado: " + WiFi.localIP().toString());
    }
    return;
  }

  wasConnected = false;

  if (!wifi_configured) {
    if (!apModeActive) startAPMode();
    return;
  }

  if (millis() - lastWifiAttempt > tempoTimeoutConexao) {
    if (wifiTentativas >= MAX_WIFI_TENTATIVAS) {
      wifiTentativasExcedidas = true;
      if (!apModeActive) startAPMode();
      return;
    }

    wifiTentativas++;
    lastWifiAttempt = millis();
    WiFi.disconnect();
    delay(100);
    WiFi.mode(WIFI_STA);
    WiFi.begin(wifi_ssid.c_str(), wifi_password.c_str());
    addLog(1, "WIFI", "Tentativa de reconexao " + String(wifiTentativas));
  }
}

void handleRoot() {
  server.send(200, "text/html", webHTML);
}

void handleAPIData() {
  StaticJsonDocument<512> doc;

  float voltage = 0, current = 0, power = 0, energy = 0, frequency = 0, pf = 0;

  if (xSemaphoreTake(gPowerMutex, pdMS_TO_TICKS(20)) == pdTRUE) {
    voltage = lastGoodTensao;
    current = currentValue;
    power = powerValue;
    energy = energyValue;
    frequency = frequencyValue;
    pf = powerFactorValue;
    xSemaphoreGive(gPowerMutex);
  }

  unsigned long uptime = millis() / 1000;
  char uptimeStr[24];
  sprintf(uptimeStr, "Uptime: %02lu:%02lu:%02lu", uptime / 3600, (uptime % 3600) / 60, uptime % 60);

  doc["voltage"] = voltage;
  doc["current"] = current;
  doc["frequency"] = frequency;
  doc["power"] = power;
  doc["energy"] = energy;
  doc["pf"] = pf;
  doc["minVoltage"] = (minVoltage == 999 ? 0 : minVoltage);
  doc["maxVoltage"] = maxVoltage;
  doc["maxCurrent"] = maxCurrent;
  doc["temp"] = temperatureRead();
  doc["relay"] = sistemaLigado;
  doc["manual"] = bloqueioManual;
  doc["condition"] = condicao;
  doc["wifiConnected"] = WiFi.status() == WL_CONNECTED;
  doc["uptimeStr"] = uptimeStr;

  String out;
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}

void handleAPIConfig() {
  if (server.method() == HTTP_GET) {
    StaticJsonDocument<384> doc;
    doc["v_min"] = v_min;
    doc["v_max"] = v_max;
    doc["i_max"] = i_max;
    doc["delay"] = delay_religar;
    String out;
    serializeJson(doc, out);
    server.send(200, "application/json", out);
    return;
  }

  if (server.method() == HTTP_POST) {
    if (!server.hasArg("plain")) {
      server.send(400, "application/json", "{\"success\":false}");
      return;
    }

    StaticJsonDocument<384> doc;
    if (deserializeJson(doc, server.arg("plain"))) {
      server.send(400, "application/json", "{\"success\":false}");
      return;
    }

    if (xSemaphoreTake(gConfigMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
      if (doc.containsKey("v_min")) v_min = round(((float)doc["v_min"]) / 5) * 5;
      if (doc.containsKey("v_max")) v_max = round(((float)doc["v_max"]) / 5) * 5;
      if (doc.containsKey("i_max")) i_max = round(((float)doc["i_max"]) / 0.5) * 0.5;
      if (doc.containsKey("delay")) delay_religar = doc["delay"];

      if (v_min < 50) v_min = 50;
      if (v_min > 300) v_min = 300;
      if (v_max < 50) v_max = 50;
      if (v_max > 300) v_max = 300;
      if (v_min >= v_max) v_max = v_min + 5;
      if (v_max > 300) {
        v_max = 300;
        v_min = 295;
      }

      if (i_max < 0.5) i_max = 0.5;
      if (i_max > 100) i_max = 100;

      if (delay_religar < 0.5) delay_religar = 0.5;
      if (delay_religar > 120) delay_religar = 120;
      delayMs = delay_religar * 60000;

      xSemaphoreGive(gConfigMutex);
    }

    salvarConfig();
    addLog(0, "CONFIG", "Configuracao salva via web");
    server.send(200, "application/json", "{\"success\":true}");
  }
}

void handleAPIRestart() {
  server.send(200, "application/json", "{\"success\":true}");
  salvarLogsLittleFS();
  delay(300);
  ESP.restart();
}

void handleAPIRelay() {
  if (!server.hasArg("plain")) {
    server.send(400, "application/json", "{\"success\":false}");
    return;
  }

  StaticJsonDocument<128> doc;
  if (deserializeJson(doc, server.arg("plain")) || !doc.containsKey("on")) {
    server.send(400, "application/json", "{\"success\":false}");
    return;
  }

  bool ligar = doc["on"];

  if (ligar) {
    float tensao = 0, corrente = 0;
    if (xSemaphoreTake(gPowerMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      tensao = lastGoodTensao;
      corrente = currentValue;
      xSemaphoreGive(gPowerMutex);
    }

    if (isnan(tensao) || tensao < v_min || tensao > v_max || corrente > i_max) {
      server.send(409, "application/json",
        "{\"success\":false,\"message\":\"Tensao ou corrente fora dos limites\"}");
      return;
    }

    bloqueioManual = false;
    estado = 2;
    sistemaLigado = true;
    lcdPauseUntil = millis() + 700;
    digitalWrite(PIN_RELE1, HIGH);
    lcdRecoveryRequested = true;
    addLog(0, "WEB", "Contator ligado pela interface web");
  } else {
    bloqueioManual = true;
    estado = 0;
    startDelay = 0;
    sistemaLigado = false;
    digitalWrite(PIN_RELE1, LOW);
    addLog(0, "WEB", "Contator desligado pela interface web");
  }

  server.send(200, "application/json", "{\"success\":true}");
}

void handleAPILogs() {
  DynamicJsonDocument doc(8192);
  JsonArray array = doc.to<JsonArray>();

  for (int i = 0; i < logCount; i++) {
    int idx = (logIndex - 1 - i + MAX_LOGS) % MAX_LOGS;
    JsonObject obj = array.createNestedObject();
    obj["ts"] = logs[idx].timestamp;
    obj["sev"] = logs[idx].severity;
    obj["type"] = logs[idx].type;
    obj["msg"] = logs[idx].message;
  }

  String out;
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}

void handleAPILogsClear() {
  logIndex = 0;
  logCount = 0;

  for (int i = 0; i < MAX_LOGS; i++) {
    logs[i].timestamp = 0;
    logs[i].severity = 0;
    logs[i].type = "";
    logs[i].message = "";
  }

  if (LittleFS.exists("/logs.json")) LittleFS.remove("/logs.json");

  addLog(0, "LOGS", "Logs apagados pelo usuario");
  server.send(200, "application/json", "{\"success\":true}");
}

String historyDayToFile(String day) {
  day.replace("-", "");
  return "/hist_" + day + ".csv";
}

void handleAPIHistory() {
  if (server.hasArg("day") && server.arg("day").length() >= 10) {
    String day = server.arg("day");
    String path = historyDayToFile(day);

    if (!LittleFS.exists(path)) {
      server.send(200, "application/json", "{\"success\":true,\"count\":0,\"intervalMs\":60000,\"points\":[]}");
      return;
    }

    File file = LittleFS.open(path, "r");
    if (!file) {
      server.send(500, "application/json", "{\"success\":false,\"error\":\"erro ao abrir historico\"}");
      return;
    }

    int total = 0;
    while (file.available()) {
      String line = file.readStringUntil('\n');
      line.trim();
      if (line.length() > 5) total++;
    }
    file.close();

    int step = 1;
    if (total > HISTORY_DAILY_MAX_POINTS) step = (total + HISTORY_DAILY_MAX_POINTS - 1) / HISTORY_DAILY_MAX_POINTS;

    String out;
    out.reserve(18000);
    out = "{\"success\":true,\"count\":" + String(total) + ",\"intervalMs\":60000,\"points\":[";

    file = LittleFS.open(path, "r");
    int lineNo = 0;
    int added = 0;
    bool first = true;

    while (file.available()) {
      String line = file.readStringUntil('\n');
      line.trim();
      if (line.length() <= 5) continue;

      bool take = (lineNo % step == 0) || (lineNo == total - 1);
      lineNo++;
      if (!take) continue;
      if (added >= HISTORY_DAILY_MAX_POINTS && lineNo < total) continue;

      int p1 = line.indexOf(',');
      int p2 = line.indexOf(',', p1 + 1);
      int p3 = line.indexOf(',', p2 + 1);
      int p4 = line.indexOf(',', p3 + 1);

      if (p1 < 0 || p2 < 0 || p3 < 0 || p4 < 0) continue;

      String ts = line.substring(0, p1);
      String v = line.substring(p1 + 1, p2);
      String i = line.substring(p2 + 1, p3);
      String relay = line.substring(p3 + 1, p4);
      String cond = line.substring(p4 + 1);

      if (!first) out += ",";
      first = false;

      out += "{\"ts\":" + ts;
      out += ",\"v\":" + v;
      out += ",\"i\":" + i;
      out += ",\"relay\":" + relay;
      out += ",\"cond\":" + cond + "}";
      added++;
    }

    file.close();
    out += "]}";
    server.send(200, "application/json", out);
    return;
  }

  DynamicJsonDocument doc(24576);

  doc["success"] = true;
  doc["count"] = historyCount;
  doc["intervalMs"] = HISTORY_INTERVAL_MS;

  JsonArray arr = doc.createNestedArray("points");

  int start = (historyIndex - historyCount + HISTORY_SIZE) % HISTORY_SIZE;

  for (int i = 0; i < historyCount; i++) {
    int idx = (start + i) % HISTORY_SIZE;
    JsonObject o = arr.createNestedObject();
    o["ts"] = historyBuffer[idx].timestamp;
    o["v"] = historyBuffer[idx].voltage;
    o["i"] = historyBuffer[idx].current;
    o["relay"] = historyBuffer[idx].relay;
    o["cond"] = historyBuffer[idx].conditionCode;
  }

  String out;
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}

void handleAPIHistoryDays() {
  String out = "{\"success\":true,\"days\":[";
  bool first = true;

  File root = LittleFS.open("/");
  File file = root.openNextFile();

  while (file) {
    String name = String(file.name());
    if (!name.startsWith("/")) name = "/" + name;
    if (name.startsWith("/hist_") && name.endsWith(".csv") && name.length() >= 18) {
      String d = name.substring(6, 14);
      String formatted = d.substring(0, 4) + "-" + d.substring(4, 6) + "-" + d.substring(6, 8);
      if (!first) out += ",";
      first = false;
      out += "\"" + formatted + "\"";
    }
    file = root.openNextFile();
  }

  if (ntpSincronizado) {
    struct tm timeinfo;
    if (getLocalTime(&timeinfo, 100)) {
      char dayBuf[11];
      strftime(dayBuf, sizeof(dayBuf), "%Y-%m-%d", &timeinfo);
      String today = String(dayBuf);
      if (out.indexOf(today) < 0) {
        if (!first) out += ",";
        out += "\"" + today + "\"";
      }
    }
  }

  out += "]}";
  server.send(200, "application/json", out);
}


void handleAPISysInfo() {
  StaticJsonDocument<384> doc;
  doc["version"] = "2.1";
  doc["chip"] = ESP.getChipModel();
  doc["cpuFreq"] = ESP.getCpuFreqMHz();
  doc["heapFree"] = ESP.getFreeHeap();
  doc["heapMin"] = ESP.getMinFreeHeap();
  doc["flashSize"] = ESP.getFlashChipSize();
  doc["mac"] = WiFi.macAddress();
  doc["ip"] = apModeActive ? WiFi.softAPIP().toString() : WiFi.localIP().toString();

  String out;
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}

void handleWifiStatus() {
  StaticJsonDocument<256> doc;
  doc["connected"] = WiFi.status() == WL_CONNECTED;
  doc["ssid"] = WiFi.status() == WL_CONNECTED ? WiFi.SSID() : String("");
  doc["ip"] = apModeActive ? WiFi.softAPIP().toString() : WiFi.localIP().toString();

  String out;
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}

void handleWifiScan() {
  if (scanInProgress) {
    int n = WiFi.scanComplete();

    if (n == -1) {
      if (millis() - scanStartTime > WIFI_SCAN_TIMEOUT) {
        WiFi.scanDelete();
        scanInProgress = false;
        scanCooldownUntil = millis() + 800;
        server.send(202, "application/json", "{\"success\":true,\"scanning\":true,\"message\":\"scan reiniciando apos timeout\"}");
        return;
      }

      server.send(202, "application/json", "{\"success\":true,\"scanning\":true,\"message\":\"escaneando\"}");
      return;
    }

    if (n < 0) {
      WiFi.scanDelete();
      scanInProgress = false;
      scanCooldownUntil = millis() + 1000;
      server.send(202, "application/json", "{\"success\":true,\"scanning\":true,\"message\":\"limpando scan anterior\"}");
      return;
    }

    DynamicJsonDocument doc(8192);
    doc["success"] = true;
    doc["scanning"] = false;
    JsonArray arr = doc.createNestedArray("networks");

    int limite = n;
    if (limite > 25) limite = 25;

    for (int i = 0; i < limite; i++) {
      JsonObject o = arr.createNestedObject();
      o["ssid"] = WiFi.SSID(i);
      o["rssi"] = WiFi.RSSI(i);
      o["encrypted"] = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
    }

    WiFi.scanDelete();
    scanInProgress = false;
    scanCooldownUntil = millis() + WIFI_SCAN_COOLDOWN;

    String out;
    serializeJson(doc, out);
    server.send(200, "application/json", out);
    return;
  }

  if (millis() < scanCooldownUntil) {
    server.send(202, "application/json", "{\"success\":true,\"scanning\":true,\"message\":\"aguardando modulo wifi\"}");
    return;
  }

  if (apModeActive) {
    WiFi.mode(WIFI_AP_STA);
  } else if (WiFi.status() != WL_CONNECTED) {
    WiFi.mode(WIFI_STA);
  }

  WiFi.scanDelete();
  delay(20);

  int ret = WiFi.scanNetworks(true, true, false, 180);

  if (ret == -1) {
    scanInProgress = true;
    scanStartTime = millis();
    server.send(202, "application/json", "{\"success\":true,\"scanning\":true,\"message\":\"scan iniciado\"}");
    return;
  }

  if (ret >= 0) {
    DynamicJsonDocument doc(8192);
    doc["success"] = true;
    doc["scanning"] = false;
    JsonArray arr = doc.createNestedArray("networks");

    int limite = ret;
    if (limite > 25) limite = 25;

    for (int i = 0; i < limite; i++) {
      JsonObject o = arr.createNestedObject();
      o["ssid"] = WiFi.SSID(i);
      o["rssi"] = WiFi.RSSI(i);
      o["encrypted"] = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
    }

    WiFi.scanDelete();
    scanCooldownUntil = millis() + WIFI_SCAN_COOLDOWN;

    String out;
    serializeJson(doc, out);
    server.send(200, "application/json", out);
    return;
  }

  WiFi.scanDelete();
  scanInProgress = false;
  scanCooldownUntil = millis() + 1000;
  server.send(202, "application/json", "{\"success\":true,\"scanning\":true,\"message\":\"driver wifi ocupado, tentando novamente\"}");
}

void handleWifiSave() {
  if (!server.hasArg("plain")) {
    server.send(400, "application/json", "{\"success\":false}");
    return;
  }

  StaticJsonDocument<256> doc;
  if (deserializeJson(doc, server.arg("plain"))) {
    server.send(400, "application/json", "{\"success\":false}");
    return;
  }

  String ssid = doc["ssid"] | "";
  String password = doc["password"] | "";

  if (ssid.length() == 0) {
    server.send(400, "application/json", "{\"success\":false,\"error\":\"ssid vazio\"}");
    return;
  }

  preferences.begin("esp32prot", false);
  preferences.putString("wifi_ssid", ssid);
  preferences.putString("wifi_pass", password);
  preferences.end();

  pendingSSID = ssid;
  pendingPassword = password;
  wifiReconfigPending = true;

  server.send(200, "application/json", "{\"success\":true,\"message\":\"WiFi salvo. Reconectando...\"}");
}

void handleWifiReset() {
  preferences.begin("esp32prot", false);
  preferences.putString("wifi_ssid", "");
  preferences.putString("wifi_pass", "");
  preferences.end();

  pendingSSID = "";
  pendingPassword = "";
  wifiReconfigPending = true;

  server.send(200, "application/json", "{\"success\":true,\"message\":\"Voltando para AP mode\"}");
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  msg.toLowerCase();

  if (String(topic) == mqtt_topic_command) {
    if (msg.indexOf("relay") != -1) {
      if (msg.indexOf("off") != -1 || msg.indexOf("0") != -1) {
        bloqueioManual = true;
        estado = 0;
        startDelay = 0;
        sistemaLigado = false;
        digitalWrite(PIN_RELE1, LOW);
        addLog(0, "MQTT", "Comando relay off");
      } else if (msg.indexOf("on") != -1 || msg.indexOf("1") != -1) {
        bloqueioManual = false;
        estado = 2;
        sistemaLigado = true;
        lcdPauseUntil = millis() + 700;
        digitalWrite(PIN_RELE1, HIGH);
        lcdRecoveryRequested = true;
        addLog(0, "MQTT", "Comando relay on");
      }
    }

    if (msg.indexOf("restart") != -1) ESP.restart();
  }
}

void reconnectMQTT() {
  if (!mqtt_enabled || client.connected() || WiFi.status() != WL_CONNECTED) return;
  static uint8_t falhasMqtt = 0;
  unsigned long intervaloMqtt = 5000UL << (falhasMqtt > 3 ? 3 : falhasMqtt);  // 5s, 10s, 20s, 40s
  if (millis() - lastReconnectAttempt < intervaloMqtt) return;

  lastReconnectAttempt = millis();
  client.setServer(mqtt_server.c_str(), mqtt_port);

  String clientId = "ESP32-Protector-" + String(random(0xffff), HEX);
  bool connected = false;

  if (mqtt_user.length() > 0) connected = client.connect(clientId.c_str(), mqtt_user.c_str(), mqtt_password.c_str());
  else connected = client.connect(clientId.c_str());

  if (connected) {
    client.subscribe(mqtt_topic_command);
    client.subscribe(mqtt_topic_config);
    addLog(0, "MQTT", "Conectado");
    falhasMqtt = 0;
  } else if (falhasMqtt < 10) {
    falhasMqtt++;
  }
}

void enviarTelemetria(float tensao) {
  if (!mqtt_enabled || !client.connected()) return;

  String payload = "{";
  payload += "\"tensao\":" + String(tensao, 0);
  payload += ",\"corrente\":" + String(currentValue, 2);
  payload += ",\"potencia\":" + String(powerValue, 1);
  payload += ",\"energia\":" + String(energyValue, 3);
  payload += ",\"frequencia\":" + String(frequencyValue, 2);
  payload += ",\"fator_potencia\":" + String(powerFactorValue, 2);
  payload += ",\"status\":\"" + String(sistemaLigado ? "ON" : "OFF") + "\"";
  payload += ",\"condicao\":\"" + condicao + "\"";
  payload += "}";

  client.publish(mqtt_topic_telemetry, payload.c_str());
}

void enviarAlarme(int codigo, const char* mensagem) {
  if (!mqtt_enabled || !client.connected()) return;

  String payload = "{\"codigo\":" + String(codigo) + ",\"mensagem\":\"" + String(mensagem) + "\",\"tensao\":" + String(lastGoodTensao, 0) + "}";
  client.publish(mqtt_topic_alarm, payload.c_str());
}

struct ButtonState {
  uint8_t pin;
  bool stableState;
  bool lastRawState;
  unsigned long lastRawChange;
  unsigned long pressedAt;
  unsigned long lastRepeatAt;
  bool longSent;
};

ButtonState btnUp     = { BTN_UP, HIGH, HIGH, 0, 0, 0, false };
ButtonState btnDown   = { BTN_DOWN, HIGH, HIGH, 0, 0, 0, false };
ButtonState btnSelect = { BTN_SELECT, HIGH, HIGH, 0, 0, 0, false };

bool comboActive = false;
uint8_t pendingSingleEvent = 0;
unsigned long pendingSingleSince = 0;

void sendButtonEvent(uint8_t evento) {
  if (buttonEventQueue != NULL) {
    xQueueSend(buttonEventQueue, &evento, 0);
  }
}

void initButtonState(ButtonState &btn) {
  pinMode(btn.pin, INPUT_PULLUP);

  bool raw = digitalRead(btn.pin);
  btn.stableState = raw;
  btn.lastRawState = raw;
  btn.lastRawChange = millis();
  btn.pressedAt = 0;
  btn.lastRepeatAt = 0;
  btn.longSent = false;
}

void updateButtonDebounce(ButtonState &btn, unsigned long now, bool &pressedEdge, bool &releasedEdge) {
  pressedEdge = false;
  releasedEdge = false;

  bool raw = digitalRead(btn.pin);

  if (raw != btn.lastRawState) {
    btn.lastRawState = raw;
    btn.lastRawChange = now;
  }

  if ((now - btn.lastRawChange) >= DEBOUNCE_MS) {
    if (raw != btn.stableState) {
      btn.stableState = raw;

      if (btn.stableState == LOW) {
        btn.pressedAt = now;
        btn.lastRepeatAt = now;
        btn.longSent = false;
        pressedEdge = true;
      } else {
        releasedEdge = true;
      }
    }
  }
}

void tarefaBotoes(void* parameter) {
  initButtonState(btnUp);
  initButtonState(btnDown);
  initButtonState(btnSelect);

  for (;;) {
    unsigned long now = millis();

    bool upPressedEdge = false;
    bool upReleasedEdge = false;
    bool downPressedEdge = false;
    bool downReleasedEdge = false;
    bool selectPressedEdge = false;
    bool selectReleasedEdge = false;

    updateButtonDebounce(btnUp, now, upPressedEdge, upReleasedEdge);
    updateButtonDebounce(btnDown, now, downPressedEdge, downReleasedEdge);
    updateButtonDebounce(btnSelect, now, selectPressedEdge, selectReleasedEdge);

    if (upPressedEdge || upReleasedEdge ||
        downPressedEdge || downReleasedEdge ||
        selectPressedEdge || selectReleasedEdge ||
        btnUp.stableState == LOW ||
        btnDown.stableState == LOW ||
        btnSelect.stableState == LOW) {
      lastActivityTime = now;
    }

    if (btnUp.stableState == LOW && btnDown.stableState == LOW) {
      unsigned long diff = (btnUp.pressedAt > btnDown.pressedAt)
                           ? (btnUp.pressedAt - btnDown.pressedAt)
                           : (btnDown.pressedAt - btnUp.pressedAt);

      if (!comboActive && diff <= COMBO_WINDOW_MS) {
        comboActive = true;
        pendingSingleEvent = 0;
        sendButtonEvent(EVT_COMBO);
      }
    }

    if (btnUp.stableState == HIGH && btnDown.stableState == HIGH) {
      comboActive = false;
    }

    if (!comboActive) {
      if (upPressedEdge) {
        pendingSingleEvent = EVT_UP;
        pendingSingleSince = now;
      }

      if (downPressedEdge) {
        pendingSingleEvent = EVT_DOWN;
        pendingSingleSince = now;
      }

      if (upReleasedEdge && pendingSingleEvent == EVT_UP) {
        sendButtonEvent(EVT_UP);
        pendingSingleEvent = 0;
      }

      if (downReleasedEdge && pendingSingleEvent == EVT_DOWN) {
        sendButtonEvent(EVT_DOWN);
        pendingSingleEvent = 0;
      }

      if (pendingSingleEvent != 0 && (now - pendingSingleSince) >= COMBO_WINDOW_MS) {
        sendButtonEvent(pendingSingleEvent);

        if (pendingSingleEvent == EVT_UP) btnUp.lastRepeatAt = now;
        else if (pendingSingleEvent == EVT_DOWN) btnDown.lastRepeatAt = now;

        pendingSingleEvent = 0;
      }

      if (btnUp.stableState == LOW && pendingSingleEvent != EVT_UP) {
        if ((now - btnUp.pressedAt) >= REPEAT_START_MS &&
            (now - btnUp.lastRepeatAt) >= REPEAT_INTERVAL_MS) {
          sendButtonEvent(EVT_UP);
          btnUp.lastRepeatAt = now;
        }
      }

      if (btnDown.stableState == LOW && pendingSingleEvent != EVT_DOWN) {
        if ((now - btnDown.pressedAt) >= REPEAT_START_MS &&
            (now - btnDown.lastRepeatAt) >= REPEAT_INTERVAL_MS) {
          sendButtonEvent(EVT_DOWN);
          btnDown.lastRepeatAt = now;
        }
      }
    }

    if (btnSelect.stableState == LOW && !btnSelect.longSent) {
      if ((now - btnSelect.pressedAt) >= LONG_PRESS_MS) {
        btnSelect.longSent = true;
        sendButtonEvent(EVT_LONG_SELECT);
      }
    }

    if (selectReleasedEdge) {
      unsigned long pressDuration = now - btnSelect.pressedAt;

      if (!btnSelect.longSent && pressDuration >= 30) {
        sendButtonEvent(EVT_SELECT);
      }

      btnSelect.longSent = false;
    }

    vTaskDelay(pdMS_TO_TICKS(1));
  }
}

void tarefaEventos(void* parameter) {
  uint8_t evento;

  for (;;) {
    if (xQueueReceive(buttonEventQueue, &evento, pdMS_TO_TICKS(20)) == pdTRUE) {
      processButtonEvent(evento);
    }

    vTaskDelay(pdMS_TO_TICKS(1));
  }
}

void processButtonEvent(uint8_t evento) {
  lastActivityTime = millis();

  Serial.printf("[BTN] Evento recebido: %u\n", evento);

  switch (evento) {
    case EVT_UP:
      menuManager.handleAction(1);
      break;

    case EVT_DOWN:
      menuManager.handleAction(2);
      break;

    case EVT_SELECT:
      menuManager.handleAction(3);
      break;

    case EVT_LONG_SELECT:
      menuManager.handleAction(4);
      break;

    case EVT_COMBO:
      menuManager.handleAction(5);
      break;
  }

  menuDirty = true;
}

void tarefaLCD(void* parameter) {
  unsigned long lastUpdate = 0;

  recuperarLCD();
  lastLCDRecovery = millis();

  updateLCDLine(0, "   CONTROLADOR    ");
  updateLCDLine(1, "   TENSAO V2      ");
  updateLCDLine(2, "  INICIALIZANDO   ");
  updateLCDLine(3, "                  ");

  delay(2000);
  resetLCDSafe();

  for (;;) {
    unsigned long now = millis();

    bool algumBotaoPressionado =
      (digitalRead(BTN_UP) == LOW ||
       digitalRead(BTN_DOWN) == LOW ||
       digitalRead(BTN_SELECT) == LOW);

    if (algumBotaoPressionado) {
      lastActivityTime = now;
    }

    if (now < lcdPauseUntil) {
      vTaskDelay(pdMS_TO_TICKS(10));
      continue;
    }

    if (lcdRecoveryRequested) {
      lcdRecoveryRequested = false;
      lastLCDRecovery = now;
      recuperarLCD();
    }

    if (now - lastLCDRecovery >= LCD_RECOVERY_INTERVAL) {
      lastLCDRecovery = now;
      recuperarLCD();
    }

    if (now - lastUpdate >= SCREEN_UPDATE_INTERVAL || menuDirty) {
      lastUpdate = now;
      menuDirty = false;

      if (currentScreen != SCREEN_MAIN &&
          !algumBotaoPressionado &&
          (now - lastActivityTime > MENU_TIMEOUT)) {
        currentScreen = SCREEN_MAIN;
        inEditMode = false;
        resetLCDSafe();
        addLog(0, "MENU", "Timeout do menu");
      }

      menuManager.renderScreen();
    }

    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void tarefaBuzzer(void* parameter) {
  for (;;) {
    int comando = 0;
    unsigned long inicio = 0, duracao = 0;

    if (xSemaphoreTake(gBuzzerMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
      comando = buzzerComando;
      inicio = buzzerInicio;
      duracao = buzzerDuracao;
      xSemaphoreGive(gBuzzerMutex);
    }

    unsigned long agora = millis();

    if (comando == 1) {
      if (agora - inicio < duracao) digitalWrite(PIN_BUZZER, HIGH);
      else {
        digitalWrite(PIN_BUZZER, LOW);
        if (xSemaphoreTake(gBuzzerMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
          if (buzzerComando == 1) buzzerComando = 0;
          xSemaphoreGive(gBuzzerMutex);
        }
      }
    } else if (comando == 2) {
      digitalWrite(PIN_BUZZER, HIGH);
    } else {
      digitalWrite(PIN_BUZZER, LOW);
    }

    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

String tempoRestante() {
  if (estado != 1) return "0:00";

  unsigned long passou = millis() - startDelay;
  if (passou >= delayMs) return "0:00";

  unsigned long restante = delayMs - passou;
  int m = (restante / 1000) / 60;
  int s = (restante / 1000) % 60;

  char buf[10];
  sprintf(buf, "%d:%02d", m, s);
  return String(buf);
}

unsigned long tempoRestanteSegundos() {
  if (estado != 1) return 0;

  unsigned long passou = millis() - startDelay;
  if (passou >= delayMs) return 0;

  return (delayMs - passou) / 1000;
}

void controlarBuzzer() {
  unsigned long restanteSeg = tempoRestanteSegundos();
  static unsigned long ultimoBeepCurto = 0;
  static bool beepAtivo = false;

  if (estado == 1) {
    if (restanteSeg <= 10 && restanteSeg > 0) {
      if (!beepAtivo || buzzerComando != 2) {
        buzzerBeepLongo();
        beepAtivo = true;
      }
    } else if (restanteSeg > 0) {
      if (!beepAtivo && millis() - ultimoBeepCurto >= 2000) {
        buzzerBeepCurto(120);
        ultimoBeepCurto = millis();
        beepAtivo = true;
      }

      if (beepAtivo && buzzerComando == 0) beepAtivo = false;
    } else {
      buzzerDesligar();
      beepAtivo = false;
    }
  } else {
    buzzerDesligar();
    beepAtivo = false;
  }
}

void registrarHistorico(float tensao) {
  if (millis() - lastHistorySample < HISTORY_INTERVAL_MS) return;
  lastHistorySample = millis();

  float corrente = 0;

  if (xSemaphoreTake(gPowerMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
    corrente = currentValue;
    xSemaphoreGive(gPowerMutex);
  }

  uint8_t condCode = 3;
  if (condicao == "NORMAL") condCode = 0;
  else if (condicao == "UNDER") condCode = 1;
  else if (condicao == "OVER") condCode = 2;
  else if (condicao == "OVERCURRENT") condCode = 4;
  else condCode = 3;

  unsigned long ts;
  if (ntpSincronizado) ts = (unsigned long)time(nullptr);
  else ts = millis() / 1000;

  historyBuffer[historyIndex].timestamp = ts;
  historyBuffer[historyIndex].voltage = tensao;
  historyBuffer[historyIndex].current = corrente;
  historyBuffer[historyIndex].relay = sistemaLigado;
  historyBuffer[historyIndex].conditionCode = condCode;

  historyIndex = (historyIndex + 1) % HISTORY_SIZE;
  if (historyCount < HISTORY_SIZE) historyCount++;

  if (ntpSincronizado && (millis() - lastHistoryFileSave >= HISTORY_FILE_INTERVAL_MS)) {
    lastHistoryFileSave = millis();
    salvarHistoricoDia(ts, tensao, corrente, sistemaLigado, condCode);
  }
}

void salvarHistoricoDia(unsigned long ts, float tensao, float corrente, bool relay, uint8_t condCode) {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 100)) return;

  char fileName[24];
  strftime(fileName, sizeof(fileName), "/hist_%Y%m%d.csv", &timeinfo);

  File file = LittleFS.open(fileName, "a");
  if (!file) {
    Serial.println("[HIST] Erro ao abrir arquivo diario");
    return;
  }

  file.printf("%lu,%.1f,%.2f,%s,%u\n",
              ts,
              tensao,
              corrente,
              relay ? "true" : "false",
              condCode);
  file.close();
}

void atualizarCondicao(float tensao, float corrente) {
  String oldCond = condicao;

  if (tensao == 0 || tensao < 50) {
    condicao = "SENSOR_FAIL";
    if (oldCond != "SENSOR_FAIL") {
      enviarAlarme(6, "Falha no sensor PZEM");
      addLog(2, "ALARM", "Falha no sensor");
    }
    return;
  }

  if (tensao < v_min) {
    condicao = "UNDER";
    if (oldCond != "UNDER") {
      enviarAlarme(1, "Subtensao");
      addLog(1, "ALARM", "Subtensao");
    }
  } else if (tensao > v_max) {
    condicao = "OVER";
    if (oldCond != "OVER") {
      enviarAlarme(2, "Sobretensao");
      addLog(1, "ALARM", "Sobretensao");
    }
  } else if (corrente > i_max) {
    condicao = "OVERCURRENT";
    if (oldCond != "OVERCURRENT") {
      enviarAlarme(3, "Sobrecorrente");
      addLog(1, "ALARM", "Sobrecorrente");
    }
  } else {
    condicao = "NORMAL";
    if (oldCond != "NORMAL" && oldCond != "SENSOR_FAIL") addLog(0, "ALARM", "Sistema normalizado");
  }
}

void desligarReleRapidoPorTensao(float tensao) {
  bool leituraInvalida = isnan(tensao);
  bool tensaoFora = leituraInvalida || tensao < v_min || tensao > v_max;

  if (!tensaoFora) return;

  if (sistemaLigado || estado != 0) {
    digitalWrite(PIN_RELE1, LOW);
    sistemaLigado = false;
    estado = 0;
    startDelay = 0;

    unsigned long agora = millis();
    if (agora - ultimoTripRapidoTensao >= INTERVALO_LOG_TRIP_RAPIDO) {
      ultimoTripRapidoTensao = agora;

      if (leituraInvalida) {
        addLog(1, "FAST_TRIP", "Rele desligado rapido: leitura PZEM invalida");
      } else if (tensao < v_min) {
        addLog(1, "FAST_TRIP", "Rele desligado rapido: subtensao " + String(tensao, 0) + "V");
      } else {
        addLog(1, "FAST_TRIP", "Rele desligado rapido: sobretensao " + String(tensao, 0) + "V");
      }
    }
  }
}

void controle(float tensao, float corrente) {
  if (bloqueioManual) {
    if (sistemaLigado || estado != 0) {
      estado = 0;
      startDelay = 0;
      sistemaLigado = false;
      digitalWrite(PIN_RELE1, LOW);
    }
    return;
  }

  bool tensaoZero = (tensao == 0 || tensao < 50);
  bool tensaoFora = tensaoZero || tensao < v_min || tensao > v_max;
  bool correnteAlta = corrente > i_max;
  bool fora = tensaoFora || correnteAlta;

  if (fora) {
    if (sistemaLigado || estado != 0) {
      estado = 0;
      startDelay = 0;
      sistemaLigado = false;
      digitalWrite(PIN_RELE1, LOW);

      if (correnteAlta) addLog(1, "CONTROL", "Rele desligado por corrente alta");
      else addLog(1, "CONTROL", "Rele desligado por tensao fora");
    }
    return;
  }

  switch (estado) {
    case 0:
      estado = 1;
      startDelay = millis();
      sistemaLigado = false;
      digitalWrite(PIN_RELE1, LOW);
      addLog(0, "CONTROL", "Aguardando religar");
      break;

    case 1:
      if (millis() - startDelay >= delayMs) {
        estado = 2;
        sistemaLigado = true;
        lcdPauseUntil = millis() + 700;
        digitalWrite(PIN_RELE1, HIGH);
        lcdRecoveryRequested = true;
        addLog(0, "CONTROL", "Rele ligado apos delay");
      } else {
        sistemaLigado = false;
        digitalWrite(PIN_RELE1, LOW);
      }
      break;

    case 2:
      if (!sistemaLigado) {
        lcdPauseUntil = millis() + 700;
        digitalWrite(PIN_RELE1, HIGH);
        lcdRecoveryRequested = true;
      }
      sistemaLigado = true;
      break;
  }
}

void sinalizacao(float tensao) {
  if (condicao == "NORMAL") {
    digitalWrite(PIN_RELE_NORMAL, HIGH);
    digitalWrite(PIN_RELE_UNDER, LOW);
    digitalWrite(PIN_RELE_OVER, LOW);
  } else if (condicao == "UNDER") {
    digitalWrite(PIN_RELE_NORMAL, LOW);
    digitalWrite(PIN_RELE_UNDER, HIGH);
    digitalWrite(PIN_RELE_OVER, LOW);
  } else if (condicao == "OVER" || condicao == "OVERCURRENT") {
    digitalWrite(PIN_RELE_NORMAL, LOW);
    digitalWrite(PIN_RELE_UNDER, LOW);
    digitalWrite(PIN_RELE_OVER, HIGH);
  } else {
    digitalWrite(PIN_RELE_NORMAL, LOW);
    digitalWrite(PIN_RELE_UNDER, HIGH);
    digitalWrite(PIN_RELE_OVER, LOW);
  }
}

void IRAM_ATTR zeroCrossISR() {
  ultimoPulso = millis();
}

void tarefaZeroCross(void* parameter) {
  pinMode(ZERO_CROSS_PIN, INPUT);
  pinMode(ZeroCrossRelay, OUTPUT);
  pinMode(PIN_RELE2, OUTPUT);

  attachInterrupt(digitalPinToInterrupt(ZERO_CROSS_PIN), zeroCrossISR, RISING);

  digitalWrite(ZeroCrossRelay, LOW);
  digitalWrite(PIN_RELE2, LOW);

  bool contando = false;

  for (;;) {
    unsigned long agora = millis();

    if (agora - ultimoPulso < timeout) {
      if (!contando) {
        ultimoPulso1 = agora;
        contando = true;
      }

      if (agora - ultimoPulso1 >= timeon) {
        digitalWrite(ZeroCrossRelay, HIGH);
        digitalWrite(PIN_RELE2, HIGH);
      }
    } else {
      digitalWrite(ZeroCrossRelay, LOW);
      digitalWrite(PIN_RELE2, LOW);
      contando = false;
    }

    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

void tarefaPZEM(void* parameter) {
  int falhasConsecutivas = 0;
  int cicloLeitura = 0;

  const TickType_t PZEM_FAST_DELAY = pdMS_TO_TICKS(20);
  const int FULL_READ_EVERY = 8;

  for (;;) {
    float tensao = pzem.voltage();
    bool leituraNumerica = !isnan(tensao);

    if (leituraNumerica) {
      falhasConsecutivas = 0;
      lastSensorOkTime = millis();

      if (xSemaphoreTake(gPowerMutex, pdMS_TO_TICKS(20)) == pdTRUE) {
        lastGoodTensao = tensao;

        if (tensao > maxVoltage && tensao < 400) maxVoltage = tensao;
        if (tensao < minVoltage && tensao > 0) minVoltage = tensao;

        xSemaphoreGive(gPowerMutex);
      }

      if (tensao < v_min || tensao > v_max) {
        desligarReleRapidoPorTensao(tensao);
      }

      cicloLeitura++;
      if (cicloLeitura >= FULL_READ_EVERY) {
        cicloLeitura = 0;

        float corrente = pzem.current();
        float potencia = pzem.power();
        float energia = pzem.energy();
        float frequencia = pzem.frequency();
        float fp = pzem.pf();

        if (xSemaphoreTake(gPowerMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
          if (!isnan(corrente)) currentValue = corrente;
          if (!isnan(potencia)) powerValue = potencia;
          if (!isnan(energia)) energyValue = energia;
          if (!isnan(frequencia)) frequencyValue = frequencia;
          if (!isnan(fp)) powerFactorValue = fp;

          if (currentValue > maxCurrent && currentValue < 100) maxCurrent = currentValue;

          xSemaphoreGive(gPowerMutex);
        }

        if (!isnan(corrente) && corrente > i_max) {
          if (sistemaLigado || estado != 0) {
            digitalWrite(PIN_RELE1, LOW);
            sistemaLigado = false;
            estado = 0;
            startDelay = 0;
            addLog(1, "FAST_TRIP", "Rele desligado rapido: sobrecorrente " + String(corrente, 2) + "A");
          }
        }
      }
    } else {
      falhasConsecutivas++;

      if (falhasConsecutivas >= 2) {
        if (xSemaphoreTake(gPowerMutex, pdMS_TO_TICKS(20)) == pdTRUE) {
          lastGoodTensao = 0;
          currentValue = 0;
          powerValue = 0;
          frequencyValue = 0;
          powerFactorValue = 0;
          xSemaphoreGive(gPowerMutex);
        }

        desligarReleRapidoPorTensao(NAN);
      }
    }

    vTaskDelay(PZEM_FAST_DELAY);
  }
}

void tarefaPrincipal(void* parameter) {
  carregarConfig();
  loadNetworkConfig();

  pinMode(PIN_RELE1, OUTPUT);
  pinMode(PIN_RELE2, OUTPUT);
  pinMode(PIN_RELE_UNDER, OUTPUT);
  pinMode(PIN_RELE_NORMAL, OUTPUT);
  pinMode(PIN_RELE_OVER, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(BTN_UP, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  pinMode(BTN_SELECT, INPUT_PULLUP);

  digitalWrite(PIN_RELE1, LOW);
  digitalWrite(PIN_RELE2, LOW);
  digitalWrite(PIN_RELE_UNDER, LOW);
  digitalWrite(PIN_RELE_NORMAL, LOW);
  digitalWrite(PIN_RELE_OVER, LOW);
  digitalWrite(PIN_BUZZER, LOW);

  if (wifi_configured) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(wifi_ssid.c_str(), wifi_password.c_str());
    lastWifiAttempt = millis();
    wifiTentativas = 1;
  } else {
    startAPMode();
  }

  client.setServer(mqtt_server.c_str(), mqtt_port);
  client.setSocketTimeout(2);
  client.setCallback(mqttCallback);

  lastActivityTime = millis();
  addLog(0, "SYSTEM", "ESP32 iniciado");

  unsigned long lastWeb = 0;
  unsigned long lastMQTT = 0;
  unsigned long lastCtrl = 0;
  unsigned long lastBuzz = 0;
  unsigned long lastTelem = 0;

  for (;;) {
    unsigned long agora = millis();

    if (agora - lastWeb >= 10) {
      lastWeb = agora;
      wifiLoop();
      if (webServerStarted) server.handleClient();
    }

    if (agora - lastMQTT >= 20) {
      lastMQTT = agora;
      if (mqtt_enabled && WiFi.status() == WL_CONNECTED && !apModeActive) {
        reconnectMQTT();
        client.loop();
      }
    }

    if (agora - lastCtrl >= 20) {
      lastCtrl = agora;
      float tensao = 0;
      float corrente = 0;

      if (xSemaphoreTake(gPowerMutex, pdMS_TO_TICKS(5)) == pdTRUE) {
        tensao = lastGoodTensao;
        corrente = currentValue;
        xSemaphoreGive(gPowerMutex);
      }

      if (isnan(tensao) || tensao < 70) tensao = 0;
      if (isnan(corrente) || corrente < 0) corrente = 0;

      if (pularDelaySolicitado) {
        pularDelaySolicitado = false;

        if (estado == 1 && tensao >= v_min && tensao <= v_max && corrente <= i_max) {
          estado = 2;
          sistemaLigado = true;

          lcdPauseUntil = millis() + 700;

          digitalWrite(PIN_RELE1, HIGH);
          addLog(0, "CONTROL", "Delay pulado manualmente - rele ligado");

          lcdRecoveryRequested = true;
        } else {
          addLog(1, "CONTROL", "Pular delay ignorado: tensao/corrente fora ou estado invalido");
        }
      }

      atualizarCondicao(tensao, corrente);
      controle(tensao, corrente);
      sinalizacao(tensao);
      registrarHistorico(tensao);
    }

    if (agora - lastBuzz >= 50) {
      lastBuzz = agora;
      controlarBuzzer();
    }

    if (mqtt_enabled && client.connected() && (agora - lastTelem >= 2000)) {
      lastTelem = agora;
      enviarTelemetria(lastGoodTensao);
    }

    if (logsDirty && (agora - ultimoSalveLogs >= INTERVALO_SALVE_LOGS)) {
      ultimoSalveLogs = agora;
      salvarLogsLittleFS();
    }

    vTaskDelay(pdMS_TO_TICKS(2));
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);

  Serial2.begin(9600, SERIAL_8N1, RXD2, TXD2);
  Serial2.setTimeout(80);
  Wire.begin();
  Wire.setClock(100000);

  if (!LittleFS.begin(true)) {
    Serial.println("[LittleFS] Falha ao montar! Logs nao serao persistidos.");
  } else {
    Serial.println("[LittleFS] Montado com sucesso");
    carregarLogsLittleFS();
  }

  gPowerMutex = xSemaphoreCreateMutex();
  gConfigMutex = xSemaphoreCreateMutex();
  gBuzzerMutex = xSemaphoreCreateMutex();
  gLCDMutex = xSemaphoreCreateMutex();
  buttonEventQueue = xQueueCreate(30, sizeof(uint8_t));

  if (gPowerMutex == NULL || gConfigMutex == NULL || gBuzzerMutex == NULL || gLCDMutex == NULL || buttonEventQueue == NULL) {
    Serial.println("[ERRO] Falha ao criar mutex/fila");
    while (true) delay(1000);
  }

  Serial.println("\n=== PROTETOR DE TENSAO ESP32 ===");

  xTaskCreatePinnedToCore(tarefaPrincipal, "TarefaPrincipal", 12000, NULL, 2, &Task1, 0);
  xTaskCreatePinnedToCore(tarefaZeroCross, "TarefaZeroCross", 4096, NULL, 3, &Task2, 1);
  xTaskCreatePinnedToCore(tarefaPZEM, "TarefaPZEM", 4096, NULL, 4, NULL, 1);
  xTaskCreatePinnedToCore(tarefaLCD, "TarefaLCD", 4096, NULL, 2, &TaskLCD, 0);
  xTaskCreatePinnedToCore(tarefaBuzzer, "TarefaBuzzer", 2048, NULL, 1, &TaskBuzzer, 1);

  xTaskCreatePinnedToCore(tarefaBotoes, "TarefaBotoes", 4096, NULL, 4, &TaskBotoes, 1);
  xTaskCreatePinnedToCore(tarefaEventos, "TarefaEventos", 4096, NULL, 3, NULL, 1);

  addLog(0, "SYSTEM", "Sistema inicializado");
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}