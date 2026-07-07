#include <Keypad.h>
#include <Adafruit_NeoPixel.h>

// --- CONFIGURATION ---
#define LED_PIN      13    
#define LEDS_PER_BTN 3     // Each button controls 3 LEDs
#define NUM_LEDS     27    // Adjusted for 9 buttons * 3 LEDs
#define BAUD_RATE    115200 

const byte ROWS = 4; 
const byte COLS = 3; 

char keys[ROWS][COLS] = {
  {'1','2','3'}, 
  {'4','5','6'}, 
  {'7','8','9'}, 
  {'*','0','#'}  
};

/* PIN MAPPING
  J1-2 -> D7 (COL2), J1-3 -> D6 (ROW1), J1-4 -> D5 (COL1)
  J1-5 -> D4 (ROW4), J1-6 -> D3 (COL3), J1-7 -> D2 (ROW3)
  J1-8 -> D8 (ROW2) - Fixed Pin
*/
byte rowPins[ROWS] = {6, 8, 2, 4}; 
byte colPins[COLS] = {5, 7, 3};    

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

void setup() {
  Serial.begin(BAUD_RATE);
  strip.begin();
  strip.setBrightness(100);
  strip.show(); 
}

void loop() {
  // 1. KEYPAD HANDLING
  if (keypad.getKeys()) {
    for (int i = 0; i < LIST_MAX; i++) {
      if (keypad.key[i].stateChanged) {
        char key = keypad.key[i].kchar;
        
        if (key >= '1' && key <= '9') {
          String state = (keypad.key[i].kstate == PRESSED) ? "1" : "0";
          
          // Send to Python
          Serial.print("B");
          Serial.print(key);
          Serial.print(":");
          Serial.println(state);

          // Calculate which 3 LEDs to light
          int startIdx = (key - '1') * LEDS_PER_BTN;
          
          if (keypad.key[i].kstate == PRESSED) {
            setButtonColor(startIdx, strip.Color(0, 0, 255)); // Blue
          } else {
            setButtonColor(startIdx, strip.Color(0, 0, 0));   // Off
          }
          strip.show();
        }
      }
    }
  }

  // 2. SERIAL HANDLING (From Python)
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();

    if (input.startsWith("L") && input.indexOf(':') != -1) {
      int btnNum = input.substring(1, input.indexOf(':')).toInt() - 1;
      int val = input.substring(input.indexOf(':') + 1).toInt();
      int startIdx = btnNum * LEDS_PER_BTN;

      if (startIdx >= 0 && (startIdx + 2) < NUM_LEDS) {
        uint32_t color = (val == 1) ? strip.Color(255, 255, 255) : strip.Color(0, 0, 0);
        setButtonColor(startIdx, color);
        strip.show();
      }
    }
  }
}

// Helper function to light up a range of 3 LEDs
void setButtonColor(int start, uint32_t color) {
  for (int i = 0; i < LEDS_PER_BTN; i++) {
    if ((start + i) < NUM_LEDS) {
      strip.setPixelColor(start + i, color);
    }
  }
}