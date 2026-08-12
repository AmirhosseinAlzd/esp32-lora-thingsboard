/*
  LoRa Receiver - تست ماژول RA-02
  --------------------------------
  اتصالات (ESP32  <->  RA-02):
    3.3V  -> 3.3V   (هرگز به 5V وصل نشود، ماژول می‌سوزد)
    GND   -> GND
    SCK   -> GPIO 18
    MISO  -> GPIO 19
    MOSI  -> GPIO 23
    NSS   -> GPIO 5
    RST   -> GPIO 21
    DIO0  -> GPIO 22

  نکته: پارامترهای رادیویی (فرکانس، Spreading Factor،
  Bandwidth، Sync Word) باید دقیقاً با فرستنده یکی باشند.
*/

#include <LoRa.h>
#include <SPI.h>

#define ss   5   // NSS / CS
#define rst  21  // RESET
#define dio0 22  // DIO0 (IRQ)

void setup()
{
  Serial.begin(115200);
  while (!Serial);

  Serial.println("LoRa Receiver - در حال راه‌اندازی");

  LoRa.setPins(ss, rst, dio0);

  while (!LoRa.begin(433E6))
  {
    Serial.println("در حال اتصال به ماژول لورا...");
    delay(500);
  }

  LoRa.setSpreadingFactor(9);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setSyncWord(0x34);

  Serial.println("LoRa Receiver آماده دریافت است.");
}

void loop()
{
  int packetSize = LoRa.parsePacket();

  if (packetSize)
  {
    String received = "";
    while (LoRa.available())
    {
      received += (char)LoRa.read();
    }

    Serial.print("پیام دریافتی: ");
    Serial.println(received);

    Serial.print("قدرت سیگنال RSSI: ");
    Serial.print(LoRa.packetRssi());
    Serial.println(" dBm");

    Serial.print("کیفیت سیگنال SNR: ");
    Serial.print(LoRa.packetSnr());
    Serial.println(" dB");

    Serial.println("--------------------------------");
  }
}
