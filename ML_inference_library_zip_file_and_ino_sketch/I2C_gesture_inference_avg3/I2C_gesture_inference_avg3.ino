//
// I2C_gesture_inference_avg3.ino
// 12.6.26 - AI Assistance with Claude
// Added probability averaging over the last 3 predictions
//
// What this sketch does:
//  1. Reads the thermal sensor every 100 ms and keeps the last 3 frames (for ML training, used a 300 ms window as one input)
//  2. Runs the Edge Impulse model on those 3 frames, results in a score (0.0 to 1.0) for each of the 5 classes
//  3. Stores the scores from the last 3 predictions and AVERAGES them, class by class
//  4. Picks the class with the best AVERAGED score. If that score is high enough, it is the gesture;
//     otherwise the gesture is IDLE (the safe "do nothing" default)
//  5. Sends the gesture as ONE BYTE over I2C to the graphics board (address 0x08), every 100 ms.
//
// Averaging was intended to mitigate the risk of false stray predictions

#include <Wire.h>
#include <Adafruit_AMG88xx.h>
#include <H335_Thermal_Gesture_Detect_inferencing.h>

Adafruit_AMG88xx amg;

const int PIXELS = EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME;      // 64 pixels per frame
const unsigned long FRAME_MS = 100;                          // 10 frames per second


// Averaging settings
const int AVG_WINDOW = 3;                // how many predictions to average 
const float AVG_CONFIDENCE_MIN = 0.5f;   // the AVERAGED best score must reach this to count as a gesture


// Live heatmap support. When true, every frame the sketch ALSO prints the 64 sensor values as one line
// of comma-separated numbers (the same format as thermalCamera.ino) so the Python heatmap script can
// read them from the COM port while the game is running. The other printed lines (raw=..., avg=...)
// are text, which the heatmap script ignores. Set to false to print only the status lines.
const bool PRINT_HEATMAP_FRAME = true;


// I2C link to the graphics board (unchanged). This board is the I2C CONTROLLER; the graphics board
// is a TARGET at this address. 0x69 is the thermal sensor, so 0x08 does not clash.
const uint8_t GRAPHICS_I2C_ADDR = 0x08;

// Gesture codes sent over I2C. SHARED CONTRACT: the graphics board must use these same numbers.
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

// Memory of the last AVG_WINDOW predictions.
// history[row][class] = the score the model gave that class in one prediction.
// When full, the newest prediction overwrites the oldest one.
static float history[AVG_WINDOW][EI_CLASSIFIER_LABEL_COUNT];
static int historyNext = 0;    // which row the NEXT prediction is written to
static int historyCount = 0;   // how many rows hold real data so far (0 up to AVG_WINDOW)

// Convert a model label (the exact names from Edge Impulse Studio) to a gesture code
HAND_GESTURES gestureFromLabel(const char* label) {
  if (strcmp(label, "palm") == 0)        return PALM;
  if (strcmp(label, "finger_up") == 0)   return FINGER_UP;
  if (strcmp(label, "finger_side") == 0) return FINGER_SIDE;
  if (strcmp(label, "peace_sign") == 0)  return PEACE;  
  return IDLE;                                        
}

// Send one byte (the gesture code) to the graphics board
void sendGesture(HAND_GESTURES gesture) {
  Wire.beginTransmission(GRAPHICS_I2C_ADDR);
  Wire.write((uint8_t)gesture);
  uint8_t error = Wire.endTransmission();  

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
  while (!Serial);                    

  // amg.begin() also starts the I2C bus (Wire), so no separate Wire.begin() is needed here.
  if (!amg.begin(0x69)) {                // 0x69 = default address of the Adafruit thermal sensor
    Serial.println("Sensor not found - check wiring");
    while (1);
  }
  delay(100);
  Serial.println("Ready. Hold a pose above the sensor.");
}

void loop() {
  if (millis() - lastFrame < FRAME_MS) return;
  lastFrame = millis();

  // Slide the window: drop the oldest frame, put the newest frame at the end
  memmove(features, features + PIXELS,
          sizeof(float) * (EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE - PIXELS));
  amg.readPixels(features + EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE - PIXELS);

  // Print the newest frame (the last 64 numbers of the window) as one CSV line for the heatmap script, if PRINT_HEATMAP_FRAME set to true
  if (PRINT_HEATMAP_FRAME) {
    for (int i = 0; i < PIXELS; i++) {
      Serial.print(features[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE - PIXELS + i], 2);
      if (i < PIXELS - 1) Serial.print(",");
    }
    Serial.println();
  }

  // Wait until we have a full window (3 frames)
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


  // remember this prediction's scores (overwrites oldest row if buffer is full)
  for (int i = 0; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
    history[historyNext][i] = result.classification[i].value;
  }
  historyNext = (historyNext + 1) % AVG_WINDOW; // wrap around
  if (historyCount < AVG_WINDOW) historyCount++;

  // What the model predicted for THIS one time on its own (kept only for printing purposes)
  int rawBest = 0;
  for (int i = 1; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
    if (result.classification[i].value > result.classification[rawBest].value) rawBest = i;
  }


  // Average each class's score over remembered predictions
  // Until buffer holds AVG_WINDOW predictions, we don't have full vote yet, so just send IDLE
  float avg[EI_CLASSIFIER_LABEL_COUNT];
  for (int c = 0; c < EI_CLASSIFIER_LABEL_COUNT; c++) {
    float sum = 0;
    for (int r = 0; r < AVG_WINDOW; r++) sum += history[r][c];
    avg[c] = sum / AVG_WINDOW;
  }
  bool bufferFull = (historyCount >= AVG_WINDOW);


  // pick the class with the best AVERAGED score; it counts only if it beats the threshold
  int best = 0;
  for (int i = 1; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
    if (avg[i] > avg[best]) best = i;
  }
  bool confident = bufferFull && (avg[best] >= AVG_CONFIDENCE_MIN);
  const char* label = ei_classifier_inferencing_categories[best];
  HAND_GESTURES gesture = confident ? gestureFromLabel(label) : IDLE;

  // One line: raw guess this time, the averaged winner, the averaged scores, then the code sent.
  Serial.print("raw=");
  Serial.print(ei_classifier_inferencing_categories[rawBest]);
  Serial.print("  avg=");
  Serial.print(confident ? label : "uncertain");
  Serial.print("   (");
  for (int i = 0; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
    Serial.print(ei_classifier_inferencing_categories[i]);
    Serial.print("=");
    Serial.print(avg[i], 2);
    if (i < EI_CLASSIFIER_LABEL_COUNT - 1) Serial.print(" ");
  }
  Serial.print(")  -> I2C code ");
  Serial.println((int)gesture);

  // Send the voted gesture every 100 ms (a heartbeat, so the graphics side can release on a timeout).
  sendGesture(gesture);
}
