# 05 — Referência: API HTTP e MQTT

> Verificado no firmware v2.1 (`startWebServer()`, handlers `handleAPI*`/`handleWifi*`, `mqttCallback()`, `enviarTelemetria()`).

## Rotas HTTP (servidor embarcado, porta 80)

| Rota | Método | Handler | Descrição |
|---|---|---|---|
| `/` | GET | `handleRoot` | Página única (HTML/CSS/JS) |
| `/api/data` | GET | `handleAPIData` | Leituras atuais + estado |
| `/api/config` | GET | `handleAPIConfig` | Lê `v_min`, `v_max`, `i_max`, `delay` |
| `/api/config` | POST | `handleAPIConfig` | Grava limites (JSON) e persiste em NVS |
| `/api/restart` | POST | `handleAPIRestart` | Salva logs e reinicia o ESP32 |
| `/api/logs` | GET | `handleAPILogs` | Últimos 30 eventos |
| `/api/logs/clear` | POST | `handleAPILogsClear` | Limpa os logs |
| `/api/history` | GET | `handleAPIHistory` | Buffer RAM (240 amostras) ou `?day=AAAA-MM-DD` |
| `/api/history/days` | GET | `handleAPIHistoryDays` | Dias com histórico gravado |
| `/api/sysinfo` | GET | `handleAPISysInfo` | Versão, chip, CPU, heap, flash, MAC, IP |
| `/api/wifi/status` | GET | `handleWifiStatus` | Estado, SSID e IP |
| `/api/wifi/scan` | GET | `handleWifiScan` | Escaneamento (até 25 redes) |
| `/api/wifi/save` | POST | `handleWifiSave` | Salva SSID/senha e reconecta |
| `/api/wifi/reset` | POST | `handleWifiReset` | Apaga credenciais e volta ao AP |

> A monografia (§2.4) também lista `/api/relay`, mas essa rota **não existe** no firmware v2.1 — ver [divergencias.md](divergencias.md).

### Exemplos de payload

**`GET /api/data`** (resposta):
```json
{
  "voltage": 227, "current": 0.03, "frequency": 60.0,
  "power": 2.4, "energy": 1.398, "pf": 0.41,
  "minVoltage": 224, "maxVoltage": 228, "maxCurrent": 0.10,
  "temp": 63.3, "relay": true, "condition": "NORMAL",
  "wifiConnected": true, "uptimeStr": "Uptime: 00:12:41"
}
```

**`POST /api/config`** (requisição):
```json
{ "v_min": 200, "v_max": 225, "delay": 0.5 }
```
Resposta: `{"success":true}`. Validações no firmware: arredonda tensão a múltiplo de 5 V (50–300 V), `i_max` a 0,5 A (0,5–100 A), `delay` 0,5–120 min, e garante `v_min < v_max`.

**`POST /api/wifi/save`** (requisição): `{ "ssid": "...", "password": "..." }`.

## MQTT

Configuração em Preferences (`esp32prot`): `mqtt_host` (padrão `10.96.72.218`), `mqtt_port` 1883, `mqtt_user`, `mqtt_pass`. Desabilitado por padrão (`mqtt_enabled = false`).

| Tópico | Direção | Conteúdo |
|---|---|---|
| `esp32/protector/telemetry` | ESP32 → broker (a cada 2 s) | JSON: `tensao`, `corrente`, `potencia`, `energia`, `frequencia`, `fator_potencia`, `status` (ON/OFF), `condicao` |
| `esp32/protector/status` | — | Reservado no código |
| `esp32/protector/config` | Assinado | Reservado no código |
| `esp32/protector/command` | Broker → ESP32 | Comandos: `relay on` / `relay off` / `restart` |
| `esp32/protector/alarm` | ESP32 → broker | JSON: `codigo`, `mensagem`, `tensao` |

Exemplo de telemetria:
```json
{"tensao":227,"corrente":0.03,"potencia":2.4,"energia":1.398,"frequencia":60.00,"fator_potencia":0.41,"status":"ON","condicao":"NORMAL"}
```

Comandos são registrados nos Logs (`MQTT: Comando relay on/off`). Reconexão automática a cada 5 s quando habilitado e com Wi-Fi conectado.
