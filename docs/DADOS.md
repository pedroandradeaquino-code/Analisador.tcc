# Dados gerados pelo sistema

O dispositivo grava os próprios dados de medição — é possível exportá-los e
plotá-los fora do ESP32 (notebooks, Excel, etc.).

## Histórico de medições

### Em RAM (janela de 4 minutos)

Buffer circular com **240 amostras a 1 s** (tensão, corrente, estado do relé e
condição). Disponível em `GET /api/history` (veja [API.md](API.md)).

### Diário (persistido no LittleFS)

A cada minuto, o firmware appenda uma linha em
`/hist_AAAA-MM-DD.csv` (filesystem LittleFS do ESP32). Limite: 240
pontos/dia.

Formato de cada linha:

```
timestamp,tensao,corrente,relé,condição
1756310400,227.0,1.24,true,0
1756310460,226.5,0.98,true,0
```

| Campo | Tipo | Descrição |
| --- | --- | --- |
| `timestamp` | `uint32` | Hora Unix (segundos) — exige NTP sincronizado; sem NTP, `millis()/1000` (tempo de uptime) |
| `tensao` | `float` (1 casa) | Volts |
| `corrente` | `float` (2 casas) | Amperes |
| `relé` | `bool` | `true`/`false` — estado do relé principal |
| `condição` | `uint8` | `0` normal, `1` subtensão, `2` sobretensão, `3` falha/zero, `4` sobrecorrente |

### Exportando para análise fora do dispositivo

O painel web já exibe o histórico diário (seletor de dias no gráfico de
tensão). Para baixar os pontos e processar em Python:

```bash
# lista os dias disponíveis
curl -s http://<ip-do-esp32>/api/history/days

# baixa o dia desejado
curl -s "http://<ip-do-esp32>/api/history?day=2026-08-20" -o hist.json
```

```python
import json
import pandas as pd

dados = json.load(open("hist.json"))
df = pd.DataFrame(dados["points"])
df["dt"] = pd.to_datetime(df["ts"], unit="s")
df = df.rename(columns={"v": "tensao", "i": "corrente"})

df.set_index("dt").plot(y=["tensao", "corrente"])
```

> Os CSVs diários também podem ser extraídos diretamente do LittleFS (ex.:
> através do `LITTLEFS` do Arduino IDE ou da API), por exemplo para alimentar
> os experimentos descritos na monografia.

## Logs de eventos

- Buffer circular com **30 eventos** (RAM), persistido em `/logs.json` a cada
  10 s quando há mudanças.
- Campos: `ts` (Unix ou uptime), `sev` (`0` INFO, `1` WARN, `2` ERROR),
  `type` (SYSTEM, WIFI, MQTT, ALARM, CONTROL, FAST_TRIP, CONFIG, MENU, WEB…)
  e `msg`.
- Visíveis na aba *Logs* do painel web, em `GET /api/logs` e no monitor
  serial (115200 baud).

## Configurações armazenadas

As configurações ficam nas **NVS** do ESP32 (namespace `protector` para
limites de proteção e `esp32prot` para rede/MQTT). Não há valores sensíveis
em código-fonte — a rede WiFi configurada fica apenas no armazenamento do
dispositivo.
