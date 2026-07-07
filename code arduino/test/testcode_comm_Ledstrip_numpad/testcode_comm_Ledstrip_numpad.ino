#include <Keypad.h>
#include <Adafruit_NeoPixel.h>

#define LED_PIN      13    
#define NUM_LEDS     9     // 9 physical buttons/LED locations
#define BAUD_RATE    115200 

const byte ROWS = 4; 
const byte COLS = 3; 
char keys[ROWS][COLS] = {{'1','2','3'},{'4','5','6'},{'7','8','9'},{'*','0','#'}};

// Your specific wiring [cite: 2, 4]
byte rowPins[ROWS] = {6, 8, 2, 4}; 
byte colPins[COLS] = {5, 7, 3};    

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

int buttons[9] = {0,0,0,0,0,0,0,0,0};

void setup() {
  Serial.begin(BAUD_RATE);
  strip.begin();
  strip.show();
}

void loop() {
  // 1. UPDATE BUTTON ARRAY & SEND
  if (keypad.getKeys()) {
    bool changed = false;
    for (int i = 0; i < LIST_MAX; i++) {
      if (keypad.key[i].stateChanged) {
        int idx = keypad.key[i].kchar - '1';
        if (idx >= 0 && idx < 9) {
          buttons[idx] = (keypad.key[i].kstate == PRESSED) ? 1 : 0;
          changed = true;
        }
      }
    }
    if (changed) {
      Serial.print("<");
      for (int i = 0; i < 9; i++) {
        Serial.print(buttons[i]);
        if (i < 8) Serial.print(",");
      }
      Serial.println(">");
    }
  }

  // 2. RECEIVE LED PACKET <R,G,B,R,G,B...> 
  if (Serial.available() > 0) {
    char startChar = Serial.read();
    if (startChar == '<') {
      for (int i = 0; i < NUM_LEDS; i++) {
        int r = Serial.parseInt();
        int g = Serial.parseInt();
        int b = Serial.parseInt();
        strip.setPixelColor(i, strip.Color(r, g, b));
      }
      strip.show();
    }
  }
}

// // #include <Wire.h>
// // #include <Adafruit_PWMServoDriver.h>

// // // Definieer de twee I2C bordjes
// // Adafruit_PWMServoDriver pwm1 = Adafruit_PWMServoDriver(0x40);
// // Adafruit_PWMServoDriver pwm2 = Adafruit_PWMServoDriver(0x41);

// // // Digitale pinnen waar je 9 drukknoppen op zijn aangesloten (tussen pin en GND)
// // const int buttonPins[9] = {2, 3, 4, 5, 6, 7, 8, 9, 10}; 
// // int lastButtonStates[9] = {0};

// // // Buffer voor inkomende LED commando's
// // const int BUFFER_SIZE = 150; 
// // char rxBuffer[BUFFER_SIZE];
// // int rxIndex = 0;
// // bool isRecording = false;

// // void setup() {
// //   Serial.begin(115200); 

// //   // Stel alle knoppen in (interne weerstand aan)
// //   for(int i = 0; i < 9; i++) {
// //     pinMode(buttonPins[i], INPUT_PULLUP);
// //   }
  
// //   // Start I2C bordjes
// //   pwm1.begin();
// //   pwm1.setPWMFreq(1000);
// //   pwm2.begin();
// //   pwm2.setPWMFreq(1000);
  
// //   turnOffAllLEDs();
// // }

// // void loop() {
// //   // 1. Lees en verstuur knoppen
// //   checkAndSendButtons();

// //   // 2. Lees en verwerk LEDs
// //   while (Serial.available() > 0) {
// //     char c = Serial.read();
    
// //     if (c == '<') {
// //       isRecording = true;
// //       rxIndex = 0;
// //     } 
// //     else if (c == '>' && isRecording) {
// //       rxBuffer[rxIndex] = '\0';
// //       isRecording = false;
// //       parseLEDData();
// //     } 
// //     else if (isRecording) {
// //       if (rxIndex < BUFFER_SIZE - 1) {
// //         rxBuffer[rxIndex++] = c;
// //       }
// //     }
// //   }
// // }

// // void checkAndSendButtons() {
// //   bool changed = false;
// //   int currentStates[9];
  
// //   for(int i = 0; i < 9; i++) {
// //     currentStates[i] = !digitalRead(buttonPins[i]); // Omkeren wegens PULLUP
// //     if(currentStates[i] != lastButtonStates[i]) {
// //       changed = true;
// //     }
// //   }
  
// //   if(changed) {
// //     Serial.print("<");
// //     for(int i = 0; i < 9; i++) {
// //       Serial.print(currentStates[i]);
// //       if(i < 8) Serial.print(",");
// //       lastButtonStates[i] = currentStates[i];
// //     }
// //     Serial.println(">");
// //   }
// // }

// // void parseLEDData() {
// //   char *token = strtok(rxBuffer, ",");
// //   int i = 0;
  
// //   while (token != NULL && i < 27) {
// //     int colorValue = atoi(token);
// //     int pwmValue = map(colorValue, 0, 255, 0, 4095);
    
// //     if (i < 16) {
// //       pwm1.setPWM(i, 0, pwmValue);
// //     } else {
// //       pwm2.setPWM(i - 16, 0, pwmValue);
// //     }
    
// //     token = strtok(NULL, ",");
// //     i++;
// //   }
// // }

// // void turnOffAllLEDs() {
// //   for (int i = 0; i < 16; i++) {
// //     pwm1.setPWM(i, 0, 0);
// //     pwm2.setPWM(i, 0, 0);
// //   }
// // }

// // #include <Keypad.h>

// // // --- KEYPAD INSTELLINGEN ---
// // const byte ROWS = 4; 
// // const byte COLS = 3; 
// // char keys[ROWS][COLS] = {
// //   {'1','2','3'},
// //   {'4','5','6'},
// //   {'7','8','9'},
// //   {'*','0','#'}
// // };

// // // Jouw specifieke pin-aansluitingen
// // byte rowPins[ROWS] = {6, 8, 2, 4}; 
// // byte colPins[COLS] = {5, 7, 3};    

// // Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// // // Geheugen voor de 9 knoppen
// // int buttons[9] = {0,0,0,0,0,0,0,0,0};

// // void setup() {
// //   // Start de communicatie op 115200 baud
// //   Serial.begin(115200);
// //   Serial.println("Knoppen test gestart! Druk op een knop...");
// // }

// // void loop() {
// //   // Lees de knoppen uit
// //   if (keypad.getKeys()) {
// //     bool changed = false;
    
// //     // Loop door alle knoppen die van status zijn veranderd
// //     for (int i = 0; i < LIST_MAX; i++) {
// //       if (keypad.key[i].stateChanged) {
        
// //         int idx = keypad.key[i].kchar - '1'; // Reken het karakter om naar positie 0 t/m 8
        
// //         if (idx >= 0 && idx < 9) { // Negeer de *, 0 en #
          
// //           // Knop ingedrukt (of vastgehouden) = 1, anders = 0
// //           if (keypad.key[i].kstate == PRESSED || keypad.key[i].kstate == HOLD) {
// //             buttons[idx] = 1;
// //           } else {
// //             buttons[idx] = 0; 
// //           }
// //           changed = true;
// //         }
// //       }
// //     }
    
//     // Als er een knop veranderd is, print de nieuwe status
//     // if (changed) {
//     //   Serial.print("<");
//     //   for (int i = 0; i < 9; i++) {
//     //     Serial.print(buttons[i]);
//     //     if (i < 8) Serial.print(",");
//     //   }
//     //   Serial.println(">");
//     // }
//   //
// //}

// const int buttonPin = 10;   // De pin waar je knop op zit
// int lastButtonState = 1;   // 1 is de standaardwaarde (HIGH) omdat de knop niet is ingedrukt

// void setup() {
//   Serial.begin(115200); 
  
//   // Zet de pin als INPUT_PULLUP (Dit zet intern een beetje stroom op de pin)
//   pinMode(buttonPin, INPUT_PULLUP); 
  
//   Serial.println("Klaar voor de test! Druk op de knop...");
// }

// void loop() {
//   // Lees de pin uit. 
//   // LOW (0) = Stroom vloeit weg naar GND = Knop is INGEDRUKT
//   // HIGH (1) = Stroom blijft op de pin = Knop is LOS
//   int currentState = digitalRead(buttonPin);

//   // Als de status anders is dan de vorige keer (dus je drukt hem net in, of laat hem net los)
//   if (currentState != lastButtonState) {
    
//     if (currentState == LOW) {
//       Serial.println("Knop is INGEDRUKT!");
//     } else {
//       Serial.println("Knop is LOSGELATEN!");
//     }
    
//     // Een kleine pauze van 50ms om te voorkomen dat het metaal in de knop 'trilt' en per ongeluk dubbel klikt
//     delay(50); 
//   }

//   // Onthoud de huidige status voor de volgende ronde
//   lastButtonState = currentState; 
//}

// #include <Keypad.h>

// // --- KEYPAD INSTELLINGEN VOOR 1 KNOP ---
// const byte ROWS = 1; 
// const byte COLS = 1; 

// char keys[ROWS][COLS] = {
//   {'1'} 
// };

// // We gebruiken pin 6 voor de rij, en pin 5 voor de kolom
// byte rowPins[ROWS] = {6}; 
// byte colPins[COLS] = {5};    

// Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// // Hier doen we alsof we 9 knoppen hebben voor de Python code
// int buttons[9] = {0,0,0,0,0,0,0,0,0};

// void setup() {
//   Serial.begin(115200);
  
//   // Stuur direct 1 keer de beginstatus naar Python bij het opstarten
//   stuurKnoppenStatus();
// }

// void loop() {
//   if (keypad.getKeys()) {
//     bool changed = false;
    
//     for (int i = 0; i < LIST_MAX; i++) {
//       if (keypad.key[i].stateChanged) {
        
//         if (keypad.key[i].kchar == '1') {
//           // Knop 1 ingedrukt? Zet het eerste getal in de lijst op 1
//           if (keypad.key[i].kstate == PRESSED || keypad.key[i].kstate == HOLD) {
//             buttons[0] = 1;
//           } 
//           // Knop 1 los? Zet hem weer op 0
//           else {
//             buttons[0] = 0; 
//           }
//           changed = true;
//         }
//       }
//     }

//     // Als de status is veranderd, stuur het complete pakketje naar Python
//     if (changed) {
//       stuurKnoppenStatus();
//     }
//   }
// }

// // Deze functie maakt het exacte bericht dat Communicatie.py verwacht
// void stuurKnoppenStatus() {
//   Serial.print("<");
//   for (int i = 0; i < 9; i++) {
//     Serial.print(buttons[i]);
//     // Zet een komma na elk getal, behalve na de allerlaatste
//     if (i < 8) {
//       Serial.print(",");
//     }
//   }
//   Serial.println(">");
// }