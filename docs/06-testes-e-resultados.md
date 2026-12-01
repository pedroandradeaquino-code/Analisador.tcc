# 06 — Testes e resultados (§2.5)

> Monografia §2.5 e Figuras 11–18. Fonte: **variac** (autotransformador variável) + multímetro **Minipa ET-2042E True RMS** como referência. Limites configurados pelo painel local em cada ensaio.

## Operação normal — 223 V (Figuras 11–12)

![Painel 223 V](../imagens/figura-11-painel-operacao-normal.jpg)
![Dashboard normal](../imagens/figura-12-dashboard-operacao-normal.jpg)

Tensão dentro da faixa → contator **ligado**, condição **NORMAL** no display e no dashboard. O sistema não atua indevidamente.

## Subtensão — 197 V (Figuras 13–14)

Limites configurados: **200 V (mín) / 225 V (máx)**. Variac reduzido de ~220 V para **197 V** → firmware desliga o contator, condição **SUBTENSÃO**, relé desligado. Multímetro no lado da carga: **~0 V** (carga isolada).

![Painel subtensão](../imagens/figura-13-painel-subtensao.jpg)

## Sobretensão — 231 V (Figuras 15–16)

Limites configurados: **200 V (mín) / 220 V (máx)**. Variac elevado até **231 V** → contator desligado, condição **SOBRETENSÃO**, ~0 V no lado da carga.

![Painel sobretensão](../imagens/figura-15-painel-sobretensao.jpg)

> Observação da monografia: o indicador “Qualidade da Rede” (proximidade a 230 V) não penaliza sobretensão como subtensão — melhoria futura.

## Precisão — 207 V (Figuras 17–18)

![Precisão](../imagens/figura-17-precisao-multimetro.jpg)

| Instrumento | Leitura |
|---|---|
| Multímetro de referência | **207,2 V** |
| Protótipo (display + dashboard) | **207,0 V** |
| Diferença | **0,2 V (~0,1%)** |

Compatível com a exatidão de 0,5% do PZEM-004T e com a hipótese 1.4(a).

## Tempo de atuação

Nos ensaios de subtensão e sobretensão, o tempo entre a detecção da tensão fora da faixa e o desligamento do relé do contator foi **< 200 ms**.

## Acesso multi-cliente

**25/09/2026:** 3 celulares (Chrome) conectados ao AP do ESP32 por 5 min, 4 repetições. Todos atuaram e desatuaram o contator pela interface web, com atualização do estado exibido — **sem falhas**.

## Grandezas complementares

Corrente, potência ativa, frequência, fator de potência e energia foram medidas normalmente (display + dashboard). Na apresentação, uma **maquete residencial** demonstrará corrente e consumo em tempo real.

Protocolo de repetição dos ensaios: [../testes/README.md](../testes/README.md).
