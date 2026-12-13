#include <Wire.h>
#include <SPI.h>
#include <LoRa.h>
#include <WiFi.h>
#include <HTTPClient.h>

// LoRa pins
#define ss 5
#define rst 14
#define dio0 4

// Wi-Fi credentials
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* serverName = "http://thingsboard.cloud/api/v1/YOUR_DEVICE_TOKEN/telemetry";

// LED pins
#define RED_LED 26
#define BLUE_LED 25

String packetNum;
String temp;
String hum;
String lat;
String lng;

void setup() {
  // Setup LED pins
  pinMode(RED_LED, OUTPUT);
  pinMode(BLUE_LED, OUTPUT);
  
  // Initialize LEDs to be off
  digitalWrite(RED_LED, LOW);
  digitalWrite(BLUE_LED, LOW);

  // Serial for debugging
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

  // Apply recommended settings
  LoRa.setSpreadingFactor(10);        
  LoRa.setSignalBandwidth(125E3);    // Narrower bandwidth for better sensitivity
  LoRa.setCodingRate4(8);             // Stronger error correction (4/8)
  LoRa.setTxPower(20);                // Maximum transmission power (20 dBm)
  LoRa.setSyncWord(0x12);             // Custom sync word to avoid interference
  Serial.println("LoRa Initializing OK!");
}

void loop() {
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    // Blue LED turns on when a message is received
    digitalWrite(BLUE_LED, HIGH);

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
    float snr = LoRa.packetSnr();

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
    Serial.print("Snr: ");
    Serial.println(snr);


    // Send data to ThingsBoard
    sendDataToThingsBoard(temp, hum, lat, lng);

    // Turn off the blue LED after receiving the message
    digitalWrite(BLUE_LED, LOW);
  }

  delay(500); // Loop delay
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
      
      // Turn off the red LED if the POST request was successful
      digitalWrite(RED_LED, LOW);
    } else {
      // Turn on the red LED if there's an error in sending the POST request
      Serial.print("Error on sending POST: ");
      Serial.println(httpResponseCode);
      digitalWrite(RED_LED, HIGH);
    }

    http.end();
  } else {
    // Turn on the red LED if Wi-Fi is disconnected
    Serial.println("WiFi Disconnected");
    digitalWrite(RED_LED, HIGH);
  }
}
