# Componentes e custo estimado — Tabela 2 (§3.3)

Fonte: Monografia §3.3, Tabela 2 (valores de mercado; na aquisição efetiva o grupo obteve custo inferior, por promoções).

| Componente | Qtd | Custo estimado (R$) | Observação |
|---|---:|---:|---|
| ESP32 DevKit V1 | 1 | 40,00 – 70,00 | 30 pinos, Micro USB |
| Módulo PZEM-004T (v3.0) | 1 | 90,00 – 150,00 | 80–260 V, até 100 A com TC externo |
| Módulo com optoacoplador H11AA1 | 1 | 25,00 – 60,00 | Detecção de passagem por zero |
| Módulo de relés de 8 canais | 1 | 40,00 – 70,00 | 6 canais usados no firmware |
| Contator CJX2-1201 (tripolar, 12 A) | 1 | 49,20 | Chaveamento da carga |
| Display LCD 20×4 com interface I2C | 1 | 55,00 – 90,00 | Painel local |
| Fonte chaveada de 5 V e 6 A | 1 | 30,00 – 60,00 | Alimentação da lógica |
| Chapa de PVC transparente | 1 | 10,00 – 20,00 | Proteção das partes energizadas |
| **TOTAL ESTIMADO** |  | **339,20 – 569,20** |  |

Componentes auxiliares não listados na Tabela 2 (botões UP/DOWN/SELECT, buzzer, sinalizadores, fusível, chave, bornes, cabos e caixa PVC) completam a montagem — ver [README.md](README.md) e Figuras 1 e 8.

## Comparação de custo (§2.7)

Valores comerciais citados na monografia (sem impostos/frete, moedas distintas — comparação apenas indicativa):

- SONOFF POWCT: US$ 34,90 (promocional)
- SONOFF POW Elite: US$ 16,90 (promocional)
- Shelly Pro EM-50: ~R$ 684 (Pix) / R$ 720 (lista), varejista nacional

Os produtos de menor valor não descrevem proteção contra subtensão/sobretensão, que o protótipo oferece. Detalhes em [../docs/07-comparacao-mercado.md](../docs/07-comparacao-mercado.md).
