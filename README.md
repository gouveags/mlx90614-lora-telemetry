# Telemetria MLX90614 + LoRa (Icarus Fórmula SAE)

Este repositório reúne uma versão **simples e funcional** do sistema de telemetria discutido (baseado na ideia do seu rascunho), separando em três sketches:

- **Sender**: lê múltiplos **MLX90614** no mesmo barramento I2C (endereços diferentes) e envia as temperaturas por **LoRa**.
- **Receiver**: recebe pacotes LoRa e imprime no Serial, para visualização e logging.
- **MLX Address Changer**: utilitário para trocar o endereço I2C do MLX90614 (um sensor por vez).

> Contexto (Icarus): cada pneu pode receber um “cluster” de 3 sensores (3 faixas de temperatura), permitindo inferências sobre **pressão ideal**, **cambagem**, e distribuição térmica do contato pneu-pista. A mesma base pode evoluir para leitura de **temperatura de freio** e outros pontos do carro.

---

## Estrutura

```
telemetria-mlx-lora/
  sender/
    sender.ino
  receiver/
    receiver.ino
  mlx_address_changer/
    mlx_address_changer.ino
  libraries.txt
  README.md
```

---

## Bibliotecas

Veja `libraries.txt` (Arduino Library Manager):

- **LoRa** (Sandeep Mistry)
- **Adafruit MLX90614 Library**
- (dependências típicas do Adafruit: Adafruit BusIO, etc.)

---

## Ligações (Arduino Uno)

### MLX90614 (I2C)

- SDA → **A4**
- SCL → **A5**
- VCC → **3.3V**
- GND → **GND**

> Importante: MLX90614 normalmente é 3.3V. Se usar 5V, verifique seu módulo/sensor.

### LoRa (SX127x / RFM95)

- SCK → **D13**
- MISO → **D12**
- MOSI → **D11**
- NSS/CS → **D10**
- RST → **D9**
- DIO0 → **D2**
- VCC → **3.3V**
- GND → **GND**

> Em módulos LoRa, alimentação 3.3V é o padrão. Se sua placa for 5V, use conversão de nível lógico se necessário.

---

## Passo a passo recomendado

### 1) Trocar os endereços dos MLX90614 (um por vez)

O MLX90614 normalmente vem com endereço **0x5A**. Para usar vários sensores no mesmo barramento I2C, cada um precisa de um endereço diferente.

1. Abra `mlx_address_changer/mlx_address_changer.ino`
2. Ajuste:
   - `OLD_ADDR` (geralmente `0x5A`)
   - `NEW_ADDR` (um endereço livre, ex: `0x46`, `0x4B`, `0x50`, `0x55`, `0x5A`, etc.)
3. Conecte **apenas 1 MLX** no barramento (evita colisão)
4. Faça upload e abra o Serial Monitor (115200)
5. Ele faz `erase` + `write` do endereço
6. **Power-cycle** (desliga/ligue) o MLX e rode o scan novamente

Repita para cada sensor, escolhendo um `NEW_ADDR` diferente.

### 2) Configurar o Sender

Abra `sender/sender.ino` e ajuste a lista:

```cpp
static const uint8_t MLX_ADDRS[5] = { 0x5A, 0x50, 0x55, 0x4B, 0x46 };
```

- Se você tiver menos sensores, coloque `0x00` nos não usados (o código ignora).
- Ajuste a frequência LoRa (`LORA_FREQ`) para o seu hardware (ex: `915E6` ou `433E6`).

### 3) Subir o Receiver

Faça upload de `receiver/receiver.ino` em outro Arduino (ou outra placa).

### 4) Testar

- Abra o Serial Monitor do **Sender**: deve imprimir `TX: id,t1,t2,...`
- Abra o Serial Monitor do **Receiver**: deve imprimir `RX (...) RSSI=... SNR=... : id,t1,t2,...`

---

## Formato do pacote

CSV simples:

```
readingId,t1,t2,t3,t4,t5
```

Exemplo:

```
12,85.25,83.10,86.02,nan,84.77
```

- `nan` pode aparecer se um sensor estiver desconectado ou com erro de leitura.
- No carro, o ideal é evoluir o payload para algo binário (mais compacto e robusto), mas aqui mantivemos **simples** para facilitar debug.

---

## Observações de campo (carro real)

Em uma tentativa de implementação física no carro de Fórmula SAE, o projeto funcionou bem em versões estáticas/bench tests, mas a versão final no carro falhou por fatores do ambiente de implantação:

1. Vibração intensa (especialmente acima de ~50 km/h) causando desconexões mecânicas/contato intermitente
2. Problemas frequentes de interferência e perda de comunicação RF a distância (suspeita nas antenas, exigindo investigação)
3. Um Arduino queimado por ligação indevida na bateria do carro durante testes (atrasou os testes)

Esses pontos são típicos em ambiente automotivo e normalmente exigem:
- conectores/travas automotivas, alívio de tensão, encapsulamento
- alimentação regulada e proteção elétrica (fusível, TVS, buck, etc.)
- antena/ground plane e tuning do link RF

---

## Próximos passos simples (se quiser evoluir)

- trocar CSV por payload binário e incluir checksum
- adicionar timestamp e “sensor id”
- incluir mais canais (temperatura de freio, etc.)
- registrar em SD card no Receiver

---

## Autoria

Gabriel Gouvêa + Equipe Icarus UFRJ (Telemetria / Aquisição de Dados)
