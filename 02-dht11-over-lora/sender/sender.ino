#include <SPI.h>
#include <LoRa.h>
#include <DHT.h>

// Define the pins used by the transceiver module
#define ss 5
#define rst 14
#define dio0 4

#define DHTPIN 2
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

// Declare the counter variable
int counter = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial);
  Serial.println("LoRa Sender");

  dht.begin();

  LoRa.setPins(ss, rst, dio0);

  // Replace the LoRa.begin(---E-) argument with your location's frequency 
  while (!LoRa.begin(433E6)) {  // Adjust frequency based on your location
    Serial.println(".");
    delay(500);
  }

  // Apply recommended settings
  LoRa.setSpreadingFactor(10);        // SF12 for maximum range
  LoRa.setSignalBandwidth(125E3);    // Narrower bandwidth for better sensitivity
  LoRa.setCodingRate4(8);             // Stronger error correction (4/8)
  LoRa.setTxPower(20);                // Maximum transmission power (20 dBm)
  LoRa.setSyncWord(0x12);             // Custom sync word to avoid interference

  Serial.println("LoRa Initializing OK!");
}

void loop() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    Serial.println("Failed to read from DHT sensor!");
    return;
  }

  Serial.print("Sending packet: ");
  Serial.print(counter);
  Serial.print(":");
  Serial.print(t);
  Serial.print(", ");
  Serial.println(h);

  LoRa.beginPacket();
  LoRa.print(counter);
  LoRa.print(",");
  LoRa.print(t);
  LoRa.print(",");
  LoRa.print(h);
  LoRa.endPacket();

  counter++;
  delay(5000);
}
