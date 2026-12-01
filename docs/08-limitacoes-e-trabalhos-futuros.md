# 08 — Limitações, recomendação industrial e trabalhos futuros (§3.4–§3.6)

> Monografia §3.4–§3.6. Hipóteses (1.4) e objetivos (1.5.2) foram considerados cumpridos (§3.2, §3.7).

## Limitações identificadas (§3.4)

1. **Sem prioridade local × remoto:** painel e web compartilham variáveis; prevalece o último comando. Pode gerar conflito com múltiplos operadores.
2. **Alimentação pela rede monitorada:** queda de energia/disjuntor a montante desliga também ESP32, display e web — sem alerta da própria queda; logs (10 s) e histórico (1 min) podem perder os últimos eventos. Ao voltar, o relé parte desligado e cumpre o delay de religamento.
3. **Frequência não protege:** PZEM mede 45–65 Hz, mas o desarme é só por tensão, sobrecorrente ou falha de sensor. A fonte chaveada de 5 V fica energizada com o contator aberto; fora da faixa de frequência, o fluxo (V/f) satura o núcleo e aquece a fonte. Mitigação: fonte de faixa ampla ou proteção a montante.
4. **Carga limitada a 12 A** (contator), embora o PZEM meça 100 A e `i_max` possa ser ajustado até 100 A — cabe ao operador compatibilizar.
5. **HTTP sem autenticação/criptografia:** qualquer dispositivo na rede pode consultar e alterar limites; senha do AP fixa no firmware.
6. **Ensaios limitados:** variação de tensão com variac + multi-cliente; desarme por sobrecorrente, variações de frequência e regime prolongado não documentados.

## Recomendação industrial (§3.5)

Adicionar **proteção contra sobretensão (transientes) no módulo PZEM-004T** para ambientes industriais, aumentando robustez e vida útil sem mudar a arquitetura.

## Trabalhos futuros (§3.6)

a) Banco de dados + relatórios automáticos de consumo/qualidade de energia;
b) Aplicativo móvel dedicado (substituindo a web);
c) Mais PZEM-004T para redes trifásicas;
d) Alimentação externa do ESP32 (web disponível em queda total da rede);
e) Limites de frequência configuráveis + fonte de faixa ampla/proteção a montante;
f) Autenticação e HTTPS na interface web.

## Síntese (§3.1–§3.2, §3.7)

Protótipo funcional e de baixo custo: atuou corretamente em subtensão (197 V) e sobretensão (231 V), precisão de ~0,1%, web responsiva sem nuvem e comparação favorável em proteção/personalização frente aos comerciais, com histórico mais limitado. Objetivo geral considerado alcançado.
