# 07 — Comparação com produtos disponíveis no mercado (§2.7)

> Monografia §2.7, Tabela 1. Produtos: Shelly Pro EM-50, SONOFF POWCT, SONOFF POW Elite e disjuntor inteligente Tuya 63 A (dados de fabricantes/varejistas, out/2026; “não informada” = ausente nas páginas consultadas).

## Tabela 1 (resumo)

| Critério | Protótipo | Shelly Pro EM-50 | SONOFF POWCT | SONOFF POW Elite | Tuya 63 A |
|---|---|---|---|---|---|
| Faixa V / A | 80–260 V; até 100 A (CT) | 100–260 V; 0–50 A | 100–240 V; 0–100 A (CT) | 100–240 V; 16/20 A | 90–300 V; 63 A |
| Grandezas / exatidão | V, A, W, Hz, FP, kWh; 0,5% | V, A, potências, FP, energia; ±1% a ±2% | Energia consumida/injetada; n.i. | Potência, V, A, consumo; n.i. | V, A, potência; n.i. |
| Sub/sobretensão | **Sim, configurável** | n.i. | n.i. | Limites V/A/W do usuário | **Sim** (+ sobrecarga) |
| Comando da carga | Relé + contator 12 A | Contato seco 2 A | Contato seco 2 A | Relé 16/20 A | Disjuntor 63 A |
| Interface | LCD+botões, web no ESP32, MQTT | Web, nuvem, MQTT, API | App eWeLink CUBE | Display + app eWeLink | App Tuya/Smart Life |
| Histórico | 240 amostras + diário 1/min + 30 eventos | ≥ 60 dias, 1 min | Horário, 6 meses | Horário, 6 meses | n.i. |
| Personalização | **Código aberto** | Scripts, webhooks, API | Integração Matter | App/voz | Limitada ao app |

## Conclusões da monografia

- **Medição:** protótipo cobre as 6 grandezas com 0,5% (ensaio: ~0,1%); só o Shelly declara exatidão (±1–2%). Faixa de corrente (100 A) equivale ao POWCT e supera o Shelly (50 A); a carga fica limitada aos **12 A do contator**.
- **Proteção/comando:** Shelly e POWCT só têm saída de 2 A sem proteção descrita; POW Elite tem limites sem nomear sub/sobretensão; só o Tuya informa essas proteções. O protótipo reúne medição + proteção configurável (50–300 V, passo 5 V) + religamento temporizado + contator, com atuação < 200 ms.
- **Acesso:** web no próprio ESP32 (sem conta/nuvem) + LCD local + MQTT, contra apps de fabricante (SONOFF/Tuya).
- **Histórico:** protótipo **inferior** (240 amostras, diário 1/min, 30 eventos) vs. 60 dias/6 meses dos comerciais.
- **Custo:** R$ 339,20–569,20 (Tabela 2) vs. US$ 16,90–34,90 (SONOFF) e ~R$ 684–720 (Shelly) — moedas e condições distintas, comparação indicativa.
- **Vantagem central:** código aberto (permite, p. ex., múltiplos PZEM para trifásico). Contrapartida: unidade única, não certificada, sem ensaios de longa duração.
