//
// *** 11.24.26 - Authored by Claude ***
// 12.1.26 - edited include statement (Hari)
// 12.4.26 - added I2C output of the detected gesture (enum + sendGesture), authored by Claude, code snippets from Jeba
//

// I2C_gesture_inference_claude.ino - run the Edge Impulse hand-pose model on the AMG8833 (Nano 33 BLE Sense Rev1)
// Reads the sensor every 100 ms, keeps the last 3 frames (the 300 ms window used in training),
// runs the model, prints the best guess + all class scores over USB Serial (115200 baud),
// and sends the gesture as ONE BYTE over I2C to the graphics board (address 0x08).
//
// Close the Python heatmap and the data forwarder first: only one program can use the COM port.

#include <Wire.h>
#include <Adafruit_AMG88xx.h>

//
// *** 12/4/26 - Uses the 4th attempt at an ML model (more recording data, 80 epochs, NO normalization, peace_sign and finger_up can be confused with each other) (Hari) ***
//
#include <H335_Thermal_Gesture_Detect_inferencing.h>

Adafruit_AMG88xx amg;

const int PIXELS = EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME;      // 64 pixels per frame
const unsigned long FRAME_MS = 100;                          // 10 frames per second (same as collection)
const float CONFIDENCE_MIN = 0.6f;                           // below this we call it "uncertain"

// ---------------------------------------------------------------------------------------------
// I2C link to the graphics board. This board is the I2C CONTROLLER (it already is, for the sensor);
// the graphics board must be an I2C TARGET at this address (Wire.begin(0x08) there).
// 0x69 is taken by the thermal sensor, so 0x08 does not clash.
// ---------------------------------------------------------------------------------------------
const uint8_t GRAPHICS_I2C_ADDR = 0x08;

// Gesture codes sent over I2C. SHARED CONTRACT: the graphics board must use these same numbers.
// The numbers are explicit so they never change by accident if someone reorders the list.
enum HAND_GESTURES : uint8_t {
  IDLE        = 0,
  PALM        = 1,
  FINGER_UP   = 2,
  FINGER_SIDE = 3,
  PEACE       = 4
};

// 3 frames x 64 values = 192 numbers, oldest frame first (same order as training)
static float features[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE];

unsigned long lastFrame = 0;
int framesSeen = 0;

// Convert a model label (the exact names from Edge Impulse Studio) to a gesture code.
HAND_GESTURES gestureFromLabel(const char* label) {
  if (strcmp(label, "palm") == 0)        return PALM;
  if (strcmp(label, "finger_up") == 0)   return FINGER_UP;
  if (strcmp(label, "finger_side") == 0) return FINGER_SIDE;
  if (strcmp(label, "peace_sign") == 0)  return PEACE;   // the Studio label is "peace_sign", not "peace"
  return IDLE;                                           // "idle" or anything unrecognized
}

// Send one byte (the gesture code) to the graphics board.
void sendGesture(HAND_GESTURES gesture) {
  Wire.beginTransmission(GRAPHICS_I2C_ADDR);
  Wire.write((uint8_t)gesture);
  uint8_t error = Wire.endTransmission();   // 0 = success; 2 = no device answered at that address

  // Print only when the status CHANGES, so a missing board doesn't flood the Serial Monitor.
  static uint8_t lastError = 0;
  if (error != lastError) {
    if (error != 0) {
      Serial.print("I2C Error: ");
      Serial.println(error);
    } else {
      Serial.println("I2C OK again");
    }
    lastError = error;
  }
}

void setup() {
  Serial.begin(115200);
  while (!Serial);                       // wait for the Serial Monitor (remove for standalone use)

  // amg.begin() also starts the I2C bus (Wire), so no separate Wire.begin() is needed here.
  if (!amg.begin(0x69)) {                // 0x69 = default address of the Adafruit breakout
    Serial.println("Sensor not found - check wiring");
    while (1);
  }
  delay(100);
  Serial.println("Ready. Hold a pose above the sensor.");
}

void loop() {
  if (millis() - lastFrame < FRAME_MS) return;
  lastFrame = millis();

  // Slide the window: drop the oldest frame, put the newest frame at the end.
  memmove(features, features + PIXELS,
          sizeof(float) * (EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE - PIXELS));
  amg.readPixels(features + EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE - PIXELS);

  // Wait until we have a full window (3 frames).
  if (framesSeen < EI_CLASSIFIER_RAW_SAMPLE_COUNT) {
    framesSeen++;
    if (framesSeen < EI_CLASSIFIER_RAW_SAMPLE_COUNT) return;
  }

  signal_t signal;
  numpy::signal_from_buffer(features, EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE, &signal);

  ei_impulse_result_t result = { 0 };
  EI_IMPULSE_ERROR err = run_classifier(&signal, &result, false);
  if (err != EI_IMPULSE_OK) {
    Serial.print("Classifier error: ");
    Serial.println((int)err);
    return;
  }

  // Find the best class.
  int best = 0;
  for (int i = 1; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
    if (result.classification[i].value > result.classification[best].value) best = i;
  }

  // A low-confidence guess counts as IDLE (the safe default: no command).
  bool confident = result.classification[best].value >= CONFIDENCE_MIN;
  const char* label = ei_classifier_inferencing_categories[best];
  HAND_GESTURES gesture = confident ? gestureFromLabel(label) : IDLE;

  // One line: best guess, then the score of every class, then the code that will be sent.
  if (confident) {
    Serial.print(label);
  } else {
    Serial.print("uncertain");
  }
  Serial.print("   (");
  for (int i = 0; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
    Serial.print(ei_classifier_inferencing_categories[i]);
    Serial.print("=");
    Serial.print(result.classification[i].value, 2);
    if (i < EI_CLASSIFIER_LABEL_COUNT - 1) Serial.print(" ");
  }
  Serial.print(")  -> I2C code ");
  Serial.println((int)gesture);

  // *** A stabilizer (k-in-a-row / voting) would go HERE, between the raw guess and the send. ***
  // Until it exists, every raw prediction (including a stray "palm") is sent as-is.
  sendGesture(gesture);
}