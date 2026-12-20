# H335-Graphics-Project
Take retro gaming to the next level by playing the classics without touching a controller!
With these Arduino programs, you can connect a heat sensor to an Adafruit TFTLCD screen and use your hand gestures to play the
games you know and love!

This project uses an Adafruit TFTLCD screen, an Adafruit heat sensor, and a TinyML model, all wired together through I2C. The heat sensor receives input from hand gestures, and it gets parsed through a machine learning algorithm to determine if it is a palm, a peace sign, a horizontal finger, or a vertical finger. That determination gets transferred to another Arduino microcontroller for use with a CHIP-8 key input (which varies between games and is determined by each game's game profile).
