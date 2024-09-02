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
#define RED_LED_DHT 13 // Red LED for DHT11 errors
#define RED_LED_GPS 12  // Red LED for GPS errors
#define BLUE_LED 26     // Blue LED for successful transmission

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

  // Setup LED pins
  pinMode(RED_LED_DHT, OUTPUT);
  pinMode(RED_LED_GPS, OUTPUT);
  pinMode(BLUE_LED, OUTPUT);
  
  // Initialize LEDs (OFF state initially)
  digitalWrite(RED_LED_DHT, LOW);
  digitalWrite(RED_LED_GPS, LOW);
  digitalWrite(BLUE_LED, LOW);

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
  boolean dhtError = isnan(h) || isnan(t);  // Check if DHT read failed

  boolean gpsError = false;
  boolean newData = false;
  unsigned long start = millis();
  
  while (millis() - start < 1000) {
    if (neogps.available()) {
      if (gps.encode(neogps.read())) {
        newData = true;
        gpsError = gps.location.isValid() ? false : true; // Check if GPS data is valid
      }
    }
  }

  // Handle DHT errors
  if (dhtError) {
    digitalWrite(RED_LED_DHT, HIGH); // Turn on the red LED if there is a DHT error
  } else {
    digitalWrite(RED_LED_DHT, LOW);  // Turn off the red LED if the DHT error is resolved
  }

  // Handle GPS errors
  if (gpsError || (gps.location.lat() == 0 && gps.location.lng() == 0)) {
    digitalWrite(RED_LED_GPS, HIGH); // Turn on the red LED if there is a GPS error
  } else {
    digitalWrite(RED_LED_GPS, LOW);  // Turn off the red LED if the GPS error is resolved
  }

  // If DHT or GPS errors occur, still send default values (0 for errors)
  if (dhtError || gpsError) {
    t = dhtError ? 0 : t;
    h = dhtError ? 0 : h;
    if (gpsError) {
      Serial.print("Sending packet #");
      Serial.print(packetCounter);
      Serial.print(", Temperature: ");
      Serial.print(t);
      Serial.print(", Humidity: ");
      Serial.print(h);
      Serial.print(", Latitude: 0.000000, Longitude: 0.000000");
      Serial.println();
      LoRa.beginPacket();
      LoRa.print(packetCounter);
      LoRa.print(",");
      LoRa.print(t);
      LoRa.print(",");
      LoRa.print(h);
      LoRa.print(",0.000000,0.000000");
      LoRa.endPacket();
    }
  } else if (newData) {
    // Normal operation, send the correct data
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
  }

  // Blue LED indicates a successful transmission
  digitalWrite(BLUE_LED, HIGH);
  delay(200);
  digitalWrite(BLUE_LED, LOW);

  packetCounter++; // Increment packet counter

  delay(5000);
}
