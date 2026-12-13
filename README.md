# ESP32 LoRa Telemetry to ThingsBoard

![ESP32](https://img.shields.io/badge/ESP32-Arduino-E7352C?logo=espressif&logoColor=white)
![LoRa](https://img.shields.io/badge/LoRa-SX1278%20433MHz-1d5fe0)
![ThingsBoard](https://img.shields.io/badge/ThingsBoard-HTTP-305680)
![License](https://img.shields.io/badge/license-All%20rights%20reserved-red)

A long-range data link built step by step. A sender node reads temperature/humidity (DHT11) and position (GPS NEO-6M) and sends them over LoRa. A receiver node gets the packets and posts them over Wi-Fi to a ThingsBoard dashboard.

This was later delivered as an industry project for Ferdowsi University of Mashhad (folder `09-field-version`).

## Steps

| Folder | What it adds |
|---|---|
| `01-basic-link` | Simple LoRa sender and receiver, RSSI and SNR |
| `02-dht11-over-lora` | Send DHT11 temperature and humidity |
| `03-gps-deep-sleep-http` | GPS (TinyGPS++), deep sleep on the sender, JSON over HTTP |
| `04-thingsboard-leds` | ThingsBoard telemetry, status LEDs |
| `05-thingsboard-sf-tuning` | Spreading-factor tuning for range |
| `06-thingsboard-rssi` | Link quality (RSSI) sent to the dashboard |
| `07-sender-status-leds` | Sender with LED status for field use |
| `08-full-system` | Complete sender and receiver |
| `09-field-version` | Version delivered in the field |

## Hardware

- 2 × ESP32 DevKit
- 2 × Ra-02 LoRa module (SX1278, 433 MHz)
- DHT11 sensor, GPS NEO-6M
- Libraries: `LoRa` (Sandeep Mistry), `DHT sensor library`, `TinyGPSPlus`

## Setup

In the receiver sketch, set your own Wi-Fi and ThingsBoard device token:

```cpp
const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
// http://thingsboard.cloud/api/v1/YOUR_DEVICE_TOKEN/telemetry
```

## License

**All rights reserved.** See [LICENSE](LICENSE). For permission: info@partiot.ir

Amirhossein Alizadeh · [amirhosseinalzd.github.io](https://amirhosseinalzd.github.io)
