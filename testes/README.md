# Testes — Protocolo de ensaios (§2.5)

Procedimento para reproduzir os ensaios da Seção 2.5 da monografia. Os resultados obtidos estão documentados em [../docs/06-testes-e-resultados.md](../docs/06-testes-e-resultados.md).

## Equipamentos

- Protótipo montado com chapa de PVC transparente fechada
- **Variac** (autotransformador variável CA)
- **Multímetro True RMS** (referência utilizada: Minipa ET-2042E)
- Dispositivos móveis (smartphones) para o ensaio multi-cliente

> ⚠️ **Segurança:** ensaios em 220 V com variac devem ser realizados apenas por pessoal qualificado, com proteção de bancada e respeitando o limite de **12 A** do contator CJX2-1201.

## Roteiro de ensaios

### 1. Operação normal (Figuras 11–12)
1. Ajustar limites (ex.: 190–235 V, delay 1 min).
2. Aplicar **~223 V** pelo variac.
3. Verificar: contator **LIGADO**, condição **NORMAL** no LCD e no dashboard, sinalizador verde aceso.

### 2. Subtensão (Figuras 13–14)
1. Ajustar limites pelo painel: **200 V (mín) / 225 V (máx)**.
2. Reduzir a tensão no variac de ~220 V para **197 V**.
3. Verificar: contator desliga em **< 200 ms**, condição **SUBTENSÃO**, sinalizador amarelo aceso, multímetro na saída da carga **~0 V**.

### 3. Sobretensão (Figuras 15–16)
1. Ajustar limites pelo painel: **200 V (mín) / 220 V (máx)**.
2. Elevar a tensão no variac até **231 V**.
3. Verificar: contator desliga em **< 200 ms**, condição **SOBRETENSÃO**, sinalizador vermelho aceso, multímetro na saída da carga **~0 V**.

### 4. Precisão (Figuras 17–18)
1. Aplicar tensão intermediária (ex.: **207 V**) com o variac.
2. Comparar a leitura do multímetro True RMS (**207,2 V**) com o display e o dashboard (**207,0 V**).
3. Desvio esperado: ≤ 0,5% (exatidão declarada do PZEM-004T v3.0).

### 5. Acesso multi-cliente
1. Conectar **3 smartphones** (navegador Chrome) ao Access Point do ESP32.
2. Manter conectados por **5 min**, realizando **4 repetições** de acionamento/leitura.
3. Verificar atualização simultânea em todos os clientes sem travamentos.

## Lacunas registradas (§3.4)
Ensaios ainda não documentados formalmente: desarme por sobrecorrente (`i_max`), variações de frequência fora de 45–65 Hz e operação em regime prolongado.
