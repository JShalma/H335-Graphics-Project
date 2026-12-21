// Print the thermal sensor values (64 numbers for 8 x 8 resolution) to the serial monitor
#include <Wire.h>
#include <Adafruit_AMG88xx.h>

Adafruit_AMG88xx amg;

float pixels[AMG88xx_PIXEL_ARRAY_SIZE];

char outBuffer[512];

const unsigned long SAMPLE_INTERVAL = 100; // 10 Hz
unsigned long lastReading = 0;

void setup() {
    Serial.begin(115200);

    while (!Serial);

    if (!amg.begin()) {
        // Don't send debug messages into the data stream
        while (1);
    }

    delay(100);
}

void loop() {

    if (millis() - lastReading >= SAMPLE_INTERVAL) {

        lastReading = millis();

        // Read all 64 thermal pixels
        amg.readPixels(pixels);

        size_t offset = 0;

        // Format all measurements into one buffer
        for (int i = 0; i < AMG88xx_PIXEL_ARRAY_SIZE; i++) {

            size_t remaining = sizeof(outBuffer) - offset;

            int written = snprintf(
                outBuffer + offset,
                remaining,
                i == AMG88xx_PIXEL_ARRAY_SIZE - 1
                    ? "%.2f"
                    : "%.2f,",
                pixels[i]
            );

            // Prevent buffer overflow
            if (written < 0 || (size_t)written >= remaining) {
                return;
            }

            offset += written;
        }

        // Transmit the completed frame
        Serial.write((uint8_t*)outBuffer, offset);
        Serial.write('\n');
    }
}
