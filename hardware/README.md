# Hardware — Montagem do protótipo

Protótipo montado em **caixa de painel elétrico de PVC** dividida em dois lados (Monografia §2.1, Figuras 1 e 8), com **chapa de PVC transparente** sobre as partes energizadas:

- **Lado de potência** ([Figura 1](../imagens/figura-01-parte-potencia.jpg)): fonte chaveada 5 V/6 A, contator CJX2-1201, módulo de relés de 8 canais, ESP32, PZEM-004T, módulo Zero Cross (H11AA1) e bornes de entrada/saída. A chapa transparente impede o contato direto com bornes e conexões de potência sem impedir a visualização.
- **Lado de comando** ([Figura 8](../imagens/figura-08-painel-comando.jpg)): display LCD 20×4, 3 botões (UP/DOWN/SELECT), sinalizadores de tensão baixa/normal/alta, fusível e chave liga/desliga. Pode ser operado sem acesso às partes energizadas.

## Componentes principais

| Componente | Função | Figura |
|---|---|---|
| ESP32 DevKit V1 (30 pinos) | Controle, Wi-Fi, web, MQTT | [Figura 3](../imagens/figura-03-esp32-devkit-v1.jpg) |
| PZEM-004T v3.0 + TC toroidal | Tensão, corrente, potência, energia, frequência, FP | [Figura 4](../imagens/figura-04-pzem-004t.jpg) |
| Módulo Zero Cross H11AA1 | Passagem por zero (GPIO 34) | [Figura 5](../imagens/figura-05-zero-cross-h11aa1.jpg) |
| Módulo de relés 8 canais (6 usados) | Contator, Zero Cross e sinalização | [Figura 6](../imagens/figura-06-rele-8-canais.jpg) |
| Contator CJX2-1201 tripolar 12 A | Chaveamento da carga | [Figura 7](../imagens/figura-07-contator-cjx2-1201.jpg) |
| LCD 20×4 I2C + botões + buzzer | Interface local | [Figuras 8–9](../imagens/figura-09-display-lcd-20x4.jpg) |
| Fonte chaveada 5 V/6 A | Alimentação da lógica | Figura 1 |

Lista completa com quantidades e custos em [componentes.md](componentes.md) (Tabela 2, §3.3). Mapa de ligações em [pinagem.md](pinagem.md).

## Cadeia de acionamento (§2.3)

```
ESP32 (GPIO 27) → Relé canal 1 → bobina do contator CJX2-1201 → carga
ESP32 (GPIO 32/26) → Relés Zero Cross (após 10 s de pulsos < 17 ms)
ESP32 (GPIO 14/4/13) → Sinalizadores subtensão / normal / sobretensão
```

O GPIO do ESP32 não energiza a bobina do contator diretamente; o módulo de relés isola a lógica de baixa tensão do circuito de potência.

> ⚠️ **Segurança:** rede de 220 V. Manter a chapa de PVC transparente fechada em operação, usar fusível e chave geral do painel, e realizar ensaios com variac apenas com pessoal qualificado. A carga comandada é limitada a **12 A** (contator), mesmo com o PZEM medindo até 100 A.
