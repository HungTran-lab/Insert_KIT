#include <Arduino.h>
#include <Wire.h>

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_NeoPixel.h>

#include "pins.h"

// =========================================================
// Protocol v1 (for ver9_protocol.py)
//   APP -> ESP32:
//     HELLO
//     INFO
//     GET STATUS
//     GET ADC
//     SUB STATUS ms=200
//     SUB ADC ms=200
//     UNSUB STATUS
//     UNSUB ADC
//     SET OUT ch=1 v=1
//     SET BUZ ms=80
//     SET FET v=1
//     SET WS rgb=255,0,64
//     SET OLED clr=1
//     SET OLED line=0 text=...
//     SET GPIO pin=33 mode=out
//     SET GPIO pin=33 v=1
//     GET GPIO pin=34
//
//   ESP32 -> APP:
//     OK <CMD> key=value...
//     ERR <CMD> code=<n> msg=<text>
//     EV STATUS in=0x00FF out=0x0003 fet=1 rgb=255,0,64 adc=a1,a2,a3,a4
//     EV ADC a0=123 a1=456
//     EV GPIO pin=34 v=0
//
// Backward compatible (best-effort): INFO/READ/ADS/BUZ/RGB/OL1/OL2/Rn ON/OFF
// =========================================================

// ---------------- OLED ----------------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
static Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
static String oledLine0 = String(KIT_NAME) + " READY";
static String oledLine1 = "Wait API.";
static bool oled_ok = false;

static void oledRedraw() {
  if (!oled_ok) return; // not initialized
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(oledLine0);
  display.setCursor(0, 16);
  display.println(oledLine1);
  display.display();
}

static void oledSetLine(uint8_t line, const String& text) {
  if (line == 0) oledLine0 = text;
  else if (line == 1) oledLine1 = text;
  oledRedraw();
}

// ---------------- WS2812 ----------------
static Adafruit_NeoPixel strip(NUM_PIXELS, PIN_WS2812B, NEO_GRB + NEO_KHZ800);
static uint8_t ws_r = 0, ws_g = 0, ws_b = 0;

static void wsSetRGB(uint8_t r, uint8_t g, uint8_t b) {
  ws_r = r; ws_g = g; ws_b = b;
  if (NUM_PIXELS > 0) {
    strip.setPixelColor(0, strip.Color(r, g, b));
    strip.show();
  }
}

// ---------------- PCF8574 (minimal) ----------------
static uint8_t pcfOutState = 0xFF; // active-low: 1=OFF, 0=ON

static bool pcfWrite(uint8_t addr, uint8_t value) {
  Wire.beginTransmission(addr);
  Wire.write(value);
  return (Wire.endTransmission() == 0);
}

static uint8_t pcfRead(uint8_t addr) {
  Wire.requestFrom((int)addr, 1);
  if (Wire.available()) return (uint8_t)Wire.read();
  return 0xFF;
}

static void outWriteCh(uint8_t ch1, bool on) {
  // ch1: 1..8
  if (ch1 < 1 || ch1 > 8) return;
  uint8_t bit = (1u << (ch1 - 1));
  if (on)  pcfOutState &= ~bit; // ON -> 0
  else     pcfOutState |=  bit; // OFF -> 1
  pcfWrite(I2C_OUT_PCF8574, pcfOutState);
}

static uint8_t readInputs8_activeLowMask() {
  // PCF input: active-low (pressed -> 0)
  uint8_t v = pcfRead(I2C_IN_PCF8574);
  // convert to pressed=1 => invert
  return (uint8_t)(~v);
}

// ---------------- FET pin (SIO1) ----------------
static bool fet_state = false;
static void fetSet(bool on) {
  fet_state = on;
  pinMode(PIN_FET, OUTPUT);
  digitalWrite(PIN_FET, on ? FET_ACTIVE_LEVEL : FET_INACTIVE_LEVEL);
}

// ---------------- Buzzer (non-blocking) ----------------
static bool buz_on = false;
static uint32_t buz_off_at = 0;

static void buzSet(bool on) {
  buz_on = on;
  pinMode(PIN_BUZ, OUTPUT);
  digitalWrite(PIN_BUZ, on ? BUZ_ACTIVE_LEVEL : BUZ_INACTIVE_LEVEL);
}

static void buzBeepMs(uint16_t ms) {
  if (ms == 0) return;
  buzSet(true);
  buz_off_at = millis() + (uint32_t)ms;
}

// ---------------- ADC helpers ----------------
static const float ADC_TO_VIN = (5.0f / 3.3f);
static const float SHUNT_OHM = 250.0f;

static int readAdc_mV(int pin) {
  analogSetPinAttenuation(pin, ADC_11db);
  int mv = analogReadMilliVolts(pin);
  if (mv < 0) mv = 0;
  return mv;
}

static int readVoltToVin_mV(int adcPin) {
  float vin = (float)readAdc_mV(adcPin) * ADC_TO_VIN;
  if (vin < 0) vin = 0;
  return (int)(vin + 0.5f);
}

// return mA*100
static int readCurrent_mA_x100(int adcPin) {
  float v_adc_V  = (float)readAdc_mV(adcPin) / 1000.0f;
  float v_real_V = v_adc_V * ADC_TO_VIN;
  float i_mA     = (v_real_V / SHUNT_OHM) * 1000.0f;
  if (i_mA < 0) i_mA = 0;
  return (int)(i_mA * 100.0f + 0.5f);
}

// ---------------- Stream (SUB) ----------------
static bool subStatus = false;
static uint32_t subStatusMs = 200;
static uint32_t lastStatusAt = 0;

static bool subAdc = false;
static uint32_t subAdcMs = 200;
static uint32_t lastAdcAt = 0;

// ---------------- Utilities ----------------
static String readLine;

static String getKv(const String& line, const String& key) {
  // find "key=" and return value up to space
  int p = line.indexOf(key + "=");
  if (p < 0) return "";
  p += key.length() + 1;
  int e = line.indexOf(' ', p);
  if (e < 0) e = line.length();
  return line.substring(p, e);
}

static String getTailAfter(const String& line, const String& keyEq) {
  // return substring after first occurrence of keyEq, to end (keeps spaces)
  int p = line.indexOf(keyEq);
  if (p < 0) return "";
  return line.substring(p + keyEq.length());
}

static void sendOK(const String& cmd, const String& kv = "") {
  Serial.print("OK ");
  Serial.print(cmd);
  if (kv.length()) {
    Serial.print(' ');
    Serial.print(kv);
  }
  Serial.print("\r\n");
}

static void sendERR(const String& cmd, int code, const String& msg) {
  Serial.print("ERR ");
  Serial.print(cmd);
  Serial.print(" code=");
  Serial.print(code);
  Serial.print(" msg=");
  Serial.print(msg);
  Serial.print("\r\n");
}

static void sendEV(const String& type, const String& kv) {
  Serial.print("EV ");
  Serial.print(type);
  if (kv.length()) {
    Serial.print(' ');
    Serial.print(kv);
  }
  Serial.print("\r\n");
}

// ---------------- STATUS / ADC frames ----------------
static void emitStatus() {
  uint16_t outMask = (uint16_t)(~pcfOutState) & 0x00FF; // active-low -> ON bits
  uint16_t inMask  = (uint16_t)readInputs8_activeLowMask() & 0x00FF;

  int a1 = readVoltToVin_mV(ADC_CH_A1);
  int a2 = readVoltToVin_mV(ADC_CH_A2);
  int a3 = readCurrent_mA_x100(ADC_CH_A3);
  int a4 = readCurrent_mA_x100(ADC_CH_A4);

  char buf[180];
  snprintf(buf, sizeof(buf),
           "in=0x%04X out=0x%04X fet=%d rgb=%u,%u,%u adc=%d,%d,%d,%d",
           (unsigned)inMask,
           (unsigned)outMask,
           fet_state ? 1 : 0,
           (unsigned)ws_r, (unsigned)ws_g, (unsigned)ws_b,
           a1, a2, a3, a4);
  sendEV("STATUS", String(buf));
}

static void emitAdc() {
  // Use A1/A2 as a0/a1 to match App's 2-field ADC widget (labelADS0/1)
  int a0 = readVoltToVin_mV(ADC_CH_A1);
  int a1 = readVoltToVin_mV(ADC_CH_A2);
  char buf[80];
  snprintf(buf, sizeof(buf), "a0=%d a1=%d", a0, a1);
  sendEV("ADC", String(buf));
}

// ---------------- Commands ----------------
static void cmdHELLO() {
  // cap list keeps App flexible
  sendOK("HELLO", String("kit=") + KIT_NAME + " fw=" + FW_VER_STR + " proto=1 cap=in,out,fet,ws,oled,buz,adc,spare");
}

static void cmdINFO() {
  sendOK("INFO", String("in=8 out=8 adc=4 ws=1 oled=1 fet=1 buz=1 spare=1"));
}

static void handleSET(const String& line) {
  // line example: "SET OUT ch=5 v=1"
  // First token after SET is TYPE
  int sp = line.indexOf(' ');
  if (sp < 0) return;
  String rest = line.substring(sp + 1);
  rest.trim();
  int sp2 = rest.indexOf(' ');
  String type = (sp2 < 0) ? rest : rest.substring(0, sp2);
  type.toUpperCase();

  if (type == "OUT") {
    int ch = getKv(line, "ch").toInt();
    int v  = getKv(line, "v").toInt();
    if (ch < 1 || ch > 8) {
      sendERR("SET", 102, "out_of_range");
      return;
    }
    outWriteCh((uint8_t)ch, v != 0);
    sendOK("SET", String("out ch=") + ch + " v=" + (v ? 1 : 0));
    // optional: push OUT frame
    uint16_t outMask = (uint16_t)(~pcfOutState) & 0x00FF;
    char buf[32];
    snprintf(buf, sizeof(buf), "mask=0x%04X", (unsigned)outMask);
    sendEV("OUT", String(buf));
    return;
  }

  if (type == "BUZ") {
    int ms = getKv(line, "ms").toInt();
    if (ms <= 0) ms = 80;
    if (ms > 5000) ms = 5000;
    buzBeepMs((uint16_t)ms);
    sendOK("SET", String("buz ms=") + ms);
    return;
  }

  if (type == "FET") {
    int v = getKv(line, "v").toInt();
    fetSet(v != 0);
    sendOK("SET", String("fet v=") + (v ? 1 : 0));
    return;
  }

  if (type == "WS") {
    String rgb = getKv(line, "rgb");
    if (rgb.length() == 0) {
      sendERR("SET", 101, "bad_arg");
      return;
    }
    int c1 = rgb.indexOf(',');
    int c2 = rgb.indexOf(',', c1 + 1);
    if (c1 < 0 || c2 < 0) {
      sendERR("SET", 101, "bad_rgb");
      return;
    }
    int r = rgb.substring(0, c1).toInt();
    int g = rgb.substring(c1 + 1, c2).toInt();
    int b = rgb.substring(c2 + 1).toInt();
    r = constrain(r, 0, 255);
    g = constrain(g, 0, 255);
    b = constrain(b, 0, 255);
    wsSetRGB((uint8_t)r, (uint8_t)g, (uint8_t)b);
    sendOK("SET", String("ws rgb=") + r + "," + g + "," + b);
    return;
  }

  if (type == "OLED") {
    String clr = getKv(line, "clr");
    if (clr.length()) {
      oledSetLine(0, "");
      oledSetLine(1, "");
      sendOK("SET", "oled clr=1");
      return;
    }

    int lineIdx = getKv(line, "line").toInt();
    // text can contain spaces => take tail after "text="
    String text = getTailAfter(line, "text=");
    if (text.length() == 0 && line.indexOf("text=") >= 0) {
      // allow empty
    }
    if (lineIdx < 0 || lineIdx > 1) {
      sendERR("SET", 102, "out_of_range");
      return;
    }
    oledSetLine((uint8_t)lineIdx, text);
    sendOK("SET", String("oled line=") + lineIdx);
    return;
  }

  if (type == "GPIO") {
    int pin = getKv(line, "pin").toInt();
    String mode = getKv(line, "mode");
    if (mode.length()) {
      mode.toLowerCase();
      if (mode == "out") {
        pinMode(pin, OUTPUT);
        sendOK("SET", String("gpio pin=") + pin + " mode=out");
        return;
      } else if (mode == "in") {
        pinMode(pin, INPUT);
        sendOK("SET", String("gpio pin=") + pin + " mode=in");
        return;
      } else {
        sendERR("SET", 101, "bad_mode");
        return;
      }
    }

    String vStr = getKv(line, "v");
    if (vStr.length()) {
      int v = vStr.toInt();
      digitalWrite(pin, v ? HIGH : LOW);
      sendOK("SET", String("gpio pin=") + pin + " v=" + (v ? 1 : 0));
      return;
    }

    sendERR("SET", 101, "bad_arg");
    return;
  }

  sendERR("SET", 103, "not_supported");
}

static void handleGET(const String& line) {
  // GET STATUS / GET ADC / GET GPIO pin=..
  if (line.indexOf("STATUS") > 0) {
    emitStatus();
    sendOK("GET", "what=STATUS");
    return;
  }
  if (line.indexOf("ADC") > 0) {
    emitAdc();
    sendOK("GET", "what=ADC");
    return;
  }
  if (line.indexOf("GPIO") > 0) {
    int pin = getKv(line, "pin").toInt();
    int v = digitalRead(pin);
    char buf[32];
    snprintf(buf, sizeof(buf), "pin=%d v=%d", pin, v ? 1 : 0);
    sendEV("GPIO", String(buf));
    sendOK("GET", String("what=GPIO pin=") + pin);
    return;
  }
  sendERR("GET", 103, "not_supported");
}

static void handleSUB(const String& line) {
  // SUB STATUS ms=200
  if (line.indexOf("STATUS") > 0) {
    uint32_t ms = (uint32_t)getKv(line, "ms").toInt();
    if (ms < 50) ms = 50;
    subStatusMs = ms;
    subStatus = true;
    lastStatusAt = 0;
    sendOK("SUB", String("type=STATUS ms=") + ms);
    return;
  }
  if (line.indexOf("ADC") > 0) {
    uint32_t ms = (uint32_t)getKv(line, "ms").toInt();
    if (ms < 50) ms = 50;
    subAdcMs = ms;
    subAdc = true;
    lastAdcAt = 0;
    sendOK("SUB", String("type=ADC ms=") + ms);
    return;
  }
  sendERR("SUB", 103, "not_supported");
}

static void handleUNSUB(const String& line) {
  if (line.indexOf("STATUS") > 0) {
    subStatus = false;
    sendOK("UNSUB", "type=STATUS");
    return;
  }
  if (line.indexOf("ADC") > 0) {
    subAdc = false;
    sendOK("UNSUB", "type=ADC");
    return;
  }
  sendERR("UNSUB", 103, "not_supported");
}

// ---------------- Legacy commands (compat) ----------------
static void handleLegacy(const String& line) {
  String u = line;
  u.trim();
  String up = u;
  up.toUpperCase();

  if (up == "PING") {
    Serial.print("PONG\r\n");
    return;
  }

  if (up == "INFO") {
    // old app expects KIT=...;FW=...;
    Serial.print("KIT=");
    Serial.print(KIT_NAME);
    Serial.print(";FW=");
    Serial.print(FW_VER_STR);
    Serial.print(";\r\n");
    return;
  }

  if (up == "READ") {
    // old format: STATUS;ADC=...;S=...;
    int a1 = readVoltToVin_mV(ADC_CH_A1);
    int a2 = readVoltToVin_mV(ADC_CH_A2);
    int a3 = readCurrent_mA_x100(ADC_CH_A3);
    int a4 = readCurrent_mA_x100(ADC_CH_A4);

    uint8_t in8 = readInputs8_activeLowMask();
    Serial.print("STATUS;ADC=");
    Serial.print(a1); Serial.print(',');
    Serial.print(a2); Serial.print(',');
    Serial.print(a3); Serial.print(',');
    Serial.print(a4);
    Serial.print(";S=");
    for (int i = 0; i < 8; i++) {
      Serial.print((in8 >> i) & 1);
      if (i != 7) Serial.print(',');
    }
    Serial.print(";\r\n");
    return;
  }

  if (up == "BUZ") {
    buzBeepMs(80);
    return;
  }

  if (up.startsWith("RGB")) {
    // RGB r,g,b
    int sp = u.indexOf(' ');
    if (sp < 0) return;
    String rgb = u.substring(sp + 1);
    int c1 = rgb.indexOf(',');
    int c2 = rgb.indexOf(',', c1 + 1);
    if (c1 < 0 || c2 < 0) return;
    int r = rgb.substring(0, c1).toInt();
    int g = rgb.substring(c1 + 1, c2).toInt();
    int b = rgb.substring(c2 + 1).toInt();
    r = constrain(r, 0, 255);
    g = constrain(g, 0, 255);
    b = constrain(b, 0, 255);
    wsSetRGB((uint8_t)r, (uint8_t)g, (uint8_t)b);
    return;
  }

  if (up.startsWith("OL1")) {
    // OL1 <text>
    int sp = u.indexOf(' ');
    oledSetLine(0, sp >= 0 ? u.substring(sp + 1) : "");
    return;
  }

  if (up.startsWith("OL2")) {
    int sp = u.indexOf(' ');
    oledSetLine(1, sp >= 0 ? u.substring(sp + 1) : "");
    return;
  }

  if (up.startsWith("FET")) {
    // FET ON / FET OFF
    if (up.indexOf("ON") > 0) fetSet(true);
    else if (up.indexOf("OFF") > 0) fetSet(false);
    return;
  }

  if (up.startsWith("R")) {
    // R1 ON / R1 OFF ... R8
    // parse number
    int i = 1;
    int ch = 0;
    while (i < (int)up.length() && isDigit(up[i])) {
      ch = ch * 10 + (up[i] - '0');
      i++;
    }
    if (ch < 1 || ch > 8) return;
    bool on = (up.indexOf("ON") > 0);
    if (up.indexOf("OFF") > 0) on = false;
    outWriteCh((uint8_t)ch, on);
    return;
  }
}

static void handleCommand(const String& lineRaw) {
  String line = lineRaw;
  line.trim();
  if (!line.length()) return;

  // fast path (new protocol)
  String upper = line;
  upper.toUpperCase();

  if (upper == "HELLO") { cmdHELLO(); return; }
  if (upper == "INFO")  { cmdINFO();  return; }

  if (upper.startsWith("SET "))   { handleSET(line); return; }
  if (upper.startsWith("GET "))   { handleGET(line); return; }
  if (upper.startsWith("SUB "))   { handleSUB(line); return; }
  if (upper.startsWith("UNSUB ")) { handleUNSUB(line); return; }

  // fallback legacy
  handleLegacy(line);
}

// ---------------- Arduino ----------------
void setup() {
  Serial.begin(115200);

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  // Init PCF OUT to OFF
  pcfOutState = 0xFF;
  pcfWrite(I2C_OUT_PCF8574, pcfOutState);

  // FET default OFF
  fetSet(false);

  // Buzzer default OFF
  buzSet(false);

  // OLED
  if (display.begin(SSD1306_SWITCHCAPVCC, I2C_ADDR_SSD1306)) {
    oled_ok = true;
    oledRedraw();
  }

  // WS2812
  strip.begin();
  strip.show();
  wsSetRGB(0, 0, 0);

  // greet (both styles)
  Serial.print("KIT=");
  Serial.print(KIT_NAME);
  Serial.print(";FW=");
  Serial.print(FW_VER_STR);
  Serial.print(";\r\n");
}

void loop() {
  // serial line reader (CRLF)
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      handleCommand(readLine);
      readLine = "";
    } else {
      readLine += c;
      if (readLine.length() > 180) readLine = "";
    }
  }

  // buzzer auto-off
  if (buz_on && buz_off_at != 0 && (int32_t)(millis() - buz_off_at) >= 0) {
    buzSet(false);
    buz_off_at = 0;
  }

  // streams
  uint32_t now = millis();
  if (subStatus) {
    if (lastStatusAt == 0 || (now - lastStatusAt) >= subStatusMs) {
      lastStatusAt = now;
      emitStatus();
    }
  }
  if (subAdc) {
    if (lastAdcAt == 0 || (now - lastAdcAt) >= subAdcMs) {
      lastAdcAt = now;
      emitAdc();
    }
  }
}
