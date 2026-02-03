#include <Arduino.h>
#include <Wire.h>


#define I2C_SDA 19
#define I2C_SCL 21

void scanI2C() 
{
  Serial.println("\n--- I2C Scan start ---");
  int found = 0;

  for (uint8_t addr = 0x03; addr <= 0x77; addr++) {
    Wire.beginTransmission(addr);
    uint8_t err = Wire.endTransmission();

    if (err == 0) {
      Serial.print("Found device at 0x");
      if (addr < 16) Serial.print("0");
      Serial.println(addr, HEX);
      found++;
    } else if (err == 4) {
      Serial.print("Unknown error at 0x");
      if (addr < 16) Serial.print("0");
      Serial.println(addr, HEX);
    }
    delay(2);
  }

  if (found == 0) Serial.println("No I2C devices found.");
  else {
    Serial.print("Total devices: ");
    Serial.println(found);
  }
  Serial.println("--- I2C Scan end ---\n");
}

void setup() 
{
  Serial.begin(115200);
  delay(500);

  Serial.println("ESP32 I2C Scanner");
  Wire.begin(I2C_SDA, I2C_SCL);     // ESP32 cho phép chỉ định chân
  Wire.setClock(100000);           // 100kHz (ổn định, dễ scan)

  scanI2C();
}

void loop() 
{
  // Nếu muốn scan lặp lại mỗi 3 giây:
  delay(3000);
  scanI2C();
}
