/*
  MLX90614 Address Changer (I2C)
  - Conecta 1 sensor por vez
  - Troca o endereço I2C do MLX90614 (EEPROM "SA")
  - Requer reset/power-cycle do sensor após gravar

  Como usar:
  1) Conecte APENAS UM MLX90614 no barramento (SDA=A4, SCL=A5, 3.3V, GND)
  2) Configure OLD_ADDR e NEW_ADDR abaixo
  3) Faça upload e abra o Serial Monitor (115200)
  4) Ele tenta: apagar (write 0x0000) e depois escrever (new_addr + 0x00)
  5) Desligue/ligue o sensor e confirme no scan.

  Nota importante:
  - A maioria dos MLX90614 vem em 0x5A.
  - Use endereços 7-bit (0x00..0x7F), evitando 0x00/0x7F e evitando colisões.
*/

#include <Wire.h>

static const uint8_t OLD_ADDR = 0x5A;
static const uint8_t NEW_ADDR = 0x46; // ajuste

static const uint8_t MLX_CMD_EE_SA = 0x2E; // EEPROM: slave address word

// CRC-8/SMBus (poly 0x07)
static uint8_t crc8_smbus(const uint8_t *data, size_t len) {
  uint8_t crc = 0x00;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (uint8_t b = 0; b < 8; b++) {
      if (crc & 0x80) crc = (uint8_t)((crc << 1) ^ 0x07);
      else crc <<= 1;
    }
  }
  return crc;
}

// Write a 16-bit word to MLX EEPROM command with correct PEC.
static bool mlx_write_word(uint8_t addr, uint8_t cmd, uint16_t value) {
  // Packet for CRC: [addr<<1][cmd][low][high]
  uint8_t frame[4];
  frame[0] = (uint8_t)(addr << 1);
  frame[1] = cmd;
  frame[2] = (uint8_t)(value & 0xFF);
  frame[3] = (uint8_t)((value >> 8) & 0xFF);
  uint8_t pec = crc8_smbus(frame, 4);

  Wire.beginTransmission(addr);
  Wire.write(cmd);
  Wire.write(frame[2]); // low
  Wire.write(frame[3]); // high
  Wire.write(pec);
  uint8_t err = Wire.endTransmission(true);

  return err == 0;
}

static void i2c_scan() {
  Serial.println("I2C scan:");
  for (uint8_t a = 1; a < 0x7F; a++) {
    Wire.beginTransmission(a);
    uint8_t err = Wire.endTransmission(true);
    if (err == 0) {
      Serial.print(" - Found 0x"); Serial.println(a, HEX);
    }
  }
}

static bool set_mlx_address(uint8_t oldAddr, uint8_t newAddr) {
  // Step 1: erase address (write 0x0000)
  Serial.println("Step 1: erase address (0x0000)...");
  if (!mlx_write_word(oldAddr, MLX_CMD_EE_SA, 0x0000)) {
    Serial.println("Erase failed (I2C NACK).");
    return false;
  }
  delay(10);
  // EEPROM write time can be ~5-10ms; be conservative:
  delay(20);

  // Step 2: write new address in low byte, keep high byte 0x00.
  // Note: MLX expects 7-bit address in low byte.
  Serial.print("Step 2: write new address 0x");
  Serial.println(newAddr, HEX);

  uint16_t wordVal = (uint16_t)newAddr; // low=newAddr, high=0x00
  if (!mlx_write_word(oldAddr, MLX_CMD_EE_SA, wordVal)) {
    Serial.println("Write new address failed (I2C NACK).");
    return false;
  }
  delay(20);

  Serial.println("Done writing. Power-cycle the MLX and rescan.");
  return true;
}

void setup() {
  Serial.begin(115200);
  while (!Serial) { delay(10); }

  Wire.begin();
  delay(200);

  Serial.println("MLX90614 Address Changer");
  i2c_scan();

  Serial.print("Old addr: 0x"); Serial.println(OLD_ADDR, HEX);
  Serial.print("New addr: 0x"); Serial.println(NEW_ADDR, HEX);

  bool ok = set_mlx_address(OLD_ADDR, NEW_ADDR);

  if (!ok) {
    Serial.println("Address change FAILED. Check wiring and that only one MLX is on the bus.");
  } else {
    Serial.println("Address change write OK. Now power-cycle the sensor.");
  }

  Serial.println("Rescan in 5s...");
  delay(5000);
  i2c_scan();
}

void loop() {
  // no-op
}
