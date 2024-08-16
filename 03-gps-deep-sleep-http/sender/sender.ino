#include <SPI.h>
#include <LoRa.h>
#include <DHT.h>
#include <TinyGPS++.h>
#include <esp_sleep.h>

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

// Time intervals (in milliseconds)
#define DATA_COLLECTION_INTERVAL 60000   // 1 minute for data collection
#define DATA_TRANSMISSION_INTERVAL 60000 // 1 minute for data transmission
#define REST_INTERVAL 120000             // 2 minutes of sleep

unsigned long previousMillis = 0;
int currentPhase = 0;

// Variables to hold sensor data
float temperature = 0.0;
float humidity = 0.0;
double latitude = 0.0;
double longitude = 0.0;

bool gpsError = false; // Track GPS error
bool dhtError = false; // Track DHT error

void setup() {
  Serial.begin(115200);
  while (!Serial);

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

  // Apply optimized LoRa settings
  LoRa.setSpreadingFactor(12);        // SF12 for maximum range
  LoRa.setSignalBandwidth(62.5E3);    // Narrower bandwidth for better sensitivity
  LoRa.setCodingRate4(8);             // Stronger error correction (4/8)
  LoRa.setTxPower(20);                // Maximum transmission power (20 dBm)
  LoRa.setSyncWord(0xF3);             // Custom sync word to avoid interference

  Serial.println("LoRa Initializing OK!");
}

void loop() {
  unsigned long currentMillis = millis();

  if (currentPhase == 0 && currentMillis - previousMillis >= DATA_COLLECTION_INTERVAL) {
    collectSensorData();
    currentPhase = 1;
    previousMillis = currentMillis;
  } 
  else if (currentPhase == 1 && currentMillis - previousMillis >= DATA_TRANSMISSION_INTERVAL) {
    sendLoRaData();
    currentPhase = 2;
    previousMillis = currentMillis;
  } 
  else if (currentPhase == 2 && currentMillis - previousMillis >= REST_INTERVAL) {
    enterDeepSleep();
    currentPhase = 0;
    previousMillis = millis();
  }
}

void collectSensorData() {
  // Read temperature and humidity data
  temperature = dht.readTemperature();
  humidity = dht.readHumidity();

  // Check DHT11 status
  if (isnan(humidity) || isnan(temperature)) {
    digitalWrite(LED_RED_DHT, HIGH);  // Turn on DHT error LED
    dhtError = true;
  } else {
    digitalWrite(LED_RED_DHT, LOW);  // Turn off DHT error LED if no issue
    dhtError = false;
  }

  // Read GPS data
  boolean newData = false;
  unsigned long start = millis();
  while (millis() - start < 1000) { // Collect GPS data for 1 second
    if (neogps.available()) {
      if (gps.encode(neogps.read())) {
        newData = true;
      }
    }
  }

  // Check GPS status
  if (!newData || gps.location.lat() == 0.0 || gps.location.lng() == 0.0) {
    digitalWrite(LED_RED_GPS, HIGH);  // Turn on GPS error LED
    gpsError = true;
  } else {
    latitude = gps.location.lat();
    longitude = gps.location.lng();
    digitalWrite(LED_RED_GPS, LOW);  // Turn off GPS error LED if no issue
    gpsError = false;
  }
}

void sendLoRaData() {
  if ((!isnan(temperature) && !isnan(humidity)) && !gpsError) {
    // Send temperature
    Serial.println("Sending Temperature Data...");
    sendLoRaPacket(String(temperature));
    delay(10000); // Wait 10 seconds between transmissions

    // Send humidity
    Serial.println("Sending Humidity Data...");
    sendLoRaPacket(String(humidity));
    delay(10000); // Wait 10 seconds between transmissions

    // Send latitude
    Serial.println("Sending Latitude Data...");
    sendLoRaPacket(String(latitude, 6));
    delay(10000); // Wait 10 seconds between transmissions

    // Send longitude
    Serial.println("Sending Longitude Data...");
    sendLoRaPacket(String(longitude, 6));
    delay(10000); // Wait 10 seconds between transmissions

    digitalWrite(LED_GREEN, HIGH);   // Turn on Green LED for successful send
    delay(200);                      // Briefly keep the LED on
    digitalWrite(LED_GREEN, LOW);    // Turn off Green LED
  } else {
    Serial.println("Failed to read from sensors or GPS!");
    digitalWrite(LED_RED_LORA, HIGH); // Turn on LoRa error LED if sending fails
  }
}

void sendLoRaPacket(String data) {
  LoRa.beginPacket();
  LoRa.print(data);
  LoRa.endPacket();
}

void enterDeepSleep() {
  Serial.println("Entering Deep Sleep...");
  esp_sleep_enable_timer_wakeup(REST_INTERVAL * 1000); // Set deep sleep duration
  esp_deep_sleep_start();
}
