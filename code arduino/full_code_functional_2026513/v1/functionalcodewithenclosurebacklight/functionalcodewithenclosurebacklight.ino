#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <Adafruit_NeoPixel.h>

// =====================================================================
// CONFIGURATION
// =====================================================================
#define NUM_BUTTONS   9
#define STRIP_PIN     13   
#define STRIP_COUNT   250  // Total LEDs: 0-50 (B), 50-125 (R), 125-175 (T), 175-250 (L)
#define PWM_FREQ      200

Adafruit_PWMServoDriver pca[2] = { Adafruit_PWMServoDriver(0x40), Adafruit_PWMServoDriver(0x60) };
Adafruit_NeoPixel enclosure(STRIP_COUNT, STRIP_PIN, NEO_GRB + NEO_KHZ800);

// Pin Mappings
const uint8_t LED_PINS[NUM_BUTTONS][3] = {
  { 1, 2, 3 }, { 4, 5, 6 }, { 7, 8, 9 },    
  { 10, 11, 12 }, { 13, 14, 15 }, { 17, 18, 19 }, 
  { 20, 21, 22 }, { 23, 24, 25 }, { 26, 27, 28 }  
};

const uint8_t BTN_PINS[NUM_BUTTONS] = { 10, 9, 8, 7, 6, 5, 4, 3, 2 };
uint8_t btnR[NUM_BUTTONS], btnG[NUM_BUTTONS], btnB[NUM_BUTTONS];
int lastButtonStates[NUM_BUTTONS] = {0};

// =====================================================================
// HELPERS
// =====================================================================

void setButtonPWM(uint8_t btnIdx, uint8_t r, uint8_t g, uint8_t b) {
  btnR[btnIdx] = r; btnG[btnIdx] = g; btnB[btnIdx] = b;
  uint8_t vals[3] = {r, g, b};
  for (int i = 0; i < 3; i++) {
    uint8_t pin = LED_PINS[btnIdx][i];
    uint8_t board = (pin - 1) / 16;
    uint8_t channel = (pin - 1) % 16;
    uint16_t invertedVal = 4096 - map(vals[i], 0, 255, 0, 4096);
    
    if (invertedVal == 0) pca[board].setPWM(channel, 0, 4096);
    else if (invertedVal == 4096) pca[board].setPWM(channel, 4096, 0);
    else pca[board].setPWM(channel, 0, invertedVal);
  }
}

uint8_t lerp(uint8_t a, uint8_t b, float t) {
  return a + t * (b - a);
}

void updateEnclosure() {
  // We map the 250 LEDs to the 9 buttons based on your layout
  // Bottom: 7,8,9 | Right: 9,6,3 | Top: 3,2,1 | Left: 1,4,7
  
  for (int i = 0; i < STRIP_COUNT; i++) {
    float pos;
    int b1, b2;

    if (i < 50) { // BOTTOM (Left to Right: Buttons 7 -> 8 -> 9)
      pos = (float)i / 50.0 * 2.0; // range 0-2
      b1 = 6; b2 = (pos < 1.0) ? 7 : 8; // Button index 6,7,8 (Buttons 7,8,9)
      if (pos >= 1.0) { b1 = 7; pos -= 1.0; }
    } 
    else if (i < 125) { // RIGHT (Bottom to Top: Buttons 9 -> 6 -> 3)
      pos = (float)(i - 50) / 75.0 * 2.0;
      b1 = 8; b2 = (pos < 1.0) ? 5 : 2;
      if (pos >= 1.0) { b1 = 5; pos -= 1.0; }
    } 
    else if (i < 175) { // TOP (Right to Left: Buttons 3 -> 2 -> 1)
      pos = (float)(i - 125) / 50.0 * 2.0;
      b1 = 2; b2 = (pos < 1.0) ? 1 : 0;
      if (pos >= 1.0) { b1 = 1; pos -= 1.0; }
    } 
    else { // LEFT (Top to Bottom: Buttons 1 -> 4 -> 7)
      pos = (float)(i - 175) / 75.0 * 2.0;
      b1 = 0; b2 = (pos < 1.0) ? 3 : 6;
      if (pos >= 1.0) { b1 = 3; pos -= 1.0; }
    }

    uint8_t r = lerp(btnR[b1], btnR[b2], pos);
    uint8_t g = lerp(btnG[b1], btnG[b2], pos);
    uint8_t b = lerp(btnB[b1], btnB[b2], pos);
    enclosure.setPixelColor(i, enclosure.Color(r, g, b));
  }
  enclosure.show();
}

// =====================================================================
// MAIN
// =====================================================================

void setup() {
  Serial.begin(115200);
  Wire.begin();
  enclosure.begin();
  for (int i = 0; i < 2; i++) { pca[i].begin(); pca[i].setPWMFreq(PWM_FREQ); }
  for (int i = 0; i < NUM_BUTTONS; i++) {
    pinMode(BTN_PINS[i], INPUT_PULLUP);
    setButtonPWM(i, 0, 0, 0);
  }
}

void loop() {
  // Button Input
  bool changed = false;
  for (int i = 0; i < NUM_BUTTONS; i++) {
    int current = !digitalRead(BTN_PINS[i]);
    if (current != lastButtonStates[i]) {
      lastButtonStates[i] = current;
      changed = true;
    }
  }
  if (changed) {
    Serial.print("<");
    for (int i = 0; i < NUM_BUTTONS; i++) {
      Serial.print(lastButtonStates[i]);
      if (i < NUM_BUTTONS - 1) Serial.print(",");
    }
    Serial.println(">");
  }

  // Serial Parsing
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('>');
    int startIdx = input.indexOf('<');
    if (startIdx != -1) {
      input = input.substring(startIdx + 1);
      
      int count = 0;
      int start = 0;
      while (count < 27) { // 9 buttons * 3 colors
        int comma = input.indexOf(',', start);
        String valStr = (comma == -1) ? input.substring(start) : input.substring(start, comma);
        uint8_t val = valStr.toInt();
        
        int bIdx = count / 3;
        if (count % 3 == 0) btnR[bIdx] = val;
        else if (count % 3 == 1) btnG[bIdx] = val;
        else {
          btnB[bIdx] = val;
          setButtonPWM(bIdx, btnR[bIdx], btnG[bIdx], btnB[bIdx]);
        }
        
        if (comma == -1) break;
        start = comma + 1;
        count++;
      }
      updateEnclosure();
    }
  }
}