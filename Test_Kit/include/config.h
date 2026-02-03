#pragma once

#include <Arduino.h>

// ================== CẤU HÌNH PCF8575 ==================

// Số lượng FET 
#define NUM_FETS      8

// PCF8575

// P0..P7  -> FET1..FET8
#define FET1_PCF_PIN      0
#define FET2_PCF_PIN      1
#define FET3_PCF_PIN      2
#define FET4_PCF_PIN      3
#define FET5_PCF_PIN      4
#define FET6_PCF_PIN      5
#define FET7_PCF_PIN      6
#define FET8_PCF_PIN      7


// Mức tác động (active level)
// FET (MOSFET) thường active ở mức LOW (tùy board, bạn có thể đảo lại)
#define FET_ACTIVE_LEVEL      LOW     // LOW = FET ON
#define FET_INACTIVE_LEVEL    HIGH    // HIGH = FET OFF

// Sensor qua opto/PCF thường active-low (0 = có tín hiệu)
#define SENSOR_ACTIVE_LEVEL   LOW
#define SENSOR_INACTIVE_LEVEL HIGH
