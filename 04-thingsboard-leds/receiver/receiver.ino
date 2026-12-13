#include <Wire.h>
#include <SPI.h>
#include <LoRa.h>
#include <WiFi.h>
#include <HTTPClient.h>

#define ss 5
#define rst 14
#define dio0 4

// LED Pins
#define redLed1 25  // LED for ThingsBoard connection issues
#define redLed2 33  // LED for LoRa connection issues (blinking)
#define greenLed 26 // LED for successful message receipt

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* serverName = "http://thingsboard.cloud/api/v1/YOUR_DEVICE_TOKEN/telemetry";

String temp;
String hum;
String lat;
String lng;

unsigned long lastPacketTime = 0;
const unsigned long packetTimeout = 30000; // 30 seconds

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

  // Connect to Wi-Fi
  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("WiFi connected");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());

  // Setup LoRa transceiver module
  LoRa.setPins(ss, rst, dio0);

  while (!LoRa.begin(433E6)) {
    Serial.println(".");
    delay(500);
  }

  LoRa.setSyncWord(0xF3);
  Serial.println("LoRa Initializing OK!");
}

void loop() {
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    // Reset the LoRa connection warning LED
    digitalWrite(redLed2, LOW);

    // Turn on the green LED to indicate a received packet
    digitalWrite(greenLed, HIGH);

    String LoRaData = LoRa.readString();
    Serial.print("Received packet: ");
    Serial.println(LoRaData);

    int firstComma = LoRaData.indexOf(',');
    int secondComma = LoRaData.indexOf(',', firstComma + 1);
    int thirdComma = LoRaData.indexOf(',', secondComma + 1);

    temp = LoRaData.substring(0, firstComma);
    hum = LoRaData.substring(firstComma + 1, secondComma);
    lat = LoRaData.substring(secondComma + 1, thirdComma);
    lng = LoRaData.substring(thirdComma + 1);

    int rssi = LoRa.packetRssi();
    Serial.print("Temp: ");
    Serial.println(temp);
    Serial.print("Hum: ");
    Serial.println(hum);
    Serial.print("Lat: ");
    Serial.println(lat);
    Serial.print("Lng: ");
    Serial.println(lng);
    Serial.print("RSSI: ");
    Serial.println(rssi);

    sendDataToThingsBoard(temp, hum, lat, lng);

    // Turn off the green LED after sending the packet
    delay(100);  // Small delay to make the LED visible
    digitalWrite(greenLed, LOW);

    lastPacketTime = millis();  // Update the last packet time
  } else {
    // Check for LoRa timeout
    if (millis() - lastPacketTime > packetTimeout) {
      // Blink the red LED to indicate LoRa connection issue
      digitalWrite(redLed2, HIGH);
      delay(500);
      digitalWrite(redLed2, LOW);
      delay(500);
    }
  }

  delay(500); // Main loop delay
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