// tested and OK

#include <HardwareSerial.h>

HardwareSerial RS485(2);

// UART2 pins bạn yêu cầu
static const int RS485_TX = 25;
static const int RS485_RX = 26;

// Baud RS485 (chọn giống thiết bị nhận/USB-RS485)
static const uint32_t BAUD_RS485 = 9600;

// Chu kỳ gửi (ms)
static const uint32_t SEND_INTERVAL_MS = 200;

void setup() {
  Serial.begin(115200);
  delay(200);

  // Khởi tạo UART2 với RX=26, TX=25
  RS485.begin(BAUD_RS485, SERIAL_8N1, RS485_RX, RS485_TX);

  Serial.println("=== RS485 TEST (ESP32) ===");
  Serial.println("Send VAL=0..100 via TX25/RX26");
}

void loop() {
  static int value = 0;
  static uint32_t lastSend = 0;

  // Gửi 0..100 định kỳ
  if (millis() - lastSend >= SEND_INTERVAL_MS) {
    lastSend = millis();

    RS485.print("VAL=");
    RS485.println(value);

    // Debug trên Serial Monitor
    Serial.print("Sent: VAL=");
    Serial.println(value);

    value++;
    if (value > 100) value = 0;
  }

  // Nếu bạn muốn xem dữ liệu nhận về từ RS485 (nếu có thiết bị phản hồi)
  while (RS485.available()) {
    Serial.write(RS485.read());
  }
}
