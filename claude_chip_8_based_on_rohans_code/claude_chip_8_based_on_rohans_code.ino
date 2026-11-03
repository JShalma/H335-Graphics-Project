
/*
  CHIP-8 Emulator
  Arduino Nano 33 BLE Sense Rev1
  Adafruit 3.5" HX8357D 8-bit TFT

  Uses custom Adafruit_TFTLCD library.
  Game ROMs + per-game profiles live in roms.h (second tab).

  INPUT: laptop keyboard over the USB cable.
    Run keyboard_input.py on the laptop (close the IDE's Serial Monitor first).
    The laptop's 1234 / QWER / ASDF / ZXCV block = the CHIP-8 16-key keypad.
    Arrow keys + space send game-independent commands (UP/DOWN/LEFT/RIGHT/FIRE),
    which each game's profile turns into the right CHIP-8 key.

  Serial Monitor is NOT required for the game to run.
*/

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_TFTLCD.h>
#include <string.h>
#include "roms.h"

// =====================================
// WHICH GAME TO RUN
// =====================================
// 0 = PONG, 1 = TANK!  (see GAMES[] in roms.h)
// Change and re-upload. A selection menu replaces this later.
const uint8_t ACTIVE_GAME = 0;

const GameProfile* game = &GAMES[ACTIVE_GAME < GAME_COUNT ? ACTIVE_GAME : 0];

// =====================================
// TFT CONFIGURATION
// =====================================

#define LCD_CS A3
#define LCD_CD A2
#define LCD_WR A1
#define LCD_RD A0
#define LCD_RESET -1

#define BLACK 0x0000
#define WHITE 0xFFFF
#define GREEN 0x07E0
#define RED   0xF800
#define YELLOW 0xFFE0
#define DARKGREY 0x4208

Adafruit_TFTLCD tft(
  LCD_CS, LCD_CD, LCD_WR,
  LCD_RD, LCD_RESET
);

// =====================================
// CHIP-8 FONT
// =====================================

const uint8_t fontData[80] = {
  0xF0,0x90,0x90,0x90,0xF0,
  0x20,0x60,0x20,0x20,0x70,
  0xF0,0x10,0xF0,0x80,0xF0,
  0xF0,0x10,0xF0,0x10,0xF0,
  0x90,0x90,0xF0,0x10,0x10,
  0xF0,0x80,0xF0,0x10,0xF0,
  0xF0,0x80,0xF0,0x90,0xF0,
  0xF0,0x10,0x20,0x40,0x40,
  0xF0,0x90,0xF0,0x90,0xF0,
  0xF0,0x90,0xF0,0x10,0xF0,
  0xF0,0x90,0xF0,0x90,0x90,
  0xE0,0x90,0xE0,0x90,0xE0,
  0xF0,0x80,0x80,0x80,0xF0,
  0xE0,0x90,0x90,0x90,0xE0,
  0xF0,0x80,0xF0,0x80,0xF0,
  0xF0,0x80,0xF0,0x80,0x80
};

// =====================================
// CHIP-8 CPU
// =====================================

struct Chip8 {
  uint8_t ram[4096];
  uint8_t v[16];
  uint8_t pixels[64 * 32];
  bool keys[16];

  uint16_t stack[16];
  uint16_t pc;
  uint16_t index;
  uint16_t faultPC;
  uint16_t faultOpcode;

  uint8_t sp, dt, st;
  bool halted;
  uint32_t rng;

  // Quirk switches, copied from the game's profile in reset()
  bool shiftUsesVY;
  bool loadStoreIncrementsI;
  bool wrapSprites;

  void reset(const GameProfile& g) {
    memset(this, 0, sizeof(*this));

    pc = 0x200;
    rng = 0x12345678;

    shiftUsesVY = g.shiftUsesVY;
    loadStoreIncrementsI = g.loadStoreIncrementsI;
    wrapSprites = g.wrapSprites;

    memcpy(ram + 0x50, fontData, sizeof(fontData));

    if (g.romSize > sizeof(ram) - 0x200) {
      fail(0x200, 0);
      return;
    }
    memcpy(ram + 0x200, g.rom, g.romSize);
  }

  void fail(uint16_t address, uint16_t op) {
    halted = true;
    faultPC = address;
    faultOpcode = op;
  }

  void tickTimers() {
    if (dt) --dt;
    if (st) --st;
  }

  void step() {
    if (halted) return;

    if (pc > 4094) {
      fail(pc, 0);
      return;
    }

    const uint16_t address = pc;
    const uint16_t op =
      (uint16_t(ram[pc]) << 8) | ram[pc + 1];

    pc += 2;

    const uint8_t x = (op >> 8) & 15;
    const uint8_t y = (op >> 4) & 15;
    const uint8_t n = op & 15;
    const uint8_t kk = op & 255;
    const uint16_t nnn = op & 0xFFF;

    const uint8_t a = v[x];
    const uint8_t b = v[y];

    switch (op >> 12) {
      case 0:
        if (op == 0x00E0) {
          memset(pixels, 0, sizeof(pixels));
        } else if (op == 0x00EE) {
          if (sp == 0) {
            fail(address, op);
          } else {
            pc = stack[--sp];
          }
        } else {
          fail(address, op);
        }
        break;

      case 1:
        pc = nnn;
        break;

      case 2:
        if (sp >= 16) {
          fail(address, op);
          break;
        }
        stack[sp++] = pc;
        pc = nnn;
        break;

      case 3:
        if (a == kk) pc += 2;
        break;

      case 4:
        if (a != kk) pc += 2;
        break;

      case 5:
        if (n != 0) fail(address, op);
        else if (a == b) pc += 2;
        break;

      case 6:
        v[x] = kk;
        break;

      case 7:
        v[x] = uint8_t(a + kk);
        break;

      case 8:
        switch (n) {
          case 0:
            v[x] = b;
            break;
          case 1:
            v[x] = a | b;
            break;
          case 2:
            v[x] = a & b;
            break;
          case 3:
            v[x] = a ^ b;
            break;
          case 4:
            v[x] = uint8_t(a + b);
            v[15] = (uint16_t(a) + b > 255);
            break;
          case 5:
            v[x] = uint8_t(a - b);
            v[15] = (a >= b);
            break;
          case 6: {
            // Quirk: which register gets shifted
            const uint8_t src = shiftUsesVY ? b : a;
            v[x] = src >> 1;
            v[15] = src & 1;
            break;
          }
          case 7:
            v[x] = uint8_t(b - a);
            v[15] = (b >= a);
            break;
          case 0xE: {
            const uint8_t src = shiftUsesVY ? b : a;
            v[x] = uint8_t(src << 1);
            v[15] = src >> 7;
            break;
          }
          default:
            fail(address, op);
            break;
        }
        break;

      case 9:
        if (n != 0) fail(address, op);
        else if (a != b) pc += 2;
        break;

      case 0xA:
        index = nnn;
        break;

      case 0xB:
        pc = nnn + v[0];
        break;

      case 0xC:
        rng ^= rng << 13;
        rng ^= rng >> 17;
        rng ^= rng << 5;
        v[x] = uint8_t(rng) & kk;
        break;

      case 0xD: {
        if (uint32_t(index) + n > sizeof(ram)) {
          fail(address, op);
          break;
        }

        if (n == 0) {
          fail(address, op);
          break;
        }

        const uint8_t sx = a & 63;
        const uint8_t sy = b & 31;
        v[15] = 0;

        for (uint8_t row = 0; row < n; ++row) {
          uint8_t py = sy + row;
          if (py >= 32) {
            if (!wrapSprites) break;   // clip at bottom edge
            py -= 32;                  // or wrap to the top
          }

          const uint8_t sprite = ram[index + row];

          for (uint8_t col = 0; col < 8; ++col) {
            uint8_t px = sx + col;
            if (px >= 64) {
              if (!wrapSprites) break; // clip at right edge
              px -= 64;                // or wrap to the left
            }

            if (!(sprite & (0x80 >> col))) continue;

            uint8_t &p = pixels[py * 64 + px];
            v[15] |= p;
            p ^= 1;
          }
        }
        break;
      }

      case 0xE:
        if (kk == 0x9E) {
          if (a < 16 && keys[a]) pc += 2;
        } else if (kk == 0xA1) {
          if (a >= 16 || !keys[a]) pc += 2;
        } else {
          fail(address, op);
        }
        break;

      case 0xF:
        switch (kk) {
          case 0x07:
            v[x] = dt;
            break;

          case 0x0A: {
            bool found = false;
            for (uint8_t k = 0; k < 16; ++k) {
              if (keys[k]) {
                v[x] = k;
                found = true;
                break;
              }
            }
            if (!found) pc = address;
            break;
          }

          case 0x15:
            dt = a;
            break;

          case 0x18:
            st = a;
            break;

          case 0x1E:
            index = (index + a) & 0xFFF;
            break;

          case 0x29:
            index = 0x50 + (a & 15) * 5;
            break;

          case 0x33:
            if (index > 4093) {
              fail(address, op);
              break;
            }
            ram[index] = a / 100;
            ram[index + 1] = (a / 10) % 10;
            ram[index + 2] = a % 10;
            break;

          case 0x55:
          case 0x65:
            if (uint32_t(index) + x >= sizeof(ram)) {
              fail(address, op);
              break;
            }
            for (uint8_t r = 0; r <= x; ++r) {
              if (kk == 0x55)
                ram[index + r] = v[r];
              else
                v[r] = ram[index + r];
            }
            // Quirk: does I move past the registers it just saved/loaded?
            if (loadStoreIncrementsI)
              index = (index + x + 1) & 0xFFF;
            break;

          default:
            fail(address, op);
            break;
        }
        break;

      default:
        fail(address, op);
        break;
    }
  }
};

// =====================================
// GLOBAL EMULATOR STATE
// =====================================

Chip8 chip;
uint8_t shown[64 * 32];

int16_t scale;
int16_t leftEdge;
int16_t topEdge;

uint32_t lastUs;
uint32_t timerPhase;

bool faultShown = false;

// =====================================
// LAPTOP KEYBOARD INPUT (USB serial)
// =====================================
//
// keyboard_input.py sends one line about 30 times a second, listing
// EVERYTHING currently held down, then a newline:
//     "1q\n"  -> laptop keys 1 and Q are held
//     "U\n"   -> the UP command is held (arrow key)
//     "\n"    -> nothing is held
//
// lowercase letters / digits = raw keypad keys (layout below)
// uppercase U D L R F        = commands; the game's profile picks the key
//
// Sending the whole state every time (instead of "pressed"/"released"
// events) means a lost byte or unplugged cable can never leave a key
// stuck down: if no line arrives for INPUT_TIMEOUT_MS, all keys release.
// The gesture board will later use this exact same format.

// Index = CHIP-8 key 0x0..0xF, value = laptop key that presses it.
//   CHIP-8 keypad      Laptop
//   1 2 3 C            1 2 3 4
//   4 5 6 D            q w e r
//   7 8 9 E            a s d f
//   A 0 B F            z x c v
const char KEYBOARD_LAYOUT[] = "x123qweasdzc4rfv";

// Index = Command (CMD_UP, CMD_DOWN, ...), value = letter sent for it
const char COMMAND_LETTERS[] = "UDLRF";

const uint32_t INPUT_TIMEOUT_MS = 300;
uint32_t lastInputMs = 0;

// Returns which CHIP-8 key a received character presses, or -1.
int8_t chip8KeyForChar(char c) {
  if (c == '\0') return -1;

  const char* p = strchr(KEYBOARD_LAYOUT, c);
  if (p) return p - KEYBOARD_LAYOUT;

  p = strchr(COMMAND_LETTERS, c);
  if (p) return game->commandKey[p - COMMAND_LETTERS];  // may be NO_KEY

  return -1;
}

void readKeyboardInput() {
  static bool pending[16];   // keys collected for the line being received

  while (Serial.available() > 0) {
    char c = Serial.read();

    if (c == '\n') {
      // Line complete: it becomes the new keypad state
      memcpy(chip.keys, pending, sizeof(chip.keys));
      memset(pending, 0, sizeof(pending));
      lastInputMs = millis();
    } else {
      int8_t k = chip8KeyForChar(c);
      if (k >= 0 && k < 16) pending[k] = true;
    }
  }

  // Laptop script closed / cable unplugged: release everything
  if (millis() - lastInputMs > INPUT_TIMEOUT_MS) {
    memset(chip.keys, 0, sizeof(chip.keys));
  }
}

// Small 4x4 keypad in the top-right corner that lights up the
// CHIP-8 keys currently held, so you can SEE input arriving.
const uint8_t KEYPAD_ORDER[16] = {
  0x1, 0x2, 0x3, 0xC,
  0x4, 0x5, 0x6, 0xD,
  0x7, 0x8, 0x9, 0xE,
  0xA, 0x0, 0xB, 0xF
};

void drawKeypadIndicator(bool force) {
  static bool drawn[16];

  for (uint8_t i = 0; i < 16; ++i) {
    const uint8_t k = KEYPAD_ORDER[i];
    if (!force && drawn[k] == chip.keys[k]) continue;
    drawn[k] = chip.keys[k];

    const int16_t px = tft.width() - 60 + (i % 4) * 8;
    const int16_t py = 6 + (i / 4) * 8;
    tft.fillRect(px, py, 6, 6, chip.keys[k] ? GREEN : DARKGREY);
  }
}

// =====================================
// TFT RENDERING
// =====================================

void renderChip8() {
  for (uint8_t y = 0; y < 32; ++y) {
    uint8_t x = 0;

    while (x < 64) {
      uint16_t pos = y * 64 + x;

      if (shown[pos] == chip.pixels[pos]) {
        ++x;
        continue;
      }

      uint8_t color = chip.pixels[pos];
      uint8_t start = x;

      do {
        shown[y * 64 + x] = color;
        ++x;
      } while (
        x < 64 &&
        chip.pixels[y * 64 + x] == color &&
        shown[y * 64 + x] != color
      );

      tft.fillRect(
        leftEdge + start * scale,
        topEdge + y * scale,
        (x - start) * scale,
        scale,
        color ? WHITE : BLACK
      );
    }
  }
}

// =====================================
// ARDUINO SETUP
// =====================================

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);

  // USB serial for laptop keyboard input.
  // Do NOT add while(!Serial) here: the game must run without a laptop.
  Serial.begin(115200);

  // TFT initialization
  tft.reset();
  tft.begin(0x8357);

  tft.setRotation(1);
  tft.fillScreen(BLACK);

  tft.setTextColor(GREEN);
  tft.setTextSize(2);
  tft.setCursor(8, 8);
  tft.print("CHIP-8 ");
  tft.print(game->name);

  scale = tft.width() / 64;

  int16_t verticalScale =
    (tft.height() - 64) / 32;

  if (verticalScale < scale)
    scale = verticalScale;

  if (scale < 1)
    scale = 1;

  leftEdge =
    (tft.width() - 64 * scale) / 2;

  topEdge =
    (tft.height() - 32 * scale) / 2;

  // Initialize emulator and load the selected game
  chip.reset(*game);
  memset(shown, 0, sizeof(shown));

  tft.setTextSize(1);
  tft.setCursor(8, tft.height() - 16);
  tft.print(game->controls);

  drawKeypadIndicator(true);

  lastUs = micros();
  timerPhase = 0;

  digitalWrite(LED_BUILTIN, LOW);
}

// =====================================
// ARDUINO MAIN LOOP
// =====================================

void loop() {
  readKeyboardInput();

  uint32_t now = micros();
  uint32_t elapsed = now - lastUs;
  lastUs = now;

  // Prevent excessive catch-up
  if (elapsed > 250000)
    elapsed = 250000;

  timerPhase += elapsed * 60;

  bool frame = false;

  while (timerPhase >= 1000000) {
    timerPhase -= 1000000;

    chip.tickTimers();

    // Game speed comes from its profile (instructions per 1/60 s)
    for (uint16_t i = 0;
         i < game->instrPerFrame && !chip.halted;
         ++i) {
      chip.step();
    }

    frame = true;
  }

  if (frame) {
    renderChip8();
    drawKeypadIndicator(false);

    static bool soundWasOn = false;
    bool soundOn = chip.st != 0;

    if (soundOn != soundWasOn) {
      tft.fillRect(
        tft.width() - 12,
        8, 6, 6,
        soundOn ? YELLOW : BLACK
      );
      soundWasOn = soundOn;
    }
  }

  // Show CPU faults directly on TFT
  if (chip.halted && !faultShown) {
    faultShown = true;

    tft.fillRect(
      0,
      tft.height() - 24,
      tft.width(),
      24,
      BLACK
    );

    tft.setTextColor(RED);
    tft.setTextSize(1);
    tft.setCursor(8, tft.height() - 16);

    tft.print("CPU STOP @ ");
    tft.print(chip.faultPC, HEX);

    tft.print(" OP ");
    tft.print(chip.faultOpcode, HEX);
  }

  // LED heartbeat
  static unsigned long lastBlink = 0;
  static bool ledState = false;

  if (millis() - lastBlink >= 500) {
    lastBlink = millis();
    ledState = !ledState;
    digitalWrite(LED_BUILTIN, ledState);
  }

  delay(1);
}
