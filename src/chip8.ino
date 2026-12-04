
/*
  CHIP-8 Tron Emulator - Debug Build
  Arduino Nano 33 BLE Sense Rev1
  Adafruit 3.5" HX8357D 8-bit TFT

  Uses custom Adafruit_TFTLCD library.
  Tron ROM embedded directly in this file.

  USB Serial input:
    +w = key down
    -w = key up

  Prints debug information once per second.
*/

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_TFTLCD.h>
#include <string.h>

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
#define RED 0xF800
#define YELLOW 0xFFE0

Adafruit_TFTLCD tft(
  LCD_CS, LCD_CD, LCD_WR,
  LCD_RD, LCD_RESET
);

// =====================================
// EMBEDDED TRON ROM
// =====================================

const uint8_t demoROM[] = {
  0xA2, 0xB4, 0x23, 0xE6, 0x22, 0xB6, 0x70, 0x01, 0xD0, 0x11, 0x30, 0x25,
  0x12, 0x06, 0x71, 0xFF, 0xD0, 0x11, 0x60, 0x1A, 0xD0, 0x11, 0x60, 0x25,
  0x31, 0x00, 0x12, 0x0E, 0xC4, 0x70, 0x44, 0x70, 0x12, 0x1C, 0xC3, 0x03,
  0x60, 0x1E, 0x61, 0x03, 0x22, 0x5C, 0xF5, 0x15, 0xD0, 0x14, 0x3F, 0x01,
  0x12, 0x3C, 0xD0, 0x14, 0x71, 0xFF, 0xD0, 0x14, 0x23, 0x40, 0x12, 0x1C,
  0xE7, 0xA1, 0x22, 0x72, 0xE8, 0xA1, 0x22, 0x84, 0xE9, 0xA1, 0x22, 0x96,
  0xE2, 0x9E, 0x12, 0x50, 0x66, 0x00, 0xF6, 0x15, 0xF6, 0x07, 0x36, 0x00,
  0x12, 0x3C, 0xD0, 0x14, 0x71, 0x01, 0x12, 0x2A, 0xA2, 0xC4, 0xF4, 0x1E,
  0x66, 0x00, 0x43, 0x01, 0x66, 0x04, 0x43, 0x02, 0x66, 0x08, 0x43, 0x03,
  0x66, 0x0C, 0xF6, 0x1E, 0x00, 0xEE, 0xD0, 0x14, 0x70, 0xFF, 0x23, 0x34,
  0x3F, 0x01, 0x00, 0xEE, 0xD0, 0x14, 0x70, 0x01, 0x23, 0x34, 0x00, 0xEE,
  0xD0, 0x14, 0x70, 0x01, 0x23, 0x34, 0x3F, 0x01, 0x00, 0xEE, 0xD0, 0x14,
  0x70, 0xFF, 0x23, 0x34, 0x00, 0xEE, 0xD0, 0x14, 0x73, 0x01, 0x43, 0x04,
  0x63, 0x00, 0x22, 0x5C, 0x23, 0x34, 0x3F, 0x01, 0x00, 0xEE, 0xD0, 0x14,
  0x73, 0xFF, 0x43, 0xFF, 0x63, 0x03, 0x22, 0x5C, 0x23, 0x34, 0x00, 0xEE,
  0x80, 0x00, 0x67, 0x05, 0x68, 0x06, 0x69, 0x04, 0x61, 0x1F, 0x65, 0x10,
  0x62, 0x07, 0x00, 0xEE, 0x40, 0xE0, 0x00, 0x00, 0x40, 0xC0, 0x40, 0x00,
  0x00, 0xE0, 0x40, 0x00, 0x40, 0x60, 0x40, 0x00, 0x40, 0x40, 0x60, 0x00,
  0x20, 0xE0, 0x00, 0x00, 0xC0, 0x40, 0x40, 0x00, 0x00, 0xE0, 0x80, 0x00,
  0x40, 0x40, 0xC0, 0x00, 0x00, 0xE0, 0x20, 0x00, 0x60, 0x40, 0x40, 0x00,
  0x80, 0xE0, 0x00, 0x00, 0x40, 0xC0, 0x80, 0x00, 0xC0, 0x60, 0x00, 0x00,
  0x40, 0xC0, 0x80, 0x00, 0xC0, 0x60, 0x00, 0x00, 0x80, 0xC0, 0x40, 0x00,
  0x00, 0x60, 0xC0, 0x00, 0x80, 0xC0, 0x40, 0x00, 0x00, 0x60, 0xC0, 0x00,
  0xC0, 0xC0, 0x00, 0x00, 0xC0, 0xC0, 0x00, 0x00, 0xC0, 0xC0, 0x00, 0x00,
  0xC0, 0xC0, 0x00, 0x00, 0x40, 0x40, 0x40, 0x40, 0x00, 0xF0, 0x00, 0x00,
  0x40, 0x40, 0x40, 0x40, 0x00, 0xF0, 0x00, 0x00, 0xD0, 0x14, 0x66, 0x35,
  0x76, 0xFF, 0x36, 0x00, 0x13, 0x38, 0x00, 0xEE, 0xA2, 0xB4, 0x8C, 0x10,
  0x3C, 0x1E, 0x7C, 0x01, 0x3C, 0x1E, 0x7C, 0x01, 0x3C, 0x1E, 0x7C, 0x01,
  0x23, 0x5E, 0x4B, 0x0A, 0x23, 0x72, 0x91, 0xC0, 0x00, 0xEE, 0x71, 0x01,
  0x13, 0x50, 0x60, 0x1B, 0x6B, 0x00, 0xD0, 0x11, 0x3F, 0x00, 0x7B, 0x01,
  0xD0, 0x11, 0x70, 0x01, 0x30, 0x25, 0x13, 0x62, 0x00, 0xEE, 0x60, 0x1B,
  0xD0, 0x11, 0x70, 0x01, 0x30, 0x25, 0x13, 0x74, 0x8E, 0x10, 0x8D, 0xE0,
  0x7E, 0xFF, 0x60, 0x1B, 0x6B, 0x00, 0xD0, 0xE1, 0x3F, 0x00, 0x13, 0x90,
  0xD0, 0xE1, 0x13, 0x94, 0xD0, 0xD1, 0x7B, 0x01, 0x70, 0x01, 0x30, 0x25,
  0x13, 0x86, 0x4B, 0x00, 0x13, 0xA6, 0x7D, 0xFF, 0x7E, 0xFF, 0x3D, 0x01,
  0x13, 0x82, 0x23, 0xC0, 0x3F, 0x01, 0x23, 0xC0, 0x7A, 0x01, 0x23, 0xC0,
  0x80, 0xA0, 0x6D, 0x07, 0x80, 0xD2, 0x40, 0x04, 0x75, 0xFE, 0x45, 0x02,
  0x65, 0x04, 0x00, 0xEE, 0xA7, 0x00, 0xF2, 0x55, 0xA8, 0x04, 0xFA, 0x33,
  0xF2, 0x65, 0xF0, 0x29, 0x6D, 0x32, 0x6E, 0x00, 0xDD, 0xE5, 0x7D, 0x05,
  0xF1, 0x29, 0xDD, 0xE5, 0x7D, 0x05, 0xF2, 0x29, 0xDD, 0xE5, 0xA7, 0x00,
  0xF2, 0x65, 0xA2, 0xB4, 0x00, 0xEE, 0x6A, 0x00, 0x60, 0x19, 0x00, 0xEE,
  0x37, 0x23,
};

// =====================================
// DEBUG COUNTERS
// =====================================

uint32_t instructionCount = 0;
uint32_t drawCount = 0;
uint32_t collisionCount = 0;
uint32_t clearCount = 0;
uint32_t keyCheckCount = 0;
uint32_t pressedKeyCheckCount = 0;
uint32_t changesCount = 0;
uint32_t renderRects = 0;
uint32_t renderPixels = 0;
uint32_t renderUsMax = 0;

uint32_t loop27ACount = 0;
uint32_t loop280Count = 0;
uint32_t titleLoopCount = 0;
uint32_t gameOverCount = 0;

uint32_t inputMessages = 0;
uint32_t invalidMessages = 0;

uint16_t lastExecutedPC = 0;
uint16_t lastExecutedOp = 0;
uint16_t lastKeyCheckPC = 0;

uint8_t lastKeyCheckCode = 0;
uint8_t lastKeyCheckDown = 0;

uint32_t startMs = 0;

// =====================================
// CHIP-8 FONT
// =====================================

const uint8_t fontData[80] = {
  0xF0,0x90,0x90,0x90,0xF0,
  0x20,0x60,0x20,0x20,0x70,
  0xF0,0x10,0xF0,0x80,0xF0,
  0xF0,0x10,0xF0,0x10,0xF0,
  0x90,0x90,0xF0,0x10,0x10,
  0xF0,0x80,0xF0,0x90,0xF0,
  0xF0,0x10,0x20,0x40,0x40,
  0xF0,0x90,0xF0,0x90,0xF0,
  0xF0,0x90,0xF0,0x10,0xF0,
  0xF0,0x90,0xF0,0x90,0x90,
  0xE0,0x90,0xE0,0x90,0xE0,
  0xF0,0x80,0x80,0x80,0xF0,
  0xE0,0x90,0xE0,0x90,0xE0,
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

  void reset() {
    memset(this, 0, sizeof(*this));

    pc = 0x200;
    rng = 0x12345678;

    memcpy(ram + 0x50, fontData, sizeof(fontData));

    static_assert(
      sizeof(demoROM) <= 4096 - 0x200,
      "ROM too large"
    );

    memcpy(ram + 0x200, demoROM, sizeof(demoROM));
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
          ++clearCount;
        }
        else if (op == 0x00EE) {
          if (sp == 0) {
            fail(address, op);
          } else {
            pc = stack[--sp];
          }
        }
        else {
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

          case 6:
            v[x] = a >> 1;
            v[15] = a & 1;
            break;

          case 7:
            v[x] = uint8_t(b - a);
            v[15] = (b >= a);
            break;

          case 0xE:
            v[x] = uint8_t(a << 1);
            v[15] = a >> 7;
            break;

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

        ++drawCount;

        const uint8_t sx = a & 63;
        const uint8_t sy = b & 31;

        v[15] = 0;

        for (uint8_t row = 0;
             row < n && sy + row < 32;
             ++row) {

          const uint8_t sprite = ram[index + row];

          for (uint8_t col = 0;
               col < 8 && sx + col < 64;
               ++col) {

            if (!(sprite & (0x80 >> col)))
              continue;

            uint16_t pos =
              (sy + row) * 64 + sx + col;

            uint8_t &p = pixels[pos];

            v[15] |= p;
            p ^= 1;
            ++changesCount;
          }
        }

        if (v[15])
          ++collisionCount;

        break;
      }

      case 0xE:
        if (kk == 0x9E || kk == 0xA1) {
          ++keyCheckCount;

          lastKeyCheckPC = address;
          lastKeyCheckCode = a;
          lastKeyCheckDown =
            (a < 16 && keys[a]);

          if (lastKeyCheckDown)
            ++pressedKeyCheckCount;
        }

        if (kk == 0x9E) {
          if (a < 16 && keys[a])
            pc += 2;
        }
        else if (kk == 0xA1) {
          if (a >= 16 || !keys[a])
            pc += 2;
        }
        else {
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

            if (!found)
              pc = address;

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

      ++renderRects;
      renderPixels += (x - start) * scale * scale;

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
  Serial.begin(115200);

  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);

  tft.reset();
  tft.begin(0x8357);

  tft.setRotation(1);
  tft.fillScreen(BLACK);

  tft.setTextColor(GREEN);
  tft.setTextSize(2);
  tft.setCursor(8, 8);
  tft.print("CHIP-8 TRON DEBUG");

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

  chip.reset();
  memset(shown, 0, sizeof(shown));

  tft.setTextSize(1);
  tft.setCursor(8, tft.height() - 16);
  tft.print("Tron | Mac keyboard USB Serial");

  lastUs = micros();
  timerPhase = 0;
  startMs = millis();

  Serial.println(
    "[BOOT] TRON debug ready. Send +f/-f or +b/-b to start."
  );

  digitalWrite(LED_BUILTIN, LOW);
}

// =====================================
// USB SERIAL KEYBOARD INPUT
// =====================================

void updateKeys() {
  while (Serial.available() >= 2) {
    const char action = char(Serial.read());
    const char input = char(Serial.read());

    int key = -1;

    switch (input) {
        case 'w': key = 4; break; // Rotate
        case 's': key = 7; break; // Accelerate
        case 'a': key = 5; break; // Left
        case 'd': key = 6; break; // Right
    }

    if (key >= 0 &&
        (action == '+' || action == '-')) {

      chip.keys[key] = (action == '+');
      ++inputMessages;

      Serial.print("[KEY] ");
      Serial.print(action);
      Serial.print(input);

      Serial.print(" -> CHIP8 0x");
      Serial.print(key, HEX);

      Serial.print(" state=");
      Serial.println(chip.keys[key]);
    }
    else {
      ++invalidMessages;

      Serial.print("[BAD INPUT] bytes=");
      Serial.print(uint8_t(action), HEX);
      Serial.print(" ");
      Serial.println(uint8_t(input), HEX);
    }
  }
}

// =====================================
// DEBUG HELPERS
// =====================================

uint16_t activeKeys() {
  uint16_t bits = 0;

  for (uint8_t k = 0; k < 16; ++k) {
    if (chip.keys[k]) {
      bits |= (uint16_t(1) << k);
    }
  }

  return bits;
}

// Prints diagnostics once per second.
// Values ending in /s represent per-second changes.

void printDebug() {
  static uint32_t oldInstr = 0;
  static uint32_t oldDraw = 0;
  static uint32_t oldChanges = 0;
  static uint32_t oldRects = 0;
  static uint32_t oldChecks = 0;
  static uint32_t oldDown = 0;
  static uint32_t oldLoop = 0;
  static uint32_t oldGameOver = 0;
  static uint32_t oldCollision = 0;
  static uint32_t oldClears = 0;

  uint16_t lit = 0;

  for (uint16_t i = 0; i < 64 * 32; ++i) {
    lit += (chip.pixels[i] != 0);
  }

  Serial.print("[CPU] PC=");
  Serial.print(chip.pc, HEX);

  Serial.print(" prev=");
  Serial.print(lastExecutedPC, HEX);
  Serial.print(":");
  Serial.print(lastExecutedOp, HEX);

  Serial.print(" halted=");
  Serial.print(chip.halted);

  Serial.print(" ips=");
  Serial.print(instructionCount - oldInstr);

  Serial.print(" DT=");
  Serial.print(chip.dt);

  Serial.print(" ST=");
  Serial.print(chip.st);

  Serial.print(" V0=");
  Serial.print(chip.v[0], HEX);

  Serial.print(" VF=");
  Serial.print(chip.v[15]);

  Serial.print(" keys=");
  Serial.println(activeKeys(), HEX);

  Serial.print("[GAME] checks/s=");
  Serial.print(keyCheckCount - oldChecks);

  Serial.print(" down/s=");
  Serial.print(pressedKeyCheckCount - oldDown);

  Serial.print(" lastCheckPC=");
  Serial.print(lastKeyCheckPC, HEX);

  Serial.print(" key=");
  Serial.print(lastKeyCheckCode, HEX);

  Serial.print(" pressed=");
  Serial.print(lastKeyCheckDown);

  Serial.print(" loop280/s=");
  Serial.print(loop280Count - oldLoop);

  Serial.print(" gameOver/s=");
  Serial.println(gameOverCount - oldGameOver);

  Serial.print("[VIDEO] draws/s=");
  Serial.print(drawCount - oldDraw);

  Serial.print(" pixelsToggled/s=");
  Serial.print(changesCount - oldChanges);

  Serial.print(" collisions/s=");
  Serial.print(collisionCount - oldCollision);

  Serial.print(" clears/s=");
  Serial.print(clearCount - oldClears);

  Serial.print(" lit=");
  Serial.print(lit);

  Serial.print(" rects/s=");
  Serial.print(renderRects - oldRects);

  Serial.print(" maxRenderUs=");
  Serial.println(renderUsMax);

  if (chip.halted) {
    Serial.print("[FAULT] PC=");
    Serial.print(chip.faultPC, HEX);

    Serial.print(" opcode=");
    Serial.println(chip.faultOpcode, HEX);
  }

  oldInstr = instructionCount;
  oldDraw = drawCount;
  oldChanges = changesCount;
  oldRects = renderRects;
  oldChecks = keyCheckCount;
  oldDown = pressedKeyCheckCount;
  oldLoop = loop280Count;
  oldGameOver = gameOverCount;
  oldCollision = collisionCount;
  oldClears = clearCount;

  renderUsMax = 0;
}

// =====================================
// ARDUINO MAIN LOOP
// =====================================

void loop() {
  // Read keyboard input first.
  updateKeys();

  uint32_t now = micros();
  uint32_t elapsed = now - lastUs;
  lastUs = now;

  // Prevent excessive catch-up.
  if (elapsed > 250000)
    elapsed = 250000;

  timerPhase += elapsed * 60;

  bool frame = false;

  while (timerPhase >= 1000000) {
    timerPhase -= 1000000;

    chip.tickTimers();

    // About 600 CHIP-8 instructions per second.
    for (uint8_t i = 0;
         i < 10 && !chip.halted;
         ++i) {

      lastExecutedPC = chip.pc;

      if (chip.pc <= 4094) {
        lastExecutedOp =
          (uint16_t(chip.ram[chip.pc]) << 8)
          | chip.ram[chip.pc + 1];
      }

      if (chip.pc == 0x280)
        ++loop280Count;

      if (chip.pc == 0x2D0 ||
          chip.pc == 0x2DA)
        ++gameOverCount;

      if (chip.pc == 0x22C)
        ++titleLoopCount;

      if (chip.pc == 0x27A)
        ++loop27ACount;

      chip.step();
      ++instructionCount;
    }

    frame = true;
  }

  if (frame) {
    const uint32_t renderStart = micros();

    renderChip8();

    const uint32_t renderDuration =
      micros() - renderStart;

    if (renderDuration > renderUsMax)
      renderUsMax = renderDuration;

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

  // Show CPU faults directly on the TFT.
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

  // Print debug stats once per second.
  static uint32_t lastDebug = 0;

  if (millis() - lastDebug >= 1000) {
    lastDebug = millis();
    printDebug();
  }

  // LED heartbeat.
  static unsigned long lastBlink = 0;
  static bool ledState = false;

  if (millis() - lastBlink >= 500) {
    lastBlink = millis();

    ledState = !ledState;
    digitalWrite(LED_BUILTIN, ledState);
  }

  delay(1);
}
