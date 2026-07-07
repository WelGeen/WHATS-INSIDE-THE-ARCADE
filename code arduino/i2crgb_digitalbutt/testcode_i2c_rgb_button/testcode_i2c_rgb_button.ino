#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

// =====================================================================
// CONFIGURATION
// =====================================================================
#define BAUD_RATE     115200
#define NUM_BUTTONS   9
#define PWM_FREQ      1000    // Hz
#define BUFFER_SIZE   150     // Serial receive buffer

// --- PCA9685 I2C Addresses ---
Adafruit_PWMServoDriver pca[2] = {
  Adafruit_PWMServoDriver(0x40),  // Default (all jumpers open)
  Adafruit_PWMServoDriver(0x60)   // First jumper (A0) closed
};

// --- LED Pin Mapping (1..32) ---
// Pins 1..16  -> board 0 (0x40), pins 17..32 -> board 1 (0x41)
// Each row: { R, G, B } for that button
const uint8_t LED_PINS[NUM_BUTTONS][3] = {
  //  R    G    B       Button
  {  1,   2,   3  },  // 1
  {  4,   5,   6  },  // 2
  {  7,   8,   9  },  // 3
  { 10,  11,  12  },  // 4
  { 13,  14,  15  },  // 5
  { 16,  17,  18  },  // 6
  { 19,  20,  21  },  // 7
  { 22,  23,  24  },  // 8
  { 25,  26,  27  },  // 9
};

// --- Button Arduino Pin Mapping (pins 2..10) ---
const uint8_t BTN_PINS[NUM_BUTTONS] = { 10, 9, 8, 7, 6, 5, 4, 3, 2 };

// =====================================================================
// STATE
// =====================================================================
int  buttons[NUM_BUTTONS]      = {0};
int  lastButtonStates[NUM_BUTTONS] = {0};

char rxBuffer[BUFFER_SIZE];
int  rxIndex      = 0;
bool isRecording  = false;

// =====================================================================
// HELPERS
// =====================================================================
void pinToBoard(uint8_t pin, uint8_t &board, uint8_t &channel) {
  pin--;
  board   = pin / 16;
  channel = pin % 16;
}

void setPWM(uint8_t pin, uint8_t brightness) {
  uint8_t board, channel;
  pinToBoard(pin, board, channel);
  uint16_t value = (uint16_t)brightness * 4095 / 255;
  pca[board].setPWM(channel, 0, value);
}

void setButtonColor(uint8_t btnIdx, uint8_t r, uint8_t g, uint8_t b) {
  setPWM(LED_PINS[btnIdx][0], r);
  setPWM(LED_PINS[btnIdx][1], g);
  setPWM(LED_PINS[btnIdx][2], b);
}

void turnOffAllLEDs() {
  for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
    setButtonColor(i, 0, 0, 0);
  }
}

// Send full button state packet: <0,1,0,0,0,0,0,0,0>
void sendButtonStates() {
  Serial.print("<");
  for (int i = 0; i < NUM_BUTTONS; i++) {
    Serial.print(buttons[i]);
    if (i < NUM_BUTTONS - 1) Serial.print(",");
  }
  Serial.println(">");
}

// Parse received LED packet: <R,G,B, R,G,B, ...> (9 x 3 = 27 values)
void parseLEDData() {
  char *token = strtok(rxBuffer, ",");
  int i = 0;

  while (token != NULL && i < NUM_BUTTONS * 3) {
    int btnIdx    = i / 3;
    int colorChan = i % 3;     // 0=R 1=G 2=B

    uint8_t colorValue = (uint8_t)atoi(token);
    setPWM(LED_PINS[btnIdx][colorChan], colorValue);

    token = strtok(NULL, ",");
    i++;
  }
}

// =====================================================================
// SETUP
// =====================================================================
void setup() {
  Serial.begin(BAUD_RATE);
  Wire.begin();

  for (uint8_t i = 0; i < 2; i++) {
    pca[i].begin();
    pca[i].setPWMFreq(PWM_FREQ);
  }

  for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
    pinMode(BTN_PINS[i], INPUT_PULLUP);
    lastButtonStates[i] = 1;  // unpressed = HIGH
  }

  turnOffAllLEDs();
}

// =====================================================================
// LOOP
// =====================================================================
void loop() {

  // 1. BUTTON HANDLING — send <0,1,0,...> on any change
  bool changed = false;
  for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
    int current = !digitalRead(BTN_PINS[i]);  // invert: pull-up means LOW=pressed=1
    if (current != lastButtonStates[i]) {
      buttons[i]          = current;
      lastButtonStates[i] = current;
      changed             = true;
    }
  }
  if (changed) {
    sendButtonStates();
  }

  // 2. SERIAL HANDLING — receive <R,G,B,R,G,B,...> LED packet
  while (Serial.available() > 0) {
    char c = Serial.read();

    if (c == '<') {
      isRecording = true;
      rxIndex     = 0;
    }
    else if (c == '>' && isRecording) {
      rxBuffer[rxIndex] = '\0';
      isRecording       = false;
      parseLEDData();
    }
    else if (isRecording) {
      if (rxIndex < BUFFER_SIZE - 1) {
        rxBuffer[rxIndex++] = c;
      }
    }
  }
}