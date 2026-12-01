# 03 — Controle das cargas e interface local (§2.3)

> Monografia §2.3 e Figuras 6–9. Firmware: `controle()`, `atualizarCondicao()`, `sinalizacao()`, menu LCD (`menuManager`), `tarefaBotoes()`.

## Cadeia de acionamento

![Relés 8 canais](../imagens/figura-06-rele-8-canais.jpg)
![Contator CJX2-1201](../imagens/figura-07-contator-cjx2-1201.jpg)

```
ESP32 GPIO 27 → Relé canal 1 → bobina do contator CJX2-1201 (tripolar, 12 A) → carga
ESP32 GPIO 32/26 → Relés Zero Cross (2 canais)
ESP32 GPIO 14/4/13 → Sinalizadores subtensão / normal / sobretensão (3 canais)
```

- O GPIO não energiza a bobina diretamente; o **módulo de relés de 8 canais** (6 usados) isola a lógica da potência.
- O **contator CJX2-1201** foi escolhido pela robustez no chaveamento de cargas de maior potência. Limite da carga comandada: **12 A**.

## Máquina de estados de proteção (`controle()`)

| Situação | Ação |
|---|---|
| Tensão < `v_min`, > `v_max`, < 50 V/zero, corrente > `i_max` ou falha do sensor | Desliga o relé do contator **imediatamente**, `estado = 0` |
| Dentro da faixa, carga desligada | `estado 0 → 1`: inicia a espera de religamento (`delayMs`, 0,5–120 min) com contagem no display e buzzer |
| Fim da espera | `estado 1 → 2`: liga o relé (`sistemaLigado = true`) |
| Carga ligada e leitura fora da faixa | Desliga e reinicia o processo |
| “Pular delay” (menu rápido) | Liga **somente se** tensão e corrente estiverem dentro da faixa |

Parâmetros padrão: `v_min = 190 V`, `v_max = 235 V`, `i_max = 50 A`, `delay = 1 min` (ajustáveis; ver [04-interface-web.md](04-interface-web.md) §2.6.2).

## Painel local — Figuras 8–9

![Painel de comando](../imagens/figura-08-painel-comando.jpg)
![Display LCD 20×4](../imagens/figura-09-display-lcd-20x4.jpg)

- **Display LCD 20×4 I2C** (`0x27`): tela principal com `TENSAO`, `CORRENTE`, `CONTATOR: LIGADO/DESLIG` e `SEL=CFG UP+DN=MENU` (Figura 9: 216 V, 0,08 A, LIGADO).
- **Botões UP / DOWN / SELECT** (GPIO 19/33/25, `INPUT_PULLUP`, debounce 20 ms):
  - `SELECT` alterna tela principal ↔ menu e confirma edição;
  - `UP`/`DOWN` navegam no menu ou ajustam limites em **passos de 5 V**;
  - `UP+DOWN` (combo, janela 200 ms) abre o **menu rápido**: mostra o IP e permite pular o delay;
  - Pressão longa de `SELECT` (3 s) e repetição automática (450 ms/120 ms) são suportadas;
  - Timeout de menu: 10 s sem atividade volta à tela principal.
- **Sinalizadores** no painel: TENSÃO BAIXA (amarelo), TENSÃO NORMAL (verde), TENSÃO ALTA (vermelho) — ver fotos dos ensaios nas Figuras 11–17.
- O painel opera **sem contato com partes energizadas** e funciona sem Wi-Fi.

Painel local e web compartilham as mesmas variáveis (mutexes anti-corrida); **não há prioridade** entre os canais — prevalece o último comando (§3.4).
