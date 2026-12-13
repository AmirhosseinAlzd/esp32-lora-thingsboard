#include <Wire.h>
#include <SPI.h>
#include <LoRa.h>
#include <WiFi.h>
#include <HTTPClient.h>

#define ss 5
#define rst 14
#define dio0 4

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* serverName = "http://thingsboard.cloud/api/v1/YOUR_DEVICE_TOKEN/telemetry";

String packetNum;
String temp;
String hum;
String lat;
String lng;

void setup() {
  pinMode(26, OUTPUT);
  delay(100);
  digitalWrite(26, HIGH);
  delay(100);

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
  // Apply recommended settings
  LoRa.setSpreadingFactor(10);        
  LoRa.setSignalBandwidth(125E3);    // Narrower bandwidth for better sensitivity
  LoRa.setCodingRate4(8);             // Stronger error correction (4/8)
  LoRa.setTxPower(20);                // Maximum transmission power (20 dBm)
  LoRa.setSyncWord(0x12);             // Custom sync word to avoid interference
  Serial.println("LoRa Initializing OK!");
}

void loop() {
  digitalWrite(26, HIGH);
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String LoRaData = LoRa.readString();
    Serial.print("Received packet: ");
    Serial.println(LoRaData);

    int firstComma = LoRaData.indexOf(',');
    int secondComma = LoRaData.indexOf(',', firstComma + 1);
    int thirdComma = LoRaData.indexOf(',', secondComma + 1);
    int fourthComma = LoRaData.indexOf(',', thirdComma + 1);

    packetNum = LoRaData.substring(0, firstComma); // Extract packet number
    temp = LoRaData.substring(firstComma + 1, secondComma);
    hum = LoRaData.substring(secondComma + 1, thirdComma);
    lat = LoRaData.substring(thirdComma + 1, fourthComma);
    lng = LoRaData.substring(fourthComma + 1);

    int rssi = LoRa.packetRssi();
    Serial.print("Packet #: ");
    Serial.println(packetNum);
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
  }

  delay(500); // Send data every 5 seconds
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
    } else {
      Serial.print("Error on sending POST: ");
      Serial.println(httpResponseCode);
    }

    http.end();
  } else {
    Serial.println("WiFi Disconnected");
  }
}
