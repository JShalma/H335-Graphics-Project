//
// *** 11.24.26 - Authored by Claude ***
// 12.1.26 - edited include statement (Hari)
//


// gesture_infer.ino - run the Edge Impulse hand-pose model on the AMG8833 (Nano 33 BLE Sense Rev1)
// Reads the sensor every 100 ms, keeps the last 3 frames (the 300 ms window used in training),
// runs the model, and prints the best guess + all class scores over USB Serial (115200 baud).
//
// Close the Python heatmap and the data forwarder first: only one program can use the COM port.

#include <Wire.h>
#include <Adafruit_AMG88xx.h>

//
// *** Uses the 2nd attempt at an ML model (more recording data, 60 epochs, NO normalization, peace sign still sucks though) (Hari) ***
//
#include <H335_Thermal_Gesture_Detect_inferencing.h>

Adafruit_AMG88xx amg;

const int PIXELS = EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME;      // 64 pixels per frame
const unsigned long FRAME_MS = 100;                          // 10 frames per second (same as collection)
const float CONFIDENCE_MIN = 0.6f;                           // below this we call it "uncertain"

// 3 frames x 64 values = 192 numbers, oldest frame first (same order as training)
static float features[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE];

unsigned long lastFrame = 0;
int framesSeen = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial);                       // wait for the Serial Monitor (remove for standalone use)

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

  // One line: best guess, then the score of every class.
  if (result.classification[best].value >= CONFIDENCE_MIN) {
    Serial.print(ei_classifier_inferencing_categories[best]);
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
  Serial.println(")");
}
