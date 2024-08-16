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
#define LED_RED_DHT 13
#define LED_RED_GPS 12
#define LED_RED_LORA 27
#define LED_GREEN 26

DHT dht(DHTPIN, DHTTYPE);
TinyGPSPlus gps;

void setup() {
  Serial.begin(115200);
  while (!Serial);
  Serial.println("LoRa Sender");

  // Initialize LEDs
  pinMode(LED_RED_DHT, OUTPUT);
  pinMode(LED_RED_GPS, OUTPUT);
  pinMode(LED_RED_LORA, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);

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
  Serial.println("LoRa Initializing OK!");
}

void loop() {
  // Read temperature and humidity data
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  // Check DHT11 status
  if (isnan(h) || isnan(t)) {
    digitalWrite(LED_RED_DHT, HIGH);  // Turn on DHT error LED
  } else {
    digitalWrite(LED_RED_DHT, LOW);  // Turn off DHT error LED if no issue
  }

  boolean newData = false;
  unsigned long start = millis();
  
  while (millis() - start < 1000) {
    if (neogps.available()) {
      if (gps.encode(neogps.read())) {
        newData = true;
      }
    }
  }

  // Check GPS status
  if (!newData || gps.location.lat() == 0.0 || gps.location.lng() == 0.0) {
    digitalWrite(LED_RED_GPS, HIGH);  // Turn on GPS error LED
  } else {
    digitalWrite(LED_RED_GPS, LOW);  // Turn off GPS error LED if no issue
  }

  if (newData && !isnan(h) && !isnan(t)) {
    Serial.print("Sending packet: ");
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
    LoRa.print(t);
    LoRa.print(",");
    LoRa.print(h);
    LoRa.print(",");
    LoRa.print(gps.location.lat(), 6);
    LoRa.print(",");
    LoRa.print(gps.location.lng(), 6);
    
    if (LoRa.endPacket()) {
      digitalWrite(LED_GREEN, HIGH);   // Turn on Green LED for successful send
      delay(200);                      // Briefly keep the LED on
      digitalWrite(LED_GREEN, LOW);    // Turn off Green LED
    } else {
      digitalWrite(LED_RED_LORA, HIGH); // Turn on LoRa error LED if sending fails
    }
  } else {
    Serial.println("Failed to read from sensors!");
  }

  delay(5000);
}