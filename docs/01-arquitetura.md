# 01 — Arquitetura geral do sistema (§2.1)

> Monografia §2.1 e Figuras 1–3. Firmware: `firmware/AnalisadorTCC/AnalisadorTCC.ino`.

## Três camadas

1. **Sensoriamento** — PZEM-004T v3.0 + detector de passagem por zero (H11AA1). Lê as grandezas da rede monofásica.
2. **Controle e comunicação** — ESP32 DevKit V1 ([Figura 3](../imagens/figura-03-esp32-devkit-v1.jpg)). Processa os dados, aciona o contator e transmite via Wi-Fi.
3. **Apresentação** — Interface web hospedada no próprio ESP32 (navegador/celular na rede local) + painel local (LCD/botões).

O ESP32 centraliza leitura, controle e interface — **nenhum servidor externo ou nuvem** é necessário.

## Diagrama de blocos (Figura 2)

A monografia descreve a Figura 2 em texto (não veio como imagem). O diagrama abaixo reproduz essa descrição, conferida com o código:

```mermaid
flowchart LR
    REDE["Rede elétrica CA 127/220 V"] --> PZEM["PZEM-004T v3.0<br/>Tensão · Corrente · Potência<br/>Energia · Frequência · FP<br/>UART RX16/TX17 · Modbus RTU"]
    REDE --> ZC["Detector Zero Cross H11AA1<br/>GPIO 34 · interrupção RISING"]
    PZEM --> ESP32["ESP32 DevKit V1<br/>FreeRTOS dual-core"]
    ZC --> ESP32
    ESP32 --> REL["Módulo de relés 8 canais<br/>GPIO 27/32/26/14/4/13"]
    REL --> CONT["Contator CJX2-1201 · 12 A"]
    CONT --> CARGA["Carga protegida"]
    ESP32 --> LCD["LCD 20×4 I2C 0x27<br/>Botões UP/DOWN/SELECT · Buzzer"]
    ESP32 --> WEB["Servidor Web embarcado<br/>Dashboard · Proteções · WiFi · Logs · Sistema"]
    WEB <--> NAV["Navegador / celular<br/>(rede local)"]
    ESP32 --> MQTT["Cliente MQTT<br/>telemetria · status · alarme · comando"]
    ESP32 --> NVS["Preferences (NVS)<br/>limites · Wi-Fi · MQTT"]
    ESP32 --> FS["LittleFS<br/>logs.json · histórico diário"]
    ESP32 --> NTP["NTP pool.ntp.org<br/>(GMT-3)"]
```

## Tarefas FreeRTOS (7)

| Tarefa | Núcleo | Prioridade | Stack | Responsabilidade |
|---|---|---|---|---|
| `tarefaPrincipal` | 0 | 2 | 12.000 | Máquina de estados, web, MQTT, buzzer, telemetria |
| `tarefaLCD` | 0 | 2 | 4.096 | Display e menu |
| `tarefaZeroCross` | 1 | 3 | 4.096 | ISR + temporização Zero Cross |
| `tarefaPZEM` | 1 | 4 | 4.096 | Leitura periódica do sensor |
| `tarefaBotoes` | 1 | 4 | 4.096 | Botões + debounce |
| `tarefaEventos` | 1 | 3 | 4.096 | Eventos de botão |
| `tarefaBuzzer` | 1 | 1 | 2.048 | Sinalização sonora |

Sincronização: mutexes `gPowerMutex` (leituras elétricas), `gConfigMutex` (limites), `gBuzzerMutex`, `gLCDMutex` e fila `buttonEventQueue`. Painel local e web compartilham as mesmas variáveis de configuração — **prevalece o último valor gravado**, sem regra de prioridade (§2.3, §3.4).

## Montagem física

Caixa de PVC dividida em dois lados ([Figura 1](../imagens/figura-01-parte-potencia.jpg) — potência + ESP32 sob chapa de PVC transparente; [Figura 8](../imagens/figura-08-painel-comando.jpg) — painel de comando). A chapa impede contato com partes energizadas sem impedir a visualização. Ver [../hardware/README.md](../hardware/README.md).
