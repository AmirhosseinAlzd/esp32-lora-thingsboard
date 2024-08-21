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

// LED pins
#define RED_LED_1 26
#define RED_LED_2 25
#define BLUE_LED 33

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

  // Initialize LED pins
  pinMode(RED_LED_1, OUTPUT);
  pinMode(RED_LED_2, OUTPUT);
  pinMode(BLUE_LED, OUTPUT);

  // Ensure all LEDs are off initially
  digitalWrite(RED_LED_1, LOW);
  digitalWrite(RED_LED_2, LOW);
  digitalWrite(BLUE_LED, LOW);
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

  // Check for issues with DHT11
  if (isnan(h) || isnan(t)) {
    digitalWrite(RED_LED_1, HIGH); // Turn on red LED 1
    Serial.println("Failed to read from DHT11 sensor!");
  } else {
    digitalWrite(RED_LED_1, LOW); // Turn off red LED 1 if the issue is resolved
  }

  // Check for GPS issues
  if (!newData || gps.location.lat() == 0.0 || gps.location.lng() == 0.0) {
    digitalWrite(RED_LED_2, HIGH); // Turn on red LED 2
    Serial.println("GPS issue detected or location data is zero!");
  } else {
    digitalWrite(RED_LED_2, LOW); // Turn off red LED 2 if the issue is resolved
  }

  // Only send data if all readings are valid
  if (newData && !isnan(h) && !isnan(t) && gps.location.lat() != 0.0 && gps.location.lng() != 0.0) {
    // Toggle blue LED when sending a message
    digitalWrite(BLUE_LED, HIGH);
    delay(100); // Briefly turn on blue LED for visual feedback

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
    digitalWrite(BLUE_LED, LOW); // Turn off blue LED after message is sent
  }

  delay(5000);
}
