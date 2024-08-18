#include <SPI.h>
#include <LoRa.h>
#include <DHT.h>
#include <TinyGPS++.h>

// LoRa pins
#define ss 5
#define rst 14
#define dio0 4

// DHT11 pins
#define DHTPIN 2
#define DHTTYPE DHT11

// GPS pins
#define RXD2 16
#define TXD2 17
HardwareSerial neogps(1);

DHT dht(DHTPIN, DHTTYPE);
TinyGPSPlus gps;
int packetCounter = 0; // Packet counter

void setup() {
  Serial.begin(115200);
  while (!Serial);
  Serial.println("LoRa Sender");

  // Initialize DHT11 sensor
  dht.begin();

  // Initialize GPS
  neogps.begin(9600, SERIAL_8N1, RXD2, TXD2);

  // Setup LoRa transceiver module
  LoRa.setPins(ss, rst, dio0);
  while (!LoRa.begin(433E6)) {
    Serial.print(".");
    delay(500);
  }
  LoRa.setSyncWord(0xF3);
  // Apply recommended settings
  LoRa.setSpreadingFactor(10);        
  LoRa.setSignalBandwidth(125E3);    // Narrower bandwidth for better sensitivity
  LoRa.setCodingRate4(8);             // Stronger error correction (4/8)
  LoRa.setTxPower(20);                // Maximum transmission power (20 dBm)
  LoRa.setSyncWord(0x12);             // Custom sync word to avoid interference
  Serial.println("LoRa Initializing OK!");
}

void loop() {
  // Read temperature and humidity data
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  boolean newData = false;
  unsigned long start = millis();
  
  while (millis() - start < 1000) {
    if (neogps.available()) {
      if (gps.encode(neogps.read())) {
        newData = true;
      }
    }
  }

  if (newData && !isnan(h) && !isnan(t)) {
    Serial.print("Sending packet #");
    Serial.print(packetCounter);
    Serial.print(", Temperature: ");
    Serial.print(t);
    Serial.print(", Humidity: ");
    Serial.print(h);
    Serial.print(", Latitude: ");
    Serial.print(gps.location.lat(), 6);
    Serial.print(", Longitude: ");
    Serial.println(gps.location.lng(), 6);

    // Send LoRa packet
    LoRa.beginPacket();
    LoRa.print(packetCounter); // Send packet number
    LoRa.print(",");
    LoRa.print(t);
    LoRa.print(",");
    LoRa.print(h);
    LoRa.print(",");
    LoRa.print(gps.location.lat(), 6);
    LoRa.print(",");
    LoRa.print(gps.location.lng(), 6);
    LoRa.endPacket();

    packetCounter++; // Increment packet counter
  } else {
    Serial.println("Failed to read from sensors!");
  }

  delay(5000);
}
