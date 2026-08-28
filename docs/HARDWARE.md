# Hardware

Este documento descreve os componentes utilizados e o mapeamento de pinos do
ESP32 empregado no protótipo do **Protetor de Tensão**.

## Lista de componentes

| Componente | Função | Observações |
| --- | --- | --- |
| ESP32 (DevKit) | Controle, comunicação e interface | Dual-core, WiFi + Bluetooth |
| PZEM-004T v3.0 | Medição elétrica (tensão, corrente, potência, energia, frequência e fator de potência) | Comunicação serial TTL a 9600 baud; mede corrente por sensor de corrente (toroidal) |
| Display LCD 20x4 com backpack I2C (PCF8574) | Interface local (menu e medições) | Endereço I2C `0x27` |
| Relé principal | Comuta a carga protegida | Contatado no GPIO 27 |
| Relé de segurança (zero-crossing) | Intertravamento: só energiza após 10 s de rede presente | GPIOs 26 e 32 |
| Relés de sinalização (3) | Indicam a condição do sistema: normal, subtensão, sobretensão/sobrecorrente | GPIOs 4, 14 e 13 |
| Detector de zero crossing | Fornece pulsos a cada semi-período da rede (~16,7 ms a 60 Hz) | GPIO 34 (somente entrada) |
| Buzzer | Alarme sonoro (beeps durante o delay e alarme contínuo nos últimos 10 s) | GPIO 18 |
| Botões de pressão (3) | Navegação no menu local: UP, DOWN, SELECT | GPIOs 19, 33 e 25, com pull-up interno |
| Fonte de alimentação 5 V | Alimentação do circuito de controle | Isola a parte de potência |

## Mapeamento de pinos

| GPIO | Sinal | Direção | Descrição |
| --- | --- | --- | --- |
| 27 | `PIN_RELE1` | saída | Relé principal da carga |
| 32 | `PIN_RELE2` | saída | Relé de segurança (zero-crossing) |
| 26 | `ZeroCrossRelay` | saída | Controle do circuito de zero-crossing |
| 14 | `PIN_RELE_UNDER` | saída | Sinalização: subtensão |
| 4 | `PIN_RELE_NORMAL` | saída | Sinalização: condição normal |
| 13 | `PIN_RELE_OVER` | saída | Sinalização: sobretensão / sobrecorrente |
| 34 | `ZERO_CROSS_PIN` | entrada | Pulso do zero-crossing da rede |
| 18 | `PIN_BUZZER` | saída | Buzzer de alarme |
| 19 | `BTN_UP` | entrada (pull-up) | Botão subir |
| 33 | `BTN_DOWN` | entrada (pull-up) | Botão descer |
| 25 | `BTN_SELECT` | entrada (pull-up) | Botão selecionar/confirmar |
| 16 | `Serial2 RX` | entrada | TX do PZEM-004T |
| 17 | `Serial2 TX` | saída | RX do PZEM-004T |
| SDA/SCL | I2C | bidirecional | Display LCD 20x4 (endereço `0x27`) |

> **Nota:** o PZEM-004T é alimentado em 220 V CA (fase/neutro) e mede a
> corrente através do sensor toroidal. Observe as normas de segurança e
> proteja o circuito de controle com fonte isolada.

## Topologia elétrica (resumo)

1. **Medição** — o PZEM-004T fornece tensão, corrente, potência, energia,
   frequência e fator de potência por serial (9600 baud, 8N1).
2. **Proteção** — o firmware avalia continuamente os limites configuráveis
   (tensão mínima/máxima e corrente máxima) e comanda o relé principal.
3. **Intertravamento de zero-crossing** — o circuito de segurança só energiza
   quando detecta a rede CA presente de forma ininterrupta por **10 s**
   (pulsos de zero-crossing com tolerância de 17 ms entre pulsos), reduzindo
   corrente de inserção e arcos de contato.
4. **Sinalização** — três saídas dedicadas indicam a condição atual
   (normal / subtensão / sobretensão ou sobrecorrente) e o buzzer emite
   alarmes sonoros.

## Fluxo de proteção

| Evento | Comportamento |
| --- | --- |
| Tensão < mínima ou > máxima | Relé abre **imediatamente** (fast-trip, verificado a cada ciclo de leitura de ~20 ms) |
| Corrente > máxima | Relé abre imediatamente |
| Falha do sensor (2 leituras inválidas seguidas) | Relé abre (condição `SENSOR_FAIL`) |
| Condição normalizada | Sistema aguarda o **delay de religar** configurado (padrão 1 min) e recerra o relé |
| "Pular delay" (menu local) | Recoloca o relé imediatamente **se** tensão e corrente estiverem nos limites |
