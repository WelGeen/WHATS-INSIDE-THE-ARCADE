#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pca[2] = {
  Adafruit_PWMServoDriver(0x40),
  Adafruit_PWMServoDriver(0x60)
};

void setup() {
  Serial.begin(115200);
  Wire.begin();
  for (uint8_t i = 0; i < 2; i++) {
    pca[i].begin();
    pca[i].setPWMFreq(200);
  }
  for (uint8_t i = 0; i < 16; i++) {
    pca[0].setPWM(i, 0, 0);
    pca[1].setPWM(i, 0, 0);
  }
}

void loop() {
  for (int i = 0; i < 32; i++) {
    // Turn previous OFF (Set to 4095 for Common Anode)
    if (i > 0) {
      int prev = i - 1;
      if (prev < 16) pca[0].setPWM(prev, 0, 4095); 
      else           pca[1].setPWM(prev - 16, 0, 4095);
    }

    // Turn current ON (Set to 0 for Common Anode)
    if (i < 16) pca[0].setPWM(i, 0, 0); 
    else        pca[1].setPWM(i - 16, 0, 0);

    Serial.print("Channel "); Serial.println(i);
    delay(500);
  }

  // All OFF before repeating (All 4095)
  for (uint8_t i = 0; i < 16; i++) {
    pca[0].setPWM(i, 0, 4095);
    pca[1].setPWM(i, 0, 4095);
  }
  delay(500);
}