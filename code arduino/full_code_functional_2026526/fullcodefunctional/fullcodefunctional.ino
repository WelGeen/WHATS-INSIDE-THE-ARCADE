#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <Adafruit_NeoPixel.h>
#include <string.h>

// =====================================================================
// CONFIGURATION
// =====================================================================

#define NUM_BUTTONS   9
#define STRIP_PIN     13
#define STRIP_COUNT   250
#define PWM_FREQ      200

Adafruit_PWMServoDriver pca[2] = {
  Adafruit_PWMServoDriver(0x40),
  Adafruit_PWMServoDriver(0x60)
};

Adafruit_NeoPixel enclosure(
  STRIP_COUNT,
  STRIP_PIN,
  NEO_GRB + NEO_KHZ800
);

// =====================================================================
// PIN MAPPINGS
// =====================================================================

const uint8_t LED_PINS[NUM_BUTTONS][3] = {
  { 1, 2, 3 },
  { 4, 5, 6 },
  { 7, 8, 9 },

  { 10, 11, 12 },
  { 13, 14, 15 },
  { 17, 18, 19 },

  { 20, 21, 22 },
  { 23, 24, 25 },
  { 26, 27, 28 }
};

const uint8_t BTN_PINS[NUM_BUTTONS] = {
  10, 9, 8,
  7, 6, 5,
  4, 3, 2
};

// =====================================================================
// GLOBALS
// =====================================================================

uint8_t btnR[NUM_BUTTONS];
uint8_t btnG[NUM_BUTTONS];
uint8_t btnB[NUM_BUTTONS];

int lastButtonStates[NUM_BUTTONS] = {0};

// =====================================================================
// SERIAL BUFFER
// =====================================================================

static char serialBuffer[128];
static uint8_t bufferIndex = 0;
static bool receiving = false;

// =====================================================================
// HELPERS
// =====================================================================

uint8_t lerp(uint8_t a, uint8_t b, float t) {
  return a + t * (b - a);
}

// =====================================================================
// BUTTON LED CONTROL
// =====================================================================

void setButtonPWM(uint8_t btnIdx, uint8_t r, uint8_t g, uint8_t b) {

  btnR[btnIdx] = r;
  btnG[btnIdx] = g;
  btnB[btnIdx] = b;

  uint8_t vals[3] = { r, g, b };

  for (int i = 0; i < 3; i++) {

    uint8_t pin = LED_PINS[btnIdx][i];

    uint8_t board   = (pin - 1) / 16;
    uint8_t channel = (pin - 1) % 16;

    uint16_t invertedVal =
      4096 - map(vals[i], 0, 255, 0, 4096);

    if (invertedVal == 0) {
      pca[board].setPWM(channel, 0, 4096);
    }
    else if (invertedVal == 4096) {
      pca[board].setPWM(channel, 4096, 0);
    }
    else {
      pca[board].setPWM(channel, 0, invertedVal);
    }
  }
}

// =====================================================================
// ENCLOSURE LED UPDATE
// =====================================================================

void updateEnclosure() {

  for (int i = 0; i < STRIP_COUNT; i++) {

    float pos;
    int b1, b2;

    // =========================================================
    // BOTTOM
    // Buttons 7 -> 8 -> 9
    // =========================================================

    if (i < 50) {

      pos = (float)i / 50.0 * 2.0;

      b1 = 6;
      b2 = (pos < 1.0) ? 7 : 8;

      if (pos >= 1.0) {
        b1 = 7;
        pos -= 1.0;
      }
    }

    // =========================================================
    // RIGHT
    // Buttons 9 -> 6 -> 3
    // =========================================================

    else if (i < 125) {

      pos = (float)(i - 50) / 75.0 * 2.0;

      b1 = 8;
      b2 = (pos < 1.0) ? 5 : 2;

      if (pos >= 1.0) {
        b1 = 5;
        pos -= 1.0;
      }
    }

    // =========================================================
    // TOP
    // Buttons 3 -> 2 -> 1
    // =========================================================

    else if (i < 175) {

      pos = (float)(i - 125) / 50.0 * 2.0;

      b1 = 2;
      b2 = (pos < 1.0) ? 1 : 0;

      if (pos >= 1.0) {
        b1 = 1;
        pos -= 1.0;
      }
    }

    // =========================================================
    // LEFT
    // Buttons 1 -> 4 -> 7
    // =========================================================

    else {

      pos = (float)(i - 175) / 75.0 * 2.0;

      b1 = 0;
      b2 = (pos < 1.0) ? 3 : 6;

      if (pos >= 1.0) {
        b1 = 3;
        pos -= 1.0;
      }
    }

    uint8_t r = lerp(btnR[b1], btnR[b2], pos);
    uint8_t g = lerp(btnG[b1], btnG[b2], pos);
    uint8_t b = lerp(btnB[b1], btnB[b2], pos);

    enclosure.setPixelColor(
      i,
      enclosure.Color(r, g, b)
    );
  }

  enclosure.show();
}

// =====================================================================
// SETUP
// =====================================================================

void setup() {

  // Lower baud rate for stability with NeoPixels
  Serial.begin(57600);

  Wire.begin();

  enclosure.begin();
  enclosure.show();

  // PCA9685 setup
  for (int i = 0; i < 2; i++) {
    pca[i].begin();
    pca[i].setPWMFreq(PWM_FREQ);
  }

  // Button setup
  for (int i = 0; i < NUM_BUTTONS; i++) {

    pinMode(BTN_PINS[i], INPUT_PULLUP);

    setButtonPWM(i, 0, 0, 0);
  }

  updateEnclosure();
}

// =====================================================================
// LOOP
// =====================================================================

void loop() {

  // =========================================================
  // BUTTON INPUT
  // =========================================================

  bool changed = false;

  for (int i = 0; i < NUM_BUTTONS; i++) {

    int current = !digitalRead(BTN_PINS[i]);

    if (current != lastButtonStates[i]) {

      lastButtonStates[i] = current;
      changed = true;
    }
  }

  // Send button states
  if (changed) {

    Serial.print("<");

    for (int i = 0; i < NUM_BUTTONS; i++) {

      Serial.print(lastButtonStates[i]);

      if (i < NUM_BUTTONS - 1) {
        Serial.print(",");
      }
    }

    Serial.println(">");
  }

  // =========================================================
  // NON-BLOCKING SERIAL RECEIVER
  // =========================================================

  while (Serial.available()) {

    char c = Serial.read();

    // Start of packet
    if (c == '<') {

      bufferIndex = 0;
      receiving = true;
    }

    // End of packet
    else if (c == '>' && receiving) {

      serialBuffer[bufferIndex] = '\0';

      receiving = false;

      int values[27];
      int valueIndex = 0;

      char *token = strtok(serialBuffer, ",");

      while (token != NULL && valueIndex < 27) {

        values[valueIndex++] = atoi(token);

        token = strtok(NULL, ",");
      }

      // Valid packet
      if (valueIndex == 27) {

        for (int i = 0; i < NUM_BUTTONS; i++) {

          int base = i * 3;

          setButtonPWM(
            i,
            values[base],
            values[base + 1],
            values[base + 2]
          );
        }

        updateEnclosure();
      }
    }

    // Store incoming characters
    else if (receiving) {

      if (bufferIndex < sizeof(serialBuffer) - 1) {

        serialBuffer[bufferIndex++] = c;
      }
    }
  }
}