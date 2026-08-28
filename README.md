# Protetor de Tensão — ESP32

![Build do firmware](https://github.com/TCCESP32/Analisador.tcc/actions/workflows/firmware.yml/badge.svg)
![License](https://img.shields.io/badge/license-MIT-blue.svg)
![Plataforma](https://img.shields.io/badge/plataforma-ESP32%20(Arduino)-green.svg)
![Versão do firmware](https://img.shields.io/badge/firmware-v2.1-orange.svg)

Sistema embarcado para **monitoramento e proteção de instalações elétricas
monofásicas** contra sobretensão, subtensão e sobrecorrente, desenvolvido com
ESP32. O dispositivo mede continuamente os parâmetros da rede, desconecta a
carga automaticamente em condições perigosas e recoloca a alimentação após um
tempo de segurança configurável — com interface local (LCD + botões), painel
web em tempo real, telemetria MQTT e histórico persistido dos eventos.

> 🎓 **Contexto acadêmico:** projeto desenvolvido como **Trabalho de
> Conclusão de Curso (TCC)**. O contexto completo, a metodologia e os
> resultados experimentais estão descritos na [monografia](#-monografia).
> *(instituição, curso, orientador e título oficial: a confirmar — ver seção
> [Monografia](#-monografia).)*

## 🎯 Objetivo

Projetar e implementar um dispositivo de proteção elétrica que:

1. **Monitore** em tempo real tensão, corrente, frequência, potência, energia
   e fator de potência de uma rede monofásica;
2. **Desconecte a carga automaticamente** quando a tensão sair da faixa
   configurável (padrão 190–235 V) ou a corrente ultrapassar o limite
   (padrão 50 A);
3. **Recoloque a alimentação** somente após normalização da rede e de um
   delay de segurança configurável (padrão 1 min), reduzindo ligações
   desnecessárias em rede instável;
4. **Informe o usuário** por display, sinalização (LED/relés), buzzer, painel
   web e notificações MQTT;
5. **Registre histórico** das medições e dos eventos para análise posterior.

## ✨ Funcionalidades

| Área | Funcionalidades |
| --- | --- |
| Medição | Tensão, corrente, frequência, potência ativa, energia acumulada e fator de potência (PZEM-004T v3.0) |
| Proteção | Fast-trip imediato para subtensão, sobretensão e sobrecorrente; proteção por falha de sensor; intertravamento por zero-crossing (10 s de rede estável) |
| Autonomia | Delay de religar configurável (0,5–120 min) com opção de "pular delay" manualmente, quando a rede está normal |
| Interface local | Display LCD 20x4 (I2C) com menu completo e 3 botões (debounce, auto-repeat, atalho UP+DOWN) |
| Painel web | Dashboard em tempo real com gráficos interativos de tensão/corrente, limites e histórico diário |
| API REST | Telemetria, configuração, histórico, logs, reinício e gerenciamento de WiFi (`docs/API.md`) |
| Rede | Modo cliente (STA) com reconexão automática; modo **AP com portal** quando não há rede configurada |
| MQTT | Telemetria (2 s), alarmes de transição e comandos remotos de ligar/desligar/reiniciar (`docs/MQTT.md`) |
| Persistência | Histórico diário em CSV (LittleFS), logs de eventos e configurações em NVS |
| Confiabilidade | Firmware multitarefa FreeRTOS (7 tarefas, semáforos e filas), recuperação automática do display, sincronização NTP (GMT-3) |

## 🛠️ Tecnologias

| Camada | Tecnologia |
| --- | --- |
| Linguagem | C/C++ (Arduino) |
| Microcontrolador | ESP32 (Arduino framework, core esp32 3.x) |
| Ambiente de desenvolvimento | Arduino IDE 2.x ou `arduino-cli` |
| Protocolos | WiFi 802.11, HTTP/REST + JSON, MQTT, NTP, I2C, UART |
| Medição | PZEM-004T v3.0 (tensão, corrente, potência, energia, frequência, fator de potência) |
| Persistência | NVS (configurações), LittleFS (histórico CSV e logs) |
| Interface local | LCD 20x4 com expander PCF8574 (I2C), 3 botões, buzzer |
| Sinalização | 3 relés de estado (normal / subtensão / sobretensão-sobrecorrente) + relé principal + circuito de zero-crossing |
| CI | Build automático do firmware via GitHub Actions |

### Dependências (bibliotecas)

| Biblioteca | Versão | Uso |
| --- | --- | --- |
| `ArduinoJson` | **6.21.x** (⚠️ não a v7 — API incompatível) | Serialização JSON da API e logs |
| `PZEM004Tv30` | 1.2.1 | Comunicação com o medidor PZEM-004T v3.0 |
| `LiquidCrystal_I2C` | 2.0.0 | Display LCD 20x4 via I2C |
| `PubSubClient` | 2.8 | Cliente MQTT |
| `WiFi`, `WebServer`, `DNSServer`, `Preferences`, `LittleFS`, `Wire`, `time` | core esp32 | Embutidos no core do ESP32 |

## 📁 Estrutura do projeto

```
Analisador.tcc/
├── README.md
├── LICENSE
├── .gitignore
├── .github/
│   └── workflows/
│       └── firmware.yml          # CI: compila o firmware a cada push/PR
├── docs/
│   ├── HARDWARE.md               # componentes e mapeamento de pinos
│   ├── API.md                    # referência da API REST do dispositivo
│   ├── MQTT.md                   # tópicos, payloads e comandos MQTT
│   └── DADOS.md                  # formatos dos dados (histórico, logs)
├── firmware/
│   └── Analisador/
│       ├── Analisador.ino        # firmware principal (~2.400 linhas)
│       └── web_dashboard.h       # painel web embutido (HTML/CSS/JS)
└── monografia/
    └── monografia.pdf            # (a incluir)
```

## ✅ Pré-requisitos

- **Placa:** ESP32 (ex.: DevKit v1) com porta USB para gravação;
- **Hardware do protótipo:** PZEM-004T v3.0, LCD 20x4 com backpack I2C
  (PCF8574), relés, buzzer, 3 botões, detector de zero-crossing e fonte de 5 V
  (lista completa em [`docs/HARDWARE.md`](docs/HARDWARE.md));
- **Ferramenta:** Arduino IDE 2.x **ou** `arduino-cli`;
- **Para testar a proteção:** fonte de tensão ajustável (ex.: autotransformador
  / transformador de testes) — **observe as normas de segurança ao trabalhar
  com rede CA**.

## ⚙️ Instalação

### 1. Clone o repositório

```bash
git clone https://github.com/TCCESP32/Analisador.tcc.git
cd Analisador.tcc
```

### 2. Instale as dependências

**Pelo Arduino IDE (menu *Sketch → Incluir biblioteca → Gerenciador de Bibliotecas*):**

1. `ArduinoJson` — versão **6.21.x** (não instale a v7);
2. `PZEM004Tv30` — 1.2.1;
3. `LiquidCrystal_I2C`;
4. `PubSubClient` — 2.8.

**Pelo `arduino-cli`:**

```bash
arduino-cli core update-index
arduino-cli core install "esp32:esp32"

arduino-cli lib update-index
arduino-cli lib install "ArduinoJson@6.21.5"
arduino-cli lib install "PZEM004Tv30@1.2.1"
arduino-cli lib install "LiquidCrystal_I2C"
arduino-cli lib install "PubSubClient@2.8"
```

### 3. Configure o ambiente

| Item | Valor recomendado |
| --- | --- |
| Placa (IDE) | `ESP32 Dev Module` (Gerenciador de Placas: *esp32 by Espressif Systems* ≥ 3.0.7) |
| Porta USB | a porta serial atribuída ao ESP32 |
| Monitor serial | 115200 baud |
| Flash | 4 MB (padrão) é suficiente |
| Filesystem | **LittleFS** (necessário para histórico e logs — menu *Tools → Flash filesystem tools*) |

> **Atenção:** o primeiro boot sem WiFi configurado faz o ESP32 criar uma rede
> AP. Isso é esperado — veja o passo a passo abaixo.

## ▶️ Como executar

1. **Monte o protótipo** conforme o diagrama de pinos em
   [`docs/HARDWARE.md`](docs/HARDWARE.md) e alimente o circuito de controle
   (5 V); conecte o PZEM-004T à rede monofásica medida;
2. **Grave o firmware** (IDE: *Sketch → Carregar* / CLI):

   ```bash
   arduino-cli compile --fqbn "esp32:esp32:esp32" --upload-port /dev/ttyUSB0 firmware/Analisador
   ```

3. **Primeiro acesso (modo AP):** sem rede salva, o dispositivo vira um access
   point chamado `ESP32-PROTECT-XXXXXX` (XXXXXX = finais do MAC), com senha
   `12345678`. Conecte-se a essa rede e abra `http://192.168.4.1/` — o painel
   web será exibido automaticamente (portal);
4. **Configure a rede:** na aba *WiFi*, informe SSID e senha da sua rede
   (ou use *Escanear Redes*) e salve — o dispositivo reconecta como cliente;
5. **Configure a proteção:** na aba *Proteções*, ajuste tensão mínima/máxima
   e delay de religar (ou use o menu do display local);
6. **(Opcional) Habilite o MQTT** conforme [`docs/MQTT.md`](docs/MQTT.md).

O monitor serial (115200) exibe os mesmos logs visíveis na aba *Logs* do
painel.

## 🧪 Testes

- **Build contínuo (CI):** a cada `push` ou pull request o GitHub Actions
  compila o firmware (core esp32 3.0.7 + bibliotecas acima). O selo no topo
  deste README indica o status do último build.
- **Build manual:**

  ```bash
  arduino-cli compile --fqbn "esp32:esp32:esp32" firmware/Analisador
  ```

- **Testes de bancada** (descrição completa na monografia): varredura de
  tensão com fonte ajustável para validar o disparo em subtensão/sobretensão,
  teste de sobrecorrente, teste de falha de sensor (desconexão do PZEM) e
  validação do histórico/telemetria.

## 📖 Exemplos de uso

### Menu local (display)

| Ação | Comandos |
| --- | --- |
| Navegar | `UP` / `DOWN` |
| Entrar na configuração | `SELECT` na tela principal |
| Ajustar um valor | `SELECT` no campo → `UP`/`DOWN` → `SELECT` para salvar |
| Voltar / cancelar | `UP`+`DOWN` juntos (combo) |
| Menu rápido (IP / pular delay) | `UP`+`DOWN` na tela principal |

### Consultar telemetria pela API

```bash
curl -s http://<ip-do-esp32>/api/data
# {"voltage":227.0,"current":1.24,"frequency":60.01,...}

curl -s http://<ip-do-esp32>/api/config
# {"v_min":190,"v_max":235,"i_max":50,"delay":1}
```

### Alterar os limites de proteção pela API

```bash
curl -s -X POST http://<ip-do-esp32>/api/config \
  -H 'Content-Type: application/json' \
  -d '{"v_min":185,"v_max":240,"delay":2}'
# {"success":true}
```

### Comandos remotos via MQTT

```bash
mosquitto_pub -t 'esp32/protector/command' -m 'relay on'    # ligar a carga
mosquitto_pub -t 'esp32/protector/command' -m 'relay off'   # desligar a carga
mosquitto_sub -t 'esp32/protector/telemetry' -v             # ver telemetria
```

Detalhes em [`docs/MQTT.md`](docs/MQTT.md) e [`docs/API.md`](docs/API.md).

## 📊 Resultados obtidos

O dispositivo gera seus próprios dados de validação:

- **Gráficos em tempo real** de tensão e corrente com os limites de proteção
  (aba *Dashboard* do painel web);
- **Histórico diário** (1 amostra/min, até 240 pontos/dia) com os estados de
  proteção — exportável via API e plotável fora do dispositivo
  ([`docs/DADOS.md`](docs/DADOS.md) tem um exemplo com Python/pandas);
- **Logs de eventos** (disparos de proteção, reconexões de WiFi, comandos
  remotos) com horário NTP.

> Os **resultados experimentais completos** (mensurações, comparativos e
> análise crítica) constam na [monografia](monografia/monografia.pdf).

## 🖼️ Imagens e gráficos

*As fotos do protótipo, do bancada de testes e os gráficos de resultado serão
incluídos nesta seção assim que o material complementar do TCC for anexado ao
repositório.*

## 📄 Monografia

- **Arquivo:** [monografia/monografia.pdf](monografia/monografia.pdf) *(a
  incluir)*
- **Instituição:** *(a confirmar)*
- **Curso:** *(a confirmar)*
- **Orientador(a):** *(a confirmar)*

## 🚧 Limitações

- Projeto **monofásico** (uma medição; não cobre redes trifásicas);
- A configuração **MQTT não pode ser alterada pelo painel web** (apenas via
  código/NVS) — tópicos `status` e `config` ficam reservados, sem uso na
  versão atual;
- Histórico limitado a **240 pontos/dia** (espaço do LittleFS) e **4 minutos
  em RAM**; logs limitados a 30 eventos (buffer circular);
- A API local **não possui autenticação** (adequado para rede doméstica/uso
  acadêmico — não expor diretamente à internet);
- O protótipo depende de um **relé mecânico** para a comutação principal
  (adequado às correntes do protótipo; para correntes maiores, contatores).

## 🔭 Trabalhos futuros

- Configuração de MQTT/WiFi pelo painel web e atualização de firmware **OTA**;
- Autenticação e HTTPS no painel web;
- Armazenamento de histórico em **SD card** (maior resolução e duração);
- Suporte a **redes trifásicas** (múltiplos medidores PZEM em um barramento);
- Integração com ecossistemas de automação (Home Assistant, Node-RED) e
  relatórios de consumo/energia;
- Suíte de testes automatizada (simulação de leituras do PZEM) e análise
  estática no CI.

## ✍️ Autoria

- **Autor(a):** *(nome completo a confirmar)*
- **Organização/repositório:** [TCCESP32](https://github.com/TCCESP32)
- **Orientador(a) / instituição:** *(a confirmar)*

Este projeto foi desenvolvido como **Trabalho de Conclusão de Curso (TCC)**
— *(instituição, curso e ano a confirmar)*.

## 📄 Licença

Distribuído sob a licença **MIT** — veja o arquivo [LICENSE](LICENSE).

---

<p align="center"><em>Protetor de Tensão — monitoramento e proteção elétrica com ESP32 · TCCESP32</em></p>
