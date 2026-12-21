# The GameGesture 3000
Take retro gaming to the next level by playing the classics without touching a controller!
With these Arduino programs, you can connect a heat sensor to an Adafruit TFTLCD screen and use your hand gestures to play the
games you know and love!

This project uses an Adafruit TFTLCD screen, an Adafruit heat sensor, and a TinyML model, all wired together through I2C. The heat sensor receives input from hand gestures, and it gets parsed through a machine learning algorithm to determine if it is a palm, a peace sign, a horizontal finger, or a vertical finger. That determination gets transferred to another Arduino microcontroller for use with a CHIP-8 key input (which varies between games and is determined by each game's game profile).

# Wiring Instructions
To wire up the Adafruit TFTLCD screen and the Arduino Nano 33 BLE together **(for the graphics)**:

- Connect D3, D4, D5, D6, and D7 from the Arduino Nano to D3, D4, D5, D6, and D7 on the screen, respectively.
- Connect D8 and D9 from the Arduino Nano to D0 and D1 on the screen, respectively.
- Connect one RST pin from the Arduino Nano to the RST pin on the screen.
- Connect the A0 pin from the Arduino Nano to the screen's RD pin.
- Connect the A1 pin from the Arduino Nano to the screen's WR pin.
- Connect the A2 pin from the Arduino Nano to the screen's C/D pin.
- Connect the A3 pin from the Arduino Nano to the screen's CS pin.
- Connect a 3.3-volt pin from the Arduino Nano to a power rail's positive end. Then make an adjacent connection from it to the screen's VIN pin.
- Connect a ground pin from the Arduino Nano to a power rail's negative end. Then make an adjacent connection from it to the screen's ground pin.


To wire up the second Arduino Nano 33 BLE **(for the ML model)** to the graphics Arduino Nano 33 BLE:

- Connect both A4 pins together and the A5 pins together.
- Connect a ground pin from one Arduino Nano to the other's ground pin.

To wire up the ML Model Arduino Nano 33 BLE to the Adafruit Thermal Monitor:

- Connect the A4 pin from the Arduino Nano to the thermal monitor's SDA pin.
- Connect the A5 pin from the Arduino Nano to the thermal monitor's SCL pin.
- Connect the Arduino Nano's 5-volt pin to a power rail's positive end. Then make an adjacent connection from it to the thermal monitor's VIN pin.
- Connect a ground pin from the Arduino Nano to a power rail's negative end. Then make an adjacent connection from it to the thermal monitor's ground pin.

# Code to Upload

On the graphics microcontroller (the one wired to the LCD screen), upload `chip8-Alan.ino` located in `src/chip8-Alan/`.

On the ML microcontroller (the one wired to the thermal sensor), upload `I2C_gesture_inference_avg3.ino` located in `ML_inference_library_zip_file_and_ino_sketch/I2C_gesture_inference_avg3/`

NOTE: For the ML sketch file to compile, the model library needs to be added in the Arduino IDE. In the Arduino IDE, select **Sketch > Include Library > Add .ZIP library...**. In the file menu, select `Edge_Impulse_ML_Model_Arduino_Library.zip` from this repository.

The first compile will take a little while.

If you want to visualize the heatmap and prediction scores, then power the ML board via a laptop. On the laptop, run the Python script `liveHeatmapWithPrediction.py`, located in  `Live_Heatmap_Python_Code/`. Ensure that no other program is using the serial port before running this Python script. 
