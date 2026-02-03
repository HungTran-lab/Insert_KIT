#include <Wire.h>
#include <Adafruit_ADS1X15.h>

Adafruit_ADS1115 ads;  // ADS1115

// Nếu bạn dùng chân I2C khác mặc định của ESP32 thì set ở đây:
constexpr int SDA_PIN = 19;   //19
constexpr int SCL_PIN = 21;   //21

void setup() {
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);

  // 0x48 là mặc định của ADS1115 (ADDR nối GND)
  if (!ads.begin(0x48, &Wire)) {
    Serial.println("Khong tim thay ADS1115 tai 0x48!");
    while (1) delay(10);
  }

  // Chọn gain theo dải điện áp bạn đo:
  // GAIN_TWOTHIRDS: +/-6.144V
  // GAIN_ONE:       +/-4.096V
  // GAIN_TWO:       +/-2.048V
  // GAIN_FOUR:      +/-1.024V
  // GAIN_EIGHT:     +/-0.512V
  // GAIN_SIXTEEN:   +/-0.256V
  ads.setGain(GAIN_TWOTHIRDS);  // ví dụ: +/-4.096V

  Serial.println("ADS1115 OK.");
}

void loop() {
  // Đọc raw ADC (16-bit signed, thực tế ADS1115 dùng 15 bit + sign)
  int16_t raw0 = ads.readADC_SingleEnded(0); // A0
  int16_t raw1 = ads.readADC_SingleEnded(1); // A1
  int16_t raw2 = ads.readADC_SingleEnded(2); // A2

  // Đổi ra mV (theo gain đã set)
  // Hàm computeVolts trả về V, nhân 1000 ra mV
  float v0 = ads.computeVolts(raw0);
  float v1 = ads.computeVolts(raw1);
  float v2 = ads.computeVolts(raw2);

  Serial.printf("A0: raw=%d, V=%.4f | A1: raw=%d, V=%.4f | A2: raw=%d, V=%.4f\n",
                raw0, v0, raw1, v1, raw2, v2);

  delay(200);
}
