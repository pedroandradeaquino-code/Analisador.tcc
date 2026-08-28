# Integração MQTT

O firmware publica telemetria e alarmes em um broker MQTT e aceita comandos
remotos. A integração é **desativada por padrão** — para habilitá-la, veja a
seção [Configuração](#configuração).

## Tópicos

| Tópico | Direção | Conteúdo |
| --- | --- | --- |
| `esp32/protector/telemetry` | publish | Telemetria a cada 2 s |
| `esp32/protector/alarm` | publish | Alarmes (eventos de transição de estado) |
| `esp32/protector/command` | subscribe | Comandos remotos |
| `esp32/protector/status` | (reservado) | Declarado no código, sem publicação na versão atual |
| `esp32/protector/config` | subscribe | Assinado, sem tratamento implementado na versão atual |

### `esp32/protector/telemetry` (publish, a cada 2 s)

```json
{
  "tensao": 227,
  "corrente": 1.24,
  "potencia": 281.5,
  "energia": 0.132,
  "frequencia": 60.01,
  "fator_potencia": 0.97,
  "status": "ON",
  "condicao": "NORMAL"
}
```

### `esp32/protector/alarm` (publish)

Publicado apenas quando o sistema **muda** para uma condição de alarme:

```json
{ "codigo": 2, "mensagem": "Sobretensao", "tensao": 241 }
```

| Código | Evento |
| --- | --- |
| 1 | Subtensão |
| 2 | Sobretensão |
| 3 | Sobrecorrente |
| 6 | Falha no sensor PZEM |

### `esp32/protector/command` (subscribe)

| Payload (contém) | Ação |
| --- | --- |
| `relay on` / `relay 1` | Fecha o relé principal (mesmo durante o delay) |
| `relay off` / `relay 0` | Abre o relé principal |
| `restart` | Reinicia o ESP32 |

## Configuração

As credenciais ficam nas NVS (Preferences) do ESP32. Os valores padrão são
definidos na função `loadNetworkConfig()` do `Analisador.ino`:

| Chave (NVS, namespace `esp32prot`) | Significado | Padrão |
| --- | --- | --- |
| `mqtt_host` | Endereço do broker | vazio (MQTT desativado) |
| `mqtt_port` | Porta do broker | `1883` |
| `mqtt_user` | Usuário (opcional) | vazio |
| `mqtt_pass` | Senha (opcional) | vazio |
| `mqtt_enabled` | Habilita o MQTT | `false` |

> **Nota de segurança (v2.1 deste repositório):** uma versão anterior do
> firmware trazia um IP privado de um broker de testes embutido como padrão.
> Esse valor foi removido e o MQTT passou a iniciar **desativado**. Para
> habilitar, defina o endereço do broker nos defaults acima (e regrave o
> firmware) ou grave os valores nas NVS.

## Exemplos (broker local com `mosquitto`)

```bash
# instalar e iniciar o broker (Ubuntu)
sudo apt install mosquitto mosquitto-clients
sudo systemctl start mosquitto

# receber a telemetria
mosquitto_sub -h 127.0.0.1 -t 'esp32/protector/telemetry' -v

# receber alarmes
mosquitto_sub -h 127.0.0.1 -t 'esp32/protector/alarm' -v

# abrir o relé remotamente
mosquitto_pub -h 127.0.0.1 -t 'esp32/protector/command' -m 'relay on'

# fechar o relé remotamente
mosquitto_pub -h 127.0.0.1 -t 'esp32/protector/command' -m 'relay off'
```

> O MQTT também só opera com o dispositivo conectado ao WiFi (não funciona
> no modo AP).
