# Firmware — ESP32 (Apêndice A da monografia)

Firmware completo, em arquivo único, do **Analisador e Controlador de Rede Elétrica com Interface Web** (versão **v2.1**, conforme rodapé da interface web e aba Sistema).

| Item | Valor |
|---|---|
| Arquivo | [`AnalisadorTCC/AnalisadorTCC.ino`](AnalisadorTCC/AnalisadorTCC.ino) (3.320 linhas) |
| Plataforma | ESP32 DevKit V1, 30 pinos, Micro USB (dual-core Xtensa LX6, 240 MHz) |
| Framework | Arduino para ESP32 + FreeRTOS |
| Interface web | HTML/CSS/JS embutidos em `webHTML[] PROGMEM` (página única, 5 abas) |
| Versão exibida | `ESP32 Protetor de Tensão v2.1` |

> O arquivo foi originalmente publicado como `Source-code.ino` na raiz do repositório (Apêndice A) e movido para cá sem alteração de conteúdo, seguindo a convenção do Arduino IDE (pasta e `.ino` com o mesmo nome).

## Bibliotecas

| Biblioteca | Uso |
|---|---|
| `WiFi.h`, `WebServer.h`, `DNSServer.h` | Wi-Fi STA/AP, servidor HTTP embarcado e portal cativo |
| `PZEM004Tv30.h` | Leitura do PZEM-004T v3.0 via Serial2 (Modbus RTU) |
| `LiquidCrystal_I2C.h` + `Wire.h` | Display LCD 20×4 I2C (`0x27`) |
| `ArduinoJson.h` | JSON das rotas `/api/*` e telemetria MQTT |
| `PubSubClient.h` | Cliente MQTT |
| `Preferences.h` | Persistência NVS (limites, Wi-Fi, MQTT) |
| `LittleFS.h` | Logs (`/logs.json`) e histórico diário |
| `time.h` | NTP (`pool.ntp.org`, GMT−3) |

## Tarefas FreeRTOS (7)

Criadas em `setup()` com `xTaskCreatePinnedToCore`:

| Tarefa | Núcleo | Prioridade | Stack | Função |
|---|---|---|---|---|
| `tarefaPrincipal` | 0 | 2 | 12.000 | Proteção, web, MQTT, buzzer, telemetria |
| `tarefaLCD` | 0 | 2 | 4.096 | LCD + menu local |
| `tarefaZeroCross` | 1 | 3 | 4.096 | Passagem por zero |
| `tarefaPZEM` | 1 | 4 | 4.096 | Leitura do sensor |
| `tarefaBotoes` | 1 | 4 | 4.096 | Botões + debounce |
| `tarefaEventos` | 1 | 3 | 4.096 | Eventos de botão |
| `tarefaBuzzer` | 1 | 1 | 2.048 | Sinalização sonora |

Sincronização: `gPowerMutex`, `gConfigMutex`, `gBuzzerMutex`, `gLCDMutex` + `buttonEventQueue` (30 eventos).

## Parâmetros padrão (Preferences, namespace `protector`)

| Parâmetro | Padrão | Faixa / passo |
|---|---|---|
| `v_min` (tensão mínima) | 190 V | 50–300 V, passo 5 V |
| `v_max` (tensão máxima) | 235 V | 50–300 V, passo 5 V |
| `i_max` (corrente máxima) | 50 A | 0,5–100 A, passo 0,5 A |
| `delay_religar` | 1 min | 0,5–120 min, passo 0,5 min |

Rede (namespace `esp32prot`): SSID/senha Wi-Fi, `mqtt_host` (padrão `10.96.72.218`), `mqtt_port` 1883, usuário/senha MQTT. `mqtt_enabled = false` por padrão.

## Máquina de estados de proteção (`controle()`)

- **Fora da faixa** (tensão < `v_min`, > `v_max`, < 50 V/zero, corrente > `i_max` ou falha do sensor) → desliga `PIN_RELE1` imediatamente, `estado = 0`.
- **Estado 0 → 1:** dentro da faixa → inicia a espera de religamento (`delayMs`).
- **Estado 1 → 2:** após o delay → liga o relé do contator (`sistemaLigado = true`).
- **Estado 2:** mantém ligado; qualquer saída da faixa volta ao estado 0.
- **Pular delay:** menu rápido do LCD (`pularDelaySolicitado`) só liga se tensão/corrente estiverem dentro da faixa.

Há ainda desarmes rápidos independentes: `desligarReleRapidoPorTensao()` na tarefa PZEM e desarme por sobrecorrente a cada 8 ciclos de leitura.

## Persistência

| Dado | Onde | Detalhe |
|---|---|---|
| Limites de proteção | Preferences `protector` | `v_min`, `v_max`, `i_max`, `delay` |
| Wi-Fi / MQTT | Preferences `esp32prot` | SSID, senha, host, porta, credenciais |
| Logs (30 recentes) | LittleFS `/logs.json` | Salvo a cada 10 s quando sujo |
| Histórico RAM | Buffer 240 amostras (1 s) | Tensão, corrente, relé, condição |
| Histórico diário | LittleFS (1 ponto/min, máx. 240/dia) | Consultável por dia na web |

## Compilação

- **Arduino IDE:** núcleo ESP32 + bibliotecas `PZEM004Tv30`, `LiquidCrystal I2C`, `ArduinoJson`, `PubSubClient`. Placa: ESP32 DevKit V1.
- **PlatformIO:** `pio run -e esp32dev` (veja [`platformio.ini`](platformio.ini)).

Documentação do comportamento: [../docs/01-arquitetura.md](../docs/01-arquitetura.md), [../docs/02-sensoriamento.md](../docs/02-sensoriamento.md), [../docs/03-controle-e-painel-local.md](../docs/03-controle-e-painel-local.md), [../docs/05-api-e-mqtt.md](../docs/05-api-e-mqtt.md).
