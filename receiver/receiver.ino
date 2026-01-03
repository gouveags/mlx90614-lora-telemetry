/*
  Telemetria MLX90614 + LoRa (SX127x / RFM95) - RECEIVER
  - Recebe pacotes LoRa e imprime no Serial, incluindo RSSI

  Hardware (Arduino Uno):
  - LoRa (RFM95/SX1276): SCK=13, MISO=12, MOSI=11, NSS/CS=10, RST=9, DIO0=2, VCC=3.3V, GND
*/

#include <SPI.h>
#include <LoRa.h>

// ======= LoRa pins (Uno) =======
static const int LORA_CS   = 10;
static const int LORA_RST  = 9;
static const int LORA_DIO0 = 2;

// ======= LoRa frequency =======
static const long LORA_FREQ = 915E6;

void setup() {
  Serial.begin(115200);
  while (!Serial) { delay(10); }

  LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);

  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa.begin() failed. Check wiring/frequency.");
    while (true) { delay(1000); }
  }

  Serial.println("Receiver ready. Waiting packets...");
}

void loop() {
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String msg;
    while (LoRa.available()) {
      msg += (char)LoRa.read();
    }

    long rssi = LoRa.packetRssi();
    float snr = LoRa.packetSnr();

    Serial.print("RX (");
    Serial.print(packetSize);
    Serial.print(" bytes) RSSI=");
    Serial.print(rssi);
    Serial.print("dBm SNR=");
    Serial.print(snr);
    Serial.print(" : ");
    Serial.println(msg);
  }
}
