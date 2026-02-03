/*
OLED_SSD1306_OK
I/O Board
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include <Fonts/FreeMonoBold12pt7b.h> // thêm font

#define SDA_PIN 19  // Chân SDA mới
#define SCL_PIN 21  // Chân SCL mới

// Kích thước OLED (128x64 pixel)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// Tạo đối tượng OLED dùng I2C (địa chỉ mặc định 0x3C)
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);
  // Khởi động màn hình OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("Không tìm thấy màn hình OLED!");
    while (true);  // Dừng lại nếu không kết nối được
  }

  // Xóa màn hình và hiển thị "Hello"
  //display.setFont(&FreeMonoBold12pt7b); // chọn font
  display.clearDisplay();
  display.setTextSize(3);             // Cỡ chữ
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 5);           // Vị trí (x, y)
  display.println("Hung-12");

  display.setCursor(10, 45);           // Vị trí (x, y)
  display.println(" -1234");
  display.display();                  // Cập nhật màn hình
}

void loop() {
  // Không cần gì thêm nếu chỉ hiển thị "Hello"
}
