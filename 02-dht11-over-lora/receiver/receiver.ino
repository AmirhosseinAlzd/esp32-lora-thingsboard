#include <SPI.h>
#include <LoRa.h>

#define ss 5
#define rst 14
#define dio0 4

String packetCounter;
String temp;
String hum;

void setup() {
  Serial.begin(115200);
  while (!Serial);
  Serial.println("LoRa Receiver");

  LoRa.setPins(ss, rst, dio0);

  while (!LoRa.begin(433E6)) {  // Adjust frequency based on your location
    Serial.println(".");
    delay(500);
  }

  // Apply recommended settings
  LoRa.setSpreadingFactor(12);        // SF12 for maximum range
  LoRa.setSignalBandwidth(62.5E3);    // Narrower bandwidth for better sensitivity
  LoRa.setCodingRate4(8);             // Stronger error correction (4/8)
  LoRa.setTxPower(20);                // Maximum transmission power (20 dBm)
  LoRa.setSyncWord(0x12);             // Custom sync word to avoid interference

  Serial.println("LoRa Initializing OK!");
}

void loop() {
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    while (LoRa.available()) {
      String LoRaData = LoRa.readString();

      int firstComma = LoRaData.indexOf(',');
      int secondComma = LoRaData.indexOf(',', firstComma + 1);

      packetCounter = LoRaData.substring(0, firstComma);
      temp = LoRaData.substring(firstComma + 1, secondComma);
      hum = LoRaData.substring(secondComma + 1);

      Serial.print("Packet Counter: ");
      Serial.println(packetCounter);
      Serial.print("Temperature: ");
      Serial.println(temp);
      Serial.print("Humidity: ");
      Serial.println(hum);

      // Display RSSI and SNR
      int rssi = LoRa.packetRssi();
      float snr = LoRa.packetSnr();
      Serial.print("RSSI: ");
      Serial.println(rssi);
      Serial.print("SNR: ");
      Serial.println(snr);
    }
  }

  delay(50);
}
