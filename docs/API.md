# API REST do dispositivo

O firmware embute um servidor web (`WebServer`) na **porta 80** que serve o
painel HTML e uma API REST em JSON para telemetria, configuração, histórico,
logs e gerenciamento de rede.

Acesse o painel em `http://<ip-do-esp32>/` (o IP aparece na aba *Sistema* ou
no menu local do display).

## Pontos de operação

| Método | Endpoint | Descrição |
| --- | --- | --- |
| `GET` | `/` | Painel web (dashboard) |
| `GET` | `/api/data` | Telemetria instantânea |
| `GET` | `/api/config` | Lê os limites de proteção atuais |
| `POST` | `/api/config` | Salva novos limites de proteção |
| `POST` | `/api/restart` | Reinicia o ESP32 |
| `GET` | `/api/logs` | Últimos 30 eventos do sistema |
| `POST` | `/api/logs/clear` | Limpa os logs |
| `GET` | `/api/history` | Histórico em RAM (últimos 240 s, 1 amostra/s) |
| `GET` | `/api/history?day=AAAA-MM-DD` | Histórico diário persistido (1 amostra/min, até 240 pontos) |
| `GET` | `/api/history/days` | Lista os dias com histórico disponível |
| `GET` | `/api/sysinfo` | Informações do sistema (versão, chip, heap, MAC, IP) |
| `GET` | `/api/wifi/status` | Status da conexão WiFi |
| `GET` | `/api/wifi/scan` | Escaneia redes WiFi (assíncrono — responde `202` enquanto varre) |
| `POST` | `/api/wifi/save` | Salva nova rede WiFi |
| `POST` | `/api/wifi/reset` | Apaga a rede salva e volta ao modo AP |

## `GET /api/data`

Exemplo de resposta:

```json
{
  "voltage": 227.0,
  "current": 1.24,
  "frequency": 60.01,
  "power": 281.5,
  "energy": 0.132,
  "pf": 0.97,
  "minVoltage": 221,
  "maxVoltage": 229,
  "maxCurrent": 3.4,
  "temp": 0,
  "relay": true,
  "condition": "NORMAL",
  "wifiConnected": true,
  "uptimeStr": "Uptime: 01:23:45"
}
```

### Valores do campo `condition`

| Valor | Significado |
| --- | --- |
| `NORMAL` | Tensão e corrente dentro dos limites |
| `UNDER` | Subtensão (abaixo do mínimo) |
| `OVER` | Sobretensão (acima do máximo) |
| `OVERCURRENT` | Corrente acima do limite |
| `SENSOR_FAIL` | Falha de leitura do sensor |

## `GET /api/config` / `POST /api/config`

Leitura (GET):

```json
{ "v_min": 190, "v_max": 235, "i_max": 50, "delay": 1 }
```

Gravação (POST) — corpo JSON com os campos a alterar:

```json
{ "v_min": 185, "v_max": 240, "i_max": 40, "delay": 2 }
```

Validações aplicadas (API e menu local):

| Campo | Faixa | Passo | Padrão |
| --- | --- | --- | --- |
| `v_min` | 50 – 300 V | 5 V | 190 |
| `v_max` | 50 – 300 V | 5 V | 235 |
| `i_max` | 0,5 – 100 A | 0,5 A | 50 |
| `delay` | 0,5 – 120 min | 0,5 min | 1 |

A API sempre responde `{"success":true}` ou `{"success":false}`.

## `GET /api/history`

```json
{
  "success": true,
  "count": 240,
  "intervalMs": 1000,
  "points": [
    { "ts": 1756310400, "v": 227.0, "i": 1.24, "relay": true, "cond": 0 }
  ]
}
```

- **Sem parâmetro**: histórico em RAM — últimos 240 s a 1 amostra/s.
- **Com `?day=AAAA-MM-DD`**: arquivo diário do LittleFS, com 1 amostra a cada
  minuto (até 240 pontos/dia), amostrado para caber no limite de pontos.

Códigos de condição (`cond`): `0` normal, `1` subtensão, `2` sobretensão,
`3` falha/zero, `4` sobrecorrente.

## `GET /api/logs`

```json
[
  { "ts": 1756310400, "sev": 0, "type": "SYSTEM", "msg": "ESP32 iniciado" },
  { "ts": 1756310412, "sev": 1, "type": "ALARM", "msg": "Subtensao" }
]
```

`sev`: `0` = INFO, `1` = WARN, `2` = ERROR.

## `POST /api/wifi/save`

```json
{ "ssid": "minha-rede", "password": "minha-senha" }
```

O dispositivo reconecta automaticamente. `POST /api/wifi/reset` apaga a
rede salva e o dispositivo volta ao **modo AP** (SSID
`ESP32-PROTECT-XXXXXX`, senha `12345678`).
