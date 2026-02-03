#include <Arduino.h>

#include <Adafruit_NeoPixel.h>
#define PIN_WS2812B 13
#define NUM_PIXELS 1

Adafruit_NeoPixel WS2812B(NUM_PIXELS,PIN_WS2812B,NEO_GRB+ NEO_KHZ800);

void setup()
{
  WS2812B.begin();
}

void loop()
{

  //---------------------- sang 1 màu-----------------------
  WS2812B.fill(WS2812B.Color(0,255,0));
  WS2812B.show();
  delay(1000);
  WS2812B.clear();

   WS2812B.fill(WS2812B.Color(255,0,0));
  WS2812B.show(); delay(1000);WS2812B.clear();

   WS2812B.fill(WS2812B.Color(0,0,255));
  WS2812B.show(); delay(1000);WS2812B.clear();

//------------------------blink 1 led bất kỳ------------------
  WS2812B.setPixelColor(0, WS2812B.Color(255, 255, 255)); // Bật LED đầu tiên với màu trắng
  WS2812B.show();
  delay(1000); // Dừng 500ms
  WS2812B.setPixelColor(0, WS2812B.Color(0, 0, 0)); // Tắt LED đầu tiên
  WS2812B.show();
  delay(1000); // Dừng 500ms
//------------------------------------------------
   WS2812B.setPixelColor(7, WS2812B.Color(255, 255, 255)); // Bật LED đầu tiên với màu trắng
  WS2812B.show();
  delay(1000); // Dừng 500ms
  WS2812B.setPixelColor(7, WS2812B.Color(0, 0, 0)); // Tắt LED đầu tiên
  WS2812B.show();
  delay(1000); // Dừng 500ms
 //--------------------------Sáng dồn --------------------------
  for (int pixel  = 0; pixel < NUM_PIXELS; pixel ++)
   { 
    WS2812B.setPixelColor(pixel,WS2812B.Color(0,255,0));
    WS2812B.show();

    delay(200);
   }

   WS2812B.clear();
   WS2812B.show();

  {

  for (int pixel  = 0; pixel < NUM_PIXELS; pixel ++)
   { 
    WS2812B.setPixelColor(pixel,WS2812B.Color(255,0,0));
    WS2812B.show();

    delay(200);
   }

   WS2812B.clear();
   WS2812B.show();

  }

  for (int pixel  = 0; pixel < NUM_PIXELS; pixel ++)
   { 
    WS2812B.setPixelColor(pixel,WS2812B.Color(0,0,255));
    WS2812B.show();

    delay(200);
   }
  }
  
