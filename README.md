# Analisador e Controlador de Rede Elétrica com Interface Web

> **Trabalho de Conclusão de Curso (TCC) — Curso Técnico em Automação Industrial**
> ETEC Aristóteles Ferreira — Santos/SP, 2026
> Orientador: Prof. Marcelo Luiz

**Autores:** Marco Antônio Pandolfo Paz · Pedro de Andrade Aquino Ribeiro · Samuel de Souza Gracino · Vitor Bonilha Ribeiro Evangelista · Vitor Ribeiro Mariano

Protótipo de **atuador e analisador de rede elétrica monofásica** de baixa tensão: mede tensão, corrente, potência, frequência, fator de potência e energia com um módulo **PZEM-004T (v3.0)**, protege a carga contra **subtensão, sobretensão e sobrecorrente** desligando um **contator tripolar CJX2-1201 (12 A)** via módulo de relés, e permite monitoramento e configuração **local** (display LCD 20×4 + botões) e **remota** (interface web hospedada no próprio ESP32 + MQTT), sem servidor externo ou nuvem.

Este repositório reúne o **firmware**, a **documentação técnica organizada conforme os capítulos da monografia**, as **fotos do protótipo (Figuras 1–24)** e o **texto da monografia**.

---

## Sumário

- [Visão geral](#visão-geral)
- [Funcionalidades](#funcionalidades)
- [Arquitetura (Monografia §2.1)](#arquitetura-monografia-21)
- [Estrutura do repositório](#estrutura-do-repositório)
- [Como compilar e gravar](#como-compilar-e-gravar)
- [Pinagem resumida](#pinagem-resumida)
- [Interface web e API](#interface-web-e-api)
- [Testes realizados (§2.5)](#testes-realizados-25)
- [Documentação por capítulo](#documentação-por-capítulo)
- [Figuras do protótipo](#figuras-do-protótipo)
- [Limitações e trabalhos futuros (§3.4–§3.6)](#limitações-e-trabalhos-futuros-34--36)
- [Licença](#licença)
- [Citação](#citação)

---

## Visão geral

O sistema é organizado em três camadas (Monografia §2.1):

| Camada | Componentes | Função |
|---|---|---|
| **Sensoriamento** | PZEM-004T v3.0 (UART/Modbus RTU) + detector de passagem por zero H11AA1 (GPIO 34, interrupção) | Ler tensão, corrente, potência, energia, frequência e fator de potência; detectar presença da rede |
| **Controle e comunicação** | ESP32 DevKit V1 (30 pinos, dual-core 240 MHz, FreeRTOS) | Máquina de estados de proteção, acionamento de relés/contator, Wi-Fi, servidor web e cliente MQTT |
| **Apresentação** | Interface web no ESP32 (HTML/CSS/JS + AJAX) e painel local (LCD 20×4 I2C + botões UP/DOWN/SELECT + buzzer + sinalizadores) | Monitorar em tempo real, configurar limites e comandar a carga |

Detalhes completos em [docs/01-arquitetura.md](docs/01-arquitetura.md).

## Funcionalidades

- Medição em tempo real de **tensão (80–260 V), corrente (0,02–100 A com TC externo), potência ativa, frequência, fator de potência e energia acumulada** — exatidão declarada de 0,5% (1% para FP), confirmada em ensaio com diferença de ~0,1% (§2.5).
- Proteção automática contra **subtensão, sobretensão, sobrecorrente e falha do sensor**, com **tempo de atuação < 200 ms** nos ensaios e **religamento temporizado configurável (0,5–120 min)**.
- Comando da carga por **relé → contator CJX2-1201 (12 A)**, com isolamento entre a lógica (ESP32) e a potência.
- **Interface web** em página única com 5 abas — Dashboard, Proteções, WiFi, Logs e Sistema — atualizada por AJAX (700 ms / 30 s / 60 s / 5 s), com gráficos de tensão e corrente (240 amostras), qualidade da rede, histórico diário e logs persistentes.
- **Painel local** completo: menu de configuração no LCD, edição de limites em passos de 5 V, menu rápido (UP+DOWN) com IP e “pular delay”.
- **Wi-Fi STA/AP** com portal cativo (DNS), fallback para AP após 3 falhas de conexão, escaneamento de redes e reconfiguração sem reiniciar.
- **MQTT** (telemetria, status, alarme e comandos de relé), **NTP** para horário dos logs, persistência em **Preferences (NVS)** e **LittleFS**.
- Operação **multi-cliente** comprovada: 3 celulares simultâneos atuando o contator pela web (§2.5).

## Arquitetura (Monografia §2.1)

O firmware distribui o trabalho em **7 tarefas FreeRTOS** fixadas nos dois núcleos:

| Tarefa | Núcleo | Prioridade | Responsabilidade |
|---|---|---|---|
| `tarefaPrincipal` | 0 | 2 | Máquina de estados de proteção, servidor web, MQTT, buzzer, telemetria |
| `tarefaLCD` | 0 | 2 | Display LCD e menu local |
| `tarefaZeroCross` | 1 | 3 | Passagem por zero (ISR + temporização 17 ms / 10 s) |
| `tarefaPZEM` | 1 | 4 | Leitura periódica do PZEM (tensão a cada 20 ms; demais grandezas a cada 8 ciclos) |
| `tarefaBotoes` | 1 | 4 | Leitura e debounce dos botões |
| `tarefaEventos` | 1 | 3 | Processamento dos eventos de botão |
| `tarefaBuzzer` | 1 | 1 | Sinalização sonora |

Sincronização por 4 mutexes (`gPowerMutex`, `gConfigMutex`, `gBuzzerMutex`, `gLCDMutex`) e fila de eventos de botão. Veja o diagrama de blocos (Figura 2) em [docs/01-arquitetura.md](docs/01-arquitetura.md).

## Estrutura do repositório

```
Analisador.tcc/
├── README.md                      ← você está aqui
├── LICENSE                        ← MIT
├── .gitignore
├── firmware/
│   ├── AnalisadorTCC/
│   │   └── AnalisadorTCC.ino      ← firmware completo (ESP32, v2.1) — Apêndice A
│   ├── README.md                  ← bibliotecas, tarefas e parâmetros
│   └── platformio.ini             ← build alternativo via PlatformIO
├── hardware/
│   ├── README.md                  ← montagem e caixa PVC (Figuras 1 e 8)
│   ├── componentes.md             ← lista de materiais e custo (Tabela 2, §3.3)
│   └── pinagem.md                 ← mapa de GPIOs e ligações
├── docs/
│   ├── README.md                  ← índice capítulo × documento
│   ├── 01-arquitetura.md          ← §2.1
│   ├── 02-sensoriamento.md        ← §2.2 (PZEM + Zero Cross)
│   ├── 03-controle-e-painel-local.md ← §2.3 (relés, contator, LCD, botões)
│   ├── 04-interface-web.md        ← §2.4 + §2.6 (abas e AJAX)
│   ├── 05-api-e-mqtt.md           ← rotas HTTP e tópicos MQTT (referência)
│   ├── 06-testes-e-resultados.md  ← §2.5 (ensaios com variac)
│   ├── 07-comparacao-mercado.md   ← §2.7 (Tabela 1)
│   ├── 08-limitacoes-e-trabalhos-futuros.md ← §3.4–§3.6
│   └── divergencias.md            ← monografia × firmware v2.1 (pontos a alinhar)
├── testes/
│   └── README.md                  ← protocolo de ensaio e checklist
├── imagens/
│   ├── LEGENDA.md                 ← Figura 1–24 × arquivo
│   └── figura-*.jpg               ← fotos do protótipo e da interface
└── monografia/
    ├── README.md                  ← ficha bibliográfica e sumário
    └── monografia_tcc_em_texto.txt← texto integral da monografia
```

> **Nota sobre o firmware:** o arquivo era `Source-code.ino` na raiz e foi movido para `firmware/AnalisadorTCC/AnalisadorTCC.ino` (pasta e arquivo com o mesmo nome, convenção do Arduino IDE). O conteúdo foi preservado integralmente — nenhuma linha foi alterada nesta reorganização.

## Como compilar e gravar

### Opção A — Arduino IDE

1. Instale o **núcleo ESP32** (Arduino IDE → Gerenciador de Placas → `esp32`).
2. Instale as bibliotecas (Gerenciador de Bibliotecas):
   - `PZEM004Tv30` (Peacefair)
   - `LiquidCrystal I2C`
   - `ArduinoJson`
   - `PubSubClient`
3. Abra `firmware/AnalisadorTCC/AnalisadorTCC.ino`, selecione **ESP32 DevKit V1** e a porta serial, e grave.
4. Na primeira inicialização (sem Wi-Fi configurado), o ESP32 sobe em **modo AP** — conecte-se à rede do ponto de acesso e abra a interface web para cadastrar a rede local (aba WiFi).

### Opção B — PlatformIO

```bash
cd firmware
pio run -e esp32dev   # compila
pio run -e esp32dev -t upload
```

Veja [firmware/platformio.ini](firmware/platformio.ini) e [firmware/README.md](firmware/README.md).

### Configuração inicial

- **Limites padrão do firmware:** `v_min = 190 V`, `v_max = 235 V`, `i_max = 50 A`, `delay_religar = 1 min`. Ajuste pela aba **Proteções** da web ou pelo menu local (passos de 5 V, faixa 50–300 V).
- **MQTT:** desabilitado por padrão (`mqtt_enabled = false`); configure servidor/porta/usuário/senha no código (`loadNetworkConfig`) ou via Preferences. Tópicos em [docs/05-api-e-mqtt.md](docs/05-api-e-mqtt.md).
- **Acesso web:** após conectar ao Wi-Fi, acesse `http://<IP-do-ESP32>` (o IP aparece no menu rápido do LCD e na aba WiFi).

## Pinagem resumida

| Função | GPIO | Observação |
|---|---|---|
| Relé 1 — contator principal | 27 | `PIN_RELE1` |
| Relé 2 — lógica Zero Cross | 32 | `PIN_RELE2` |
| Relé sinalização subtensão | 14 | `PIN_RELE_UNDER` |
| Relé sinalização tensão normal | 4 | `PIN_RELE_NORMAL` |
| Relé sinalização sobretensão | 13 | `PIN_RELE_OVER` |
| Relé Zero Cross | 26 | `ZeroCrossRelay` |
| Entrada Zero Cross (H11AA1) | 34 | interrupção `RISING` |
| Buzzer | 18 | `PIN_BUZZER` |
| Botões UP / DOWN / SELECT | 19 / 33 / 25 | `INPUT_PULLUP` |
| PZEM-004T (Serial2) | RX 16 / TX 17 | 9600 baud, Modbus RTU |
| LCD 20×4 I2C | SDA 21 / SCL 22 | endereço `0x27` |

Tabela completa em [hardware/pinagem.md](hardware/pinagem.md).

## Interface web e API

Página única servida pelo `WebServer` do ESP32, com 5 abas (Figuras 19–23):

- **Dashboard** — 6 cartões (tensão, corrente, frequência, potência, energia, FP), qualidade da rede, estado do relé/condição/sensor e gráficos de tensão e corrente.
- **Proteções** — tensão mínima/máxima e delay de religamento + reiniciar ESP32.
- **WiFi** — status, salvar/conectar, escanear redes (até 25) e reset para AP.
- **Logs** — últimos 30 eventos (INFO/WARN/ERROR) persistidos em LittleFS, com horário NTP.
- **Sistema** — versão, chip, CPU, heap, flash, MAC e IP.

Rotas HTTP (`/api/data`, `/api/config`, `/api/logs`, `/api/history`, `/api/sysinfo`, `/api/wifi/*`, `/api/restart`) e tópicos MQTT documentados em [docs/05-api-e-mqtt.md](docs/05-api-e-mqtt.md).

## Testes realizados (§2.5)

Ensaios com **variac** como fonte e multímetro **Minipa ET-2042E (True RMS)** como referência:

| Ensaio | Condição | Resultado |
|---|---|---|
| Operação normal | 223 V (limites 200–225 V) | Contator ligado, condição NORMAL (Figuras 11–12) |
| Subtensão | 197 V < mínimo 200 V | Contator desligado, SUBTENSÃO, ~0 V no lado da carga (Figuras 13–14) |
| Sobretensão | 231 V > máximo 220 V | Contator desligado, SOBRETENSÃO, ~0 V no lado da carga (Figuras 15–16) |
| Precisão | Multímetro 207,2 V × protótipo 207,0 V | Diferença 0,2 V (~0,1%) (Figuras 17–18) |
| Tempo de atuação | Sub/sobretensão | < 200 ms |
| Multi-cliente | 3 celulares, 5 min, 4 repetições (25/09/2026) | Todos atuaram/desatuaram o contator sem falhas |

Detalhes e protocolo em [docs/06-testes-e-resultados.md](docs/06-testes-e-resultados.md) e [testes/README.md](testes/README.md).

## Documentação por capítulo

| Capítulo da monografia | Documento |
|---|---|
| §2.1 Arquitetura geral | [docs/01-arquitetura.md](docs/01-arquitetura.md) |
| §2.2 Sensoriamento | [docs/02-sensoriamento.md](docs/02-sensoriamento.md) |
| §2.3 Controle das cargas e interface local | [docs/03-controle-e-painel-local.md](docs/03-controle-e-painel-local.md) |
| §2.4 + §2.6 Interface web | [docs/04-interface-web.md](docs/04-interface-web.md) |
| Referência de API/MQTT | [docs/05-api-e-mqtt.md](docs/05-api-e-mqtt.md) |
| §2.5 Testes e resultados | [docs/06-testes-e-resultados.md](docs/06-testes-e-resultados.md) |
| §2.7 Comparação com o mercado | [docs/07-comparacao-mercado.md](docs/07-comparacao-mercado.md) |
| §3.4–§3.6 Limitações e futuro | [docs/08-limitacoes-e-trabalhos-futuros.md](docs/08-limitacoes-e-trabalhos-futuros.md) |
| Divergências monografia × código | [docs/divergencias.md](docs/divergencias.md) |
| Componentes e custo (Tabela 2) | [hardware/componentes.md](hardware/componentes.md) |
| Pinagem | [hardware/pinagem.md](hardware/pinagem.md) |
| Figuras 1–24 | [imagens/LEGENDA.md](imagens/LEGENDA.md) |
| Monografia integral | [monografia/](monografia/README.md) |

## Figuras do protótipo

Todas as imagens catalogadas em [imagens/LEGENDA.md](imagens/LEGENDA.md) (Figuras 2, 10, 14, 16, 18 e 24 não vieram como arquivos separados):

### Hardware e montagem

| Figura 1 — Parte de potência | Figura 3 — ESP32 DevKit V1 | Figura 4 — PZEM-004T v3.0 |
| :---: | :---: | :---: |
| ![Figura 1 — Parte de potência](imagens/figura-01-parte-potencia.jpg) | ![Figura 3 — ESP32 DevKit V1](imagens/figura-03-esp32-devkit-v1.jpg) | ![Figura 4 — PZEM-004T v3.0](imagens/figura-04-pzem-004t.jpg) |

| Figura 5 — Zero Cross H11AA1 | Figura 6 — Relés 8 canais | Figura 7 — Contator CJX2-1201 |
| :---: | :---: | :---: |
| ![Figura 5 — Zero Cross H11AA1](imagens/figura-05-zero-cross-h11aa1.jpg) | ![Figura 6 — Relés 8 canais](imagens/figura-06-rele-8-canais.jpg) | ![Figura 7 — Contator CJX2-1201](imagens/figura-07-contator-cjx2-1201.jpg) |

| Figura 8 — Painel de comando | Figura 9 — Display LCD 20×4 |
| :---: | :---: |
| ![Figura 8 — Painel de comando](imagens/figura-08-painel-comando.jpg) | ![Figura 9 — Display LCD 20×4](imagens/figura-09-display-lcd-20x4.jpg) |

### Ensaios de bancada (§2.5)

| Figura 11 — Operação normal (223 V) | Figura 13 — Subtensão (197 V) | Figura 15 — Sobretensão (231 V) | Figura 17 — Precisão (207 V) |
| :---: | :---: | :---: | :---: |
| ![Figura 11 — Operação normal](imagens/figura-11-painel-operacao-normal.jpg) | ![Figura 13 — Subtensão](imagens/figura-13-painel-subtensao.jpg) | ![Figura 15 — Sobretensão](imagens/figura-15-painel-sobretensao.jpg) | ![Figura 17 — Precisão](imagens/figura-17-precisao-multimetro.jpg) |

### Interface web (§2.6)

| Figura 12 — Dashboard (normal) | Figura 19 — Aba Dashboard | Figura 20 — Aba Proteções |
| :---: | :---: | :---: |
| ![Figura 12 — Dashboard em operação normal](imagens/figura-12-dashboard-operacao-normal.jpg) | ![Figura 19 — Aba Dashboard](imagens/figura-19-dashboard.jpg) | ![Figura 20 — Aba Proteções](imagens/figura-20-aba-protecoes.jpg) |

| Figura 21 — Aba WiFi | Figura 22 — Aba Logs | Figura 23 — Aba Sistema |
| :---: | :---: | :---: |
| ![Figura 21 — Aba WiFi](imagens/figura-21-aba-wifi.jpg) | ![Figura 22 — Aba Logs](imagens/figura-22-aba-logs.jpg) | ![Figura 23 — Aba Sistema](imagens/figura-23-aba-sistema.jpg) |

## Limitações e trabalhos futuros (§3.4–§3.6)

- Sem prioridade entre controle local e remoto (prevalece o último comando).
- Alimentação derivada da própria rede monitorada: queda de energia desliga também o ESP32/web.
- Frequência medida mas **não usada como critério de proteção**; fonte chaveada de 5 V fica energizada mesmo com o contator aberto.
- Carga limitada a **12 A** (contator), embora o PZEM meça até 100 A.
- Interface **HTTP sem autenticação/criptografia**; senha do AP fixa no firmware.
- Futuro: banco de dados/relatórios, app móvel, PZEM trifásico, alimentação externa, proteção por frequência e HTTPS/autenticação.

Resumo em [docs/08-limitacoes-e-trabalhos-futuros.md](docs/08-limitacoes-e-trabalhos-futuros.md).

## Licença

Código-fonte sob licença **MIT** — veja [LICENSE](LICENSE).

> ⚠️ **Segurança elétrica:** o protótipo trabalha com rede de 220 V. A parte de potência deve permanecer protegida (chapa de PVC transparente, Figura 1) e os ensaios com variac devem ser feitos por pessoal qualificado. Este repositório é um trabalho acadêmico e não substitui equipamentos certificados.

## Citação

```
PAZ, Marco Antônio Pandolfo; RIBEIRO, Pedro de Andrade Aquino; GRACINO, Samuel de Souza;
EVANGELISTA, Vitor Bonilha Ribeiro; MARIANO, Vitor Ribeiro.
Analisador e controlador de rede elétrica com interface web.
Santos/SP: ETEC Aristóteles Ferreira, 2026. Trabalho de Conclusão de Curso (Técnico em Automação Industrial).
Orientador: Prof. Marcelo Luiz.
```
