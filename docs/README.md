# Documentação técnica — organizada conforme a monografia

Cada documento corresponde a um capítulo/seção da monografia ([texto integral](../monografia/monografia_tcc_em_texto.txt)) e descreve o comportamento **verificado no firmware v2.1** (`firmware/AnalisadorTCC/AnalisadorTCC.ino`). Divergências entre texto e código estão reunidas em [divergencias.md](divergencias.md).

| # | Documento | Monografia | Conteúdo |
|---|---|---|---|
| 01 | [Arquitetura](01-arquitetura.md) | §2.1 | 3 camadas, diagrama de blocos (Figura 2), 7 tarefas FreeRTOS, caixa PVC |
| 02 | [Sensoriamento](02-sensoriamento.md) | §2.2 | PZEM-004T v3.0, Zero Cross H11AA1, ciclos de leitura |
| 03 | [Controle e painel local](03-controle-e-painel-local.md) | §2.3 | Relés, contator CJX2-1201, máquina de estados, LCD e botões |
| 04 | [Interface web](04-interface-web.md) | §2.4 + §2.6 | 5 abas, AJAX, gráficos, qualidade da rede |
| 05 | [API e MQTT](05-api-e-mqtt.md) | §2.4 (referência) | Rotas HTTP reais e tópicos MQTT |
| 06 | [Testes e resultados](06-testes-e-resultados.md) | §2.5 | Ensaios com variac, precisão, multi-cliente |
| 07 | [Comparação com o mercado](07-comparacao-mercado.md) | §2.7 | Tabela 1 (Shelly, SONOFF, Tuya) |
| 08 | [Limitações e futuro](08-limitacoes-e-trabalhos-futuros.md) | §3.4–§3.6 | Limitações, recomendação industrial, trabalhos futuros |
| — | [Divergências](divergencias.md) | — | Pontos em que o texto difere do firmware atual |

Documentos de hardware: [componentes e custo (Tabela 2)](../hardware/componentes.md) · [pinagem](../hardware/pinagem.md) · [montagem](../hardware/README.md).
Figuras: [legenda das Figuras 1–24](../imagens/LEGENDA.md).
