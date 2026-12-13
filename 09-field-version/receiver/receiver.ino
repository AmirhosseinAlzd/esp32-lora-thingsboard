#include <WiFi.h>
#include <WebServer.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

const int LED_PIN = 2; // LED داخلی ESP32
WebServer server(80);

void sendStatus() {
  String state = digitalRead(LED_PIN) == HIGH ? "on" : "off";
  String json = "{\"led\":\"" + state + "\"}";
  server.send(200, "application/json", json);
}

void handleOn() {
  digitalWrite(LED_PIN, HIGH);
  sendStatus();
}

void handleOff() {
  digitalWrite(LED_PIN, LOW);
  sendStatus();
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nConnected!");
  Serial.println(WiFi.localIP());

  server.on("/led/on", handleOn);
  server.on("/led/off", handleOff);
  server.on("/led/status", [](){ sendStatus(); });

  server.begin();
}

void loop() {
  server.handleClient();
}
