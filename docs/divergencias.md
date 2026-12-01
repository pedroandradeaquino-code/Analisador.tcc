# Divergências entre a monografia e o firmware v2.1

Documento de alinhamento: o texto da monografia descreve o sistema como ensaiado/apresentado; o código atual (`firmware/AnalisadorTCC/AnalisadorTCC.ino`, v2.1) apresenta os pontos abaixo. **Nenhum código foi alterado** nesta reorganização — os itens servem para revisão da banca e para o backlog.

| # | Monografia | Firmware v2.1 (verificado) | Ação sugerida |
|---|---|---|---|
| 1 | §2.4 lista rota `/api/relay`; §2.6.1 descreve botão LIGAR/DESLIGAR no Dashboard (Figura 19) | **Sem** handler `/api/relay` e **sem** botão de acionamento no `webHTML` (nenhum `fetch('/api/relay')`). Comando manual remoto existe via **MQTT** (`relay on/off`) | Implementar rota + botão **ou** corrigir §2.4/§2.6.1 e Figura 19 |
| 2 | Descrição da Figura 2: “Buffer de Logs (RAM, 50 registros)”, “EEPROM” | `MAX_LOGS = 30`, persistência em **Preferences (NVS)** + **LittleFS** (`/logs.json`); histórico RAM 240 + diário 1/min | Atualizar descrição da Figura 2 |
| 3 | §2.6.1: cartão “Acionamento” com confirmação do operador | Cartão não presente no HTML atual; captura `figura-19-dashboard.jpg` também não mostra o botão (mostra falha de sensor) | Alinhar texto, figura e código |
| 4 | Figuras 12, 14, 16, 18 (dashboards dos ensaios) e 10 (simulação) | Não vieram como arquivos separados; reaproveitado `dashboard finalizada` (Fig. 12/19) | Inserir as capturas originais em `imagens/` |
| 5 | Figura 24 (QR Code do repositório) | Não fornecida | Gerar QR para a URL do repositório e inserir |
| 6 | Limites citados nos ensaios (200–225 V, 200–220 V) | Padrões do código: 190–235 V, `i_max` 50 A, delay 1 min | Sem ação — ensaios usaram limites temporários; mantido como registro |

> Itens 1–3 não afetam os resultados dos ensaios (§2.5), que foram realizados pelo painel local e registrados nas Figuras 11–17.
