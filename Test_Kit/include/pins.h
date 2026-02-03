#pragma once

// ================= I2C BUS =================
#define I2C_SDA_PIN            19
#define I2C_SCL_PIN            21

// I2C device addresses
#define I2C_OUT_PCF8574       0x22 // Output By PCF8574
#define I2C_IN_PCF8574        0x24 // Input By PCF8574
#define I2C_ADDR_SSD1306      0x3C
#define I2C_ADS       		    0x48

// ================= ADS1115 channels =================
#define ADC_CH_A1          34   // DC 0–5V
#define ADC_CH_A2          35   // DC 0–5V
#define ADC_CH_A3          32   // DC 0–5V
#define ADC_CH_A4          39   // DC 4–20mA    DELETED


// =================== WS2812B=========================
#define PIN_WS2812B 13
#define NUM_PIXELS  1

// =================== FET=========================
#define PIN_FET 33

// =================== BUZZER=========================
#define PIN_BUZ 18

// ================= INPUT direct =================
#define PIN_IN1 15
#define PIN_IN2 14
#define PIN_IN3 27

#define PIN_IN4 5
#define PIN_IN5 17
#define PIN_IN6 16
#define PIN_IN7 4
#define PIN_IN8 36
// ================= Protocol / Logic levels =================
// NOTE:
// - FET on your hardware is active-low ("bật FET = mức 0").
// - Buzzer is usually active-high; adjust if needed.
#ifndef FET_ACTIVE_LEVEL
  #define FET_ACTIVE_LEVEL 1
#endif
#ifndef FET_INACTIVE_LEVEL
  #define FET_INACTIVE_LEVEL 0
#endif
#ifndef BUZ_ACTIVE_LEVEL
  #define BUZ_ACTIVE_LEVEL 1
#endif
#ifndef BUZ_INACTIVE_LEVEL
  #define BUZ_INACTIVE_LEVEL 0
#endif

// Board identity for the APP
#ifndef KIT_NAME
  #define KIT_NAME "KIT"
#endif
#ifndef FW_VER_STR
  #define FW_VER_STR "1.0"
#endif
