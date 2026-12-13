#include <Wire.h>
#include <SPI.h>
#include <LoRa.h>
#include <WiFi.h>
#include <HTTPClient.h>

// LoRa and WiFi configurations
#define ss 5
#define rst 14
#define dio0 4

// LED Pins
#define redLed1 25  // LED for ThingsBoard connection issues
#define redLed2 33  // LED for LoRa connection issues (blinking)
#define greenLed 26 // LED for successful message receipt

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* serverName = "http://thingsboard.cloud/api/v1/your_token/telemetry";

String temp = "";
String hum = "";
String lat = "";
String lng = "";

unsigned long lastPacketTime = 0;
const unsigned long packetTimeout = 30000; // 30 seconds

int receivedPackets = 0; // To track the number of received packets

void setup() {
  // Setup LED pins
  pinMode(redLed1, OUTPUT);
  pinMode(redLed2, OUTPUT);
  pinMode(greenLed, OUTPUT);

  // Turn off LEDs initially
  digitalWrite(redLed1, LOW);
  digitalWrite(redLed2, LOW);
  digitalWrite(greenLed, LOW);

  Serial.begin(115200);
  while (!Serial);
  Serial.println("LoRa Receiver");

  // Setup LoRa transceiver module
  LoRa.setPins(ss, rst, dio0);

  while (!LoRa.begin(433E6)) {
    Serial.println(".");
    delay(500);
  }

  // Apply optimized LoRa settings for maximum range and signal quality
  LoRa.setSpreadingFactor(12);        // SF12 for maximum range
  LoRa.setSignalBandwidth(62.5E3);    // Narrower bandwidth for better sensitivity
  LoRa.setCodingRate4(8);             // Stronger error correction (4/8)
  LoRa.setTxPower(20);                // Maximum transmission power
  LoRa.setSyncWord(0xF3);             // Custom sync word to avoid interference

  Serial.println("LoRa Initializing OK!");
}

void loop() {
  // Listening for LoRa packets continuously
  if (LoRa.parsePacket()) {
    // Read the received LoRa packet
    String LoRaData = LoRa.readString();
    Serial.print("Received packet: ");
    Serial.println(LoRaData);

    int rssi = LoRa.packetRssi();
    int snr = LoRa.packetSnr();

    Serial.print("RSSI: ");
    Serial.println(rssi);
    Serial.print("SNR: ");
    Serial.println(snr);

    // Store the data based on the order of packets (assumes sender sends in fixed order)
    if (receivedPackets == 0) {
      temp = LoRaData;
    } else if (receivedPackets == 1) {
      hum = LoRaData;
    } else if (receivedPackets == 2) {
      lat = LoRaData;
    } else if (receivedPackets == 3) {
      lng = LoRaData;
    }

    receivedPackets++;

    // If all data packets are received, proceed to send them to ThingsBoard
    if (receivedPackets == 4) {
      receivedPackets = 0; // Reset for next cycle

      // Disable LoRa and enable Wi-Fi
      LoRa.end();
      connectToWiFi();

      // Send data to ThingsBoard
      sendDataToThingsBoard(temp, hum, lat, lng);

      // Disable Wi-Fi and re-enable LoRa for the next cycle
      disconnectWiFi();
      LoRa.begin(433E6);
    }

    // Turn on the green LED for a successful packet receipt
    digitalWrite(greenLed, HIGH);
    delay(100); // Briefly keep the LED on
    digitalWrite(greenLed, LOW);

    lastPacketTime = millis();  // Update the last packet time
  }

  // Check for LoRa timeout
  if (millis() - lastPacketTime > packetTimeout) {
    // Blink the red LED to indicate LoRa connection issue
    digitalWrite(redLed2, HIGH);
    delay(500);
    digitalWrite(redLed2, LOW);
    delay(500);
  }
}

void connectToWiFi() {
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("WiFi connected");
}

void disconnectWiFi() {
  WiFi.disconnect();
  WiFi.mode(WIFI_OFF);
  Serial.println("WiFi disconnected");
}

void sendDataToThingsBoard(String temperature, String humidity, String latitude, String longitude) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;

    http.begin(serverName);
    http.addHeader("Content-Type", "application/json");

    String httpRequestData = "{\"temperature\":" + temperature + ",\"humidity\":" + humidity + ",\"latitude\":" + latitude + ",\"longitude\":" + longitude + "}";
    int httpResponseCode = http.POST(httpRequestData);

    if (httpResponseCode > 0) {
      String response = http.getString();
      Serial.println(httpResponseCode);
      Serial.println(response);

      // Turn off the red LED since the connection is successful
      digitalWrite(redLed1, LOW);
    } else {
      // Turn on the red LED to indicate a ThingsBoard connection issue
      Serial.print("Error on sending POST: ");
      Serial.println(httpResponseCode);
      digitalWrite(redLed1, HIGH);
    }

    http.end();
  } else {
    Serial.println("WiFi Disconnected");
    digitalWrite(redLed1, HIGH);  // Turn on the red LED to indicate a WiFi issue
  }
}
