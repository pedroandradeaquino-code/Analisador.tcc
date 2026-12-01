# Pinagem — ESP32 DevKit V1

Extraído do firmware (`AnalisadorTCC.ino`, `#define` e `setup()`). Conferir com a fiação física antes de alterar.

## Saídas (relés, buzzer)

| GPIO | Símbolo no código | Destino |
|---:|---|---|
| 27 | `PIN_RELE1` | Relé 1 — contator principal (carga) |
| 32 | `PIN_RELE2` | Relé 2 — lógica Zero Cross |
| 26 | `ZeroCrossRelay` | Relé Zero Cross |
| 14 | `PIN_RELE_UNDER` | Sinalizador subtensão (amarelo) |
| 4 | `PIN_RELE_NORMAL` | Sinalizador tensão normal (verde) |
| 13 | `PIN_RELE_OVER` | Sinalizador sobretensão (vermelho) |
| 18 | `PIN_BUZZER` | Buzzer |

Relés de 8 canais: 6 empregados (1 contator + 2 Zero Cross + 3 sinalização), conforme §2.3.

## Entradas

| GPIO | Símbolo no código | Origem |
|---:|---|---|
| 34 | `ZERO_CROSS_PIN` | Módulo H11AA1 — interrupção `RISING` (`zeroCrossISR`) |
| 19 | `BTN_UP` | Botão UP (`INPUT_PULLUP`) |
| 33 | `BTN_DOWN` | Botão DOWN (`INPUT_PULLUP`) |
| 25 | `BTN_SELECT` | Botão SELECT (`INPUT_PULLUP`) |

## Comunicação

| Interface | Pinos | Dispositivo |
|---|---|---|
| Serial2 (UART, 9600 8N1) | RX 16 (`RXD2`) / TX 17 (`TXD2`) | PZEM-004T v3.0 (Modbus RTU, TTL) |
| I2C (`Wire`, 100 kHz) | SDA 21 / SCL 22 | LCD 20×4, endereço `0x27` |
| USB serial | 115200 baud | Monitor serial / gravação |

## Lógica de sinalização (`sinalizacao()`)

| Condição (`condicao`) | Subtensão (14) | Normal (4) | Sobretensão (13) |
|---|---|---|---|
| `NORMAL` | LOW | HIGH | LOW |
| `UNDER` | HIGH | LOW | LOW |
| `OVER` / `OVERCURRENT` | LOW | LOW | HIGH |
| Outras (falha etc.) | HIGH | LOW | LOW |

## Zero Cross (`tarefaZeroCross`)

- Pulso com intervalo `< 17 ms` (`timeout`) → inicia contagem de `10 s` (`timeon`); ao final, liga os relés Zero Cross (GPIO 26 e 32).
- Sem pulsos → desliga os relés e zera a contagem.
- Verificação a cada 5 ms na tarefa; ISR apenas registra `millis()`.

## Observações

- O PZEM usa transformador de potencial (tensão) e TC toroidal externo (corrente) na rede monofásica — ver [../docs/02-sensoriamento.md](../docs/02-sensoriamento.md).
- O LCD é recuperado periodicamente (`LCD_RECOVERY_INTERVAL = 30 s`) e após cada troca de relé (pausa de 700 ms), por ruído de comutação.
