# 04 — Interface web e comunicação em tempo real (§2.4 + §2.6)

> Monografia §2.4, §2.6 e Figuras 10, 19–23. Firmware: `webHTML[] PROGMEM`, `startWebServer()`, handlers `/api/*`.

## Hospedagem no ESP32

Páginas em **HTML/CSS/JavaScript puros**, armazenadas na memória do ESP32 e servidas pela biblioteca `WebServer` (núcleo Arduino). **Nenhum servidor externo ou nuvem.** Página única (SPA) com 5 abas; cabeçalho com nome do equipamento, badge Wi-Fi e uptime.

## Atualização por AJAX

| Dado | Intervalo |
|---|---|
| Leituras elétricas (`/api/data`, `/api/history`) | **700 ms** |
| Status Wi-Fi | **5 s** |
| Logs | **30 s** |
| Informações do sistema | **60 s** |

## Abas (§2.6)

### Dashboard (§2.6.1) — Figura 19

![Dashboard](../imagens/figura-19-dashboard.jpg)

- 6 cartões: tensão, corrente, frequência, potência, energia e fator de potência (PZEM).
- Barra **Qualidade da Rede**: % da tensão em relação a 230 V (limitado a 100%); verde > 70%, laranja 40–70%, vermelha < 40%. *Observação da monografia (§2.5): a fórmula não penaliza sobretensão como subtensão — ponto futuro.*
- Linha informativa: tensão mín/máx, pico de corrente e temperatura interna do ESP32.
- Cartões de estado: Relé Principal, Condição (NORMAL/SUBTENSÃO/SOBRETENSÃO/SOBRECORRENTE/FALHA), Sensor PZEM e Acionamento.
- Gráficos de tensão e corrente (240 amostras) com linhas de limite, cores por condição e consulta por toque/cursor; seleção de dias anteriores, atualizar e pausar.

> ⚠️ **Divergência:** a monografia (§2.6.1, Figura 19) descreve um botão **LIGAR/DESLIGAR** do contator no Dashboard com rota `/api/relay`. No firmware v2.1 atual **não há** esse botão nem a rota — o comando manual remoto é via **MQTT** (`relay on/off`). Ver [divergencias.md](divergencias.md).

### Proteções (§2.6.2) — Figura 20

![Proteções](../imagens/figura-20-aba-protecoes.jpg)

- Tensão mínima/máxima (50–300 V, passo 5 V) e delay de religamento (0,5–120 min, passo 0,5).
- “Salvar Proteções” valida na página, envia ao ESP32 (arredonda, garante mín < máx) e grava em NVS.
- Botão **Reiniciar ESP32** (grava logs antes). Limite de corrente **não** é editável aqui — é pelo painel local.

### WiFi (§2.6.3) — Figura 21

![WiFi](../imagens/figura-21-aba-wifi.jpg)

- Status, SSID conectado e IP.
- **Salvar e Conectar** (sem reiniciar, preserva a proteção), **Escanear Redes** (até 25, com RSSI; clique preenche o SSID) e **Resetar para AP Mode**.
- AP automático após **3 falhas** consecutivas de conexão; portal cativo via DNS.

### Logs (§2.6.4) — Figura 22

![Logs](../imagens/figura-22-aba-logs.jpg)

- Tabela tempo / severidade (INFO/WARN/ERROR) / mensagem. Últimos **30 registros** em LittleFS (`/logs.json`), horário NTP (antes da sincronização: “Uptime”/`--:--:--`).
- Botões **Atualizar** e **Limpar Logs**; atualização automática a cada 30 s.

### Sistema (§2.6.5) — Figura 23

![Sistema](../imagens/figura-23-aba-sistema.jpg)

- Versão do firmware, chip, CPU, heap livre/mínimo, flash, MAC e IP (atualização a cada 60 s). Exemplo da captura: v2.1, ESP32-D0WDQ5, 240 MHz, 179,6 KB livres, 4 MB flash, MAC `88:57:21:70:6A:00`, IP `192.168.15.181`.

## Síntese (§2.6.6)

Monitoramento, configuração, rede, logs e diagnóstico em uma única aplicação no ESP32, integrada ao painel local pelas mesmas variáveis de configuração.
