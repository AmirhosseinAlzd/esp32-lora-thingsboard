#include <LoRa.h>
#include <SPI.h>

#define ss   5
#define rst  21
#define dio0 22

int counter = 0;

void setup()
{
  Serial.begin(115200);

  Serial.println("LoRa Sender ");

  SPI.begin(18, 19, 23, ss);

  LoRa.setPins(ss, rst, dio0);

  while (!LoRa.begin(433E6))
  {
    Serial.println("در حال اتصال به ماژول لورا...");
    delay(500);
  }

  LoRa.setSpreadingFactor(9);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setSyncWord(0x34);

  Serial.println("LoRa Sender آماده ارسال است.");
}

void loop()
{
  String message = "Hello #" + String(counter);

  Serial.print("در حال ارسال: ");
  Serial.println(message);

  LoRa.beginPacket();
  LoRa.print(message);
  LoRa.endPacket();

  counter++;

  delay(2000);
}