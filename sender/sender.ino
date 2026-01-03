/*
  Telemetria MLX90614 + LoRa (SX127x / RFM95) - SENDER
  - Lê até 5 sensores MLX90614 em I2C (endereços diferentes)
  - Envia um pacote LoRa com as temperaturas (CSV)
  - Também imprime no Serial para debug

  Hardware (Arduino Uno):
  - MLX90614: SDA=A4, SCL=A5, VCC=3.3V, GND
  - LoRa (RFM95/SX1276): SCK=13, MISO=12, MOSI=11, NSS/CS=10, RST=9, DIO0=2, VCC=3.3V, GND

  Observação: MLX90614 e LoRa normalmente são 3.3V.
*/

#include <Wire.h>
#include <SPI.h>
#include <LoRa.h>
#include <Adafruit_MLX90614.h>

// ======= MLX90614 addresses (7-bit) =======
// Default MLX90614 address is usually 0x5A.
// After changing addresses, set them here.
// If you have fewer sensors, set unused ones to 0x00.
static const uint8_t MLX_ADDRS[5] = {
  0x5A, // sensor 1
  0x50, // sensor 2
  0x55, // sensor 3
  0x4B, // sensor 4
  0x46  // sensor 5
};

Adafruit_MLX90614 mlx[5];

// ======= LoRa pins (Uno) =======
static const int LORA_CS   = 10;
static const int LORA_RST  = 9;
static const int LORA_DIO0 = 2;

// ======= LoRa frequency =======
// Use 915E6 (Brasil costuma usar 915 MHz para LoRa), ou 433E6 dependendo do seu módulo.
// Ajuste para o seu hardware/região.
static const long LORA_FREQ = 915E6;

static uint32_t readingId = 0;

static bool beginMlxAt(Adafruit_MLX90614 &dev, uint8_t addr) {
  if (addr == 0x00) return false;
  // Adafruit lib uses begin(addr) to select non-default I2C addresses
  return dev.begin(addr);
}

void setup() {
  Serial.begin(115200);
  while (!Serial) { delay(10); }

  Wire.begin();

  // LoRa init
  LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa.begin() failed. Check wiring/frequency.");
    while (true) { delay(1000); }
  }
  Serial.println("LoRa OK");

  // MLX init
  bool anyOk = false;
  for (int i = 0; i < 5; i++) {
    if (MLX_ADDRS[i] == 0x00) continue;
    if (beginMlxAt(mlx[i], MLX_ADDRS[i])) {
      anyOk = true;
      Serial.print("MLX"); Serial.print(i + 1);
      Serial.print(" OK @ 0x"); Serial.println(MLX_ADDRS[i], HEX);
    } else {
      Serial.print("MLX"); Serial.print(i + 1);
      Serial.print(" FAIL @ 0x"); Serial.println(MLX_ADDRS[i], HEX);
    }
  }

  if (!anyOk) {
    Serial.println("No MLX sensors initialized. Check I2C wiring/voltage/addresses.");
  }

  Serial.println("Sender ready.");
}

void loop() {
  // Build a small CSV packet:
  // id,t1,t2,t3,t4,t5
  // Use empty field for missing sensors.
  char packet[120];
  int n = 0;

  n += snprintf(packet + n, sizeof(packet) - n, "%lu", (unsigned long)readingId);

  for (int i = 0; i < 5; i++) {
    n += snprintf(packet + n, sizeof(packet) - n, ",");
    if (MLX_ADDRS[i] == 0x00) continue;

    float t = mlx[i].readObjectTempC();
    // If sensor is disconnected, this may return NAN.
    if (isnan(t)) {
      n += snprintf(packet + n, sizeof(packet) - n, "nan");
    } else {
      n += snprintf(packet + n, sizeof(packet) - n, "%.2f", t);
    }
  }

  // Send
  LoRa.beginPacket();
  LoRa.print(packet);
  LoRa.endPacket();

  Serial.print("TX: ");
  Serial.println(packet);

  readingId++;
  delay(500); // adjust to your sampling needs
}
