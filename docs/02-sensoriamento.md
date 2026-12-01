# 02 — Sensoriamento das grandezas elétricas (§2.2)

> Monografia §2.2 e Figuras 4–5. Firmware: `tarefaPZEM()`, `tarefaZeroCross()`, `zeroCrossISR()`.

## PZEM-004T (v3.0) — Figura 4

![PZEM-004T](../imagens/figura-04-pzem-004t.jpg)

- Mede **tensão, corrente, potência ativa, frequência, fator de potência e energia acumulada** da rede monofásica.
- Ligações: transformador de potencial (tensão) + **transformador de corrente toroidal externo** (corrente).
- Comunicação com o ESP32 por **UART/TTL (RX 16 / TX 17, 9600 baud)**, protocolo **Modbus RTU**, biblioteca `PZEM004Tv30`.
- Faixas: **80–260 V** e **0,02–100 A**. Exatidão declarada: **0,5%** (tensão, corrente, potência, energia) e **1%** (fator de potência) — PEACEFAIR (2021).
- Frequência: 45–65 Hz, resolução 0,1 Hz (medida e exibida, mas **não usada como critério de proteção** — §3.4).

### Ciclos de leitura (`tarefaPZEM`, núcleo 1, prioridade 4)

| Grandeza | Período |
|---|---|
| Tensão (`pzem.voltage()`) | Ciclos contínuos, pausa de **20 ms** entre leituras |
| Corrente, potência, energia, frequência, FP | A cada **8 ciclos** de tensão |

A cada leitura válida, o firmware atualiza `lastGoodTensao`, `minVoltage`/`maxVoltage` e, no ciclo completo, `currentValue`, `powerValue`, `energyValue`, `frequencyValue`, `powerFactorValue` e `maxCurrent` (sob `gPowerMutex`). Falhas consecutivas (NaN) zeram as leituras após 2 falhas e disparam o desarme rápido. Tensão fora da faixa ou corrente acima de `i_max` disparam **desarme imediato** do relé principal, sem esperar o ciclo de 20 ms da tarefa principal.

## Passagem por zero — Figura 5

![Zero Cross H11AA1](../imagens/figura-05-zero-cross-h11aa1.jpg)

- Módulo com **optoacoplador H11AA1**: isolamento elétrico entre rede e ESP32; gera pulso quando a tensão alternada passa por ~0 V.
- Entrada **GPIO 34**, interrupção de hardware `RISING` (`zeroCrossISR` registra `millis()`).
- Lógica (`tarefaZeroCross`, a cada 5 ms):
  - Pulsos com intervalo **< 17 ms** (`timeout`) → inicia contagem de **10 s** (`timeon`); ao final, liga os relés Zero Cross (GPIO 26 e 32).
  - Ausência de pulsos → desliga os relés e zera a contagem.
- Uso típico: acionamento controlado em CA (relés de estado sólido, TRIACs), reduzindo interferências e picos de corrente.

## Validação da exatidão

Ensaio com variac + multímetro True RMS: **207,2 V (multímetro) × 207,0 V (protótipo)** — diferença de 0,2 V (~0,1%), compatível com os 0,5% do fabricante. Ver [06-testes-e-resultados.md](06-testes-e-resultados.md) (Figuras 17–18).
