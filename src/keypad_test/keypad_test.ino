// Nov. 3 update: Try to make this a pseudo-ML model that sends random bytes over I2C to the Arduino Rev1 that has the CHIP-8 emulator.

// Use this example with the Adafruit Keypad products.
// You'll need to know the Product ID for your keypad.
// Here's a summary:
//   * PID3844 4x4 Matrix Keypad
//   * PID3845 3x4 Matrix Keypad
//   * PID1824 3x4 Phone-style Matrix Keypad
//   * PID1332 Membrane 1x4 Keypad
//   * PID419  Membrane 3x4 Matrix Keypad

#include "Adafruit_Keypad.h"
#include <Wire.h>
#include <stdlib.h>
#include <Arduino.h>

// define your specific keypad here via PID
#define KEYPAD_PID1824
// define your pins here
// can ignore ones that don't apply
#define FALSE 0
#define TRUE  1
#define R1    2
#define R2    3
#define R3    4
#define R4    5
#define C1    6
#define C2    7
#define C3    8
#define C4    11
// leave this import after the above configuration
#include "keypad_config.h"

volatile int x = 0;
const int enableKeypad = FALSE;

//initialize an instance of class NewKeypad
Adafruit_Keypad customKeypad = Adafruit_Keypad( makeKeymap(keys), rowPins, colPins, ROWS, COLS);

void setup() {
  Serial.begin(9600);
  customKeypad.begin();
  /*
  Wire.begin(9);
  Wire.onReceive(receiveEvent); */
  Wire.begin();
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  // put your main code here, to run repeatedly:
  customKeypad.tick();
  Wire.beginTransmission(9);

  if(enableKeypad) {
    while(customKeypad.available()){
      keypadEvent e = customKeypad.read();
      Serial.print((char)e.bit.KEY);
      if(e.bit.EVENT == KEY_JUST_PRESSED) Serial.println(" pressed");
      else if(e.bit.EVENT == KEY_JUST_RELEASED) Serial.println(" released");
      Wire.write((char)e.bit.KEY);
    }
  }
  Wire.write(rand() % 10); // Random input from 0 to 9, inclusively
  digitalWrite(LED_BUILTIN, HIGH);
  delay(750);
  digitalWrite(LED_BUILTIN, LOW);
  Wire.endTransmission();
}

void receiveEvent(int bytes) {
  x += Wire.read();
  if(x % 40 == 0) {
    Serial.println("hamspam");
  }
}