#include <Arduino.h>
#include <Servo.h>

// MOST WAS DONE WITH AI!!!!

// ----------------------- Pins -----------------------
const uint8_t DATA_PIN   = 11;  // 74HC595 SER (MOSI)
const uint8_t CLK_PIN    = 13;  // 74HC595 SRCLK (SCK)
const uint8_t LATCH_PIN  = 10;  // 74HC595 RCLK (your CE/LATCH)
const uint8_t SERVO_PIN  = 3;   // Servo signal

// ----------------------- LED Framebuffer -----------------------
// 24 bytes = 8 rows * 3 color planes
// [0..7]=Red rows, [8..15]=Green rows, [16..23]=Blue rows
uint8_t fb[24];

int PLANE_R = 0;   // start offset for Red   (0, 8, or 16)
int PLANE_G = 8;   // start offset for Green (0, 8, or 16)
int PLANE_B = 16;  // start offset for Blue  (0, 8, or 16)

// ----------------------- Servo -----------------------
Servo myServo;
int servoPos = 0;           // current position 0..180
int servoDir = 1;           // +1 or -1
const uint16_t SERVO_INTERVAL_MS = 5;  // speed control (smaller = faster)
unsigned long lastServoUpdate = 0;

// ----------------------- Low-level shifting -----------------------
inline void pulseLatch() {
  digitalWrite(LATCH_PIN, HIGH);
  delayMicroseconds(2);
  digitalWrite(LATCH_PIN, LOW);
}

inline void shiftByte(uint8_t v) {
  // MSB-first bit-bang
  for (uint8_t i = 0; i < 8; i++) {
    digitalWrite(DATA_PIN, (v & 0x80) ? HIGH : LOW);
    digitalWrite(CLK_PIN, HIGH);
    digitalWrite(CLK_PIN, LOW);
    v <<= 1;
  }
}

void sendFrame() {
  for (int i = 0; i < 24; i++) {
    shiftByte(fb[i]);
  }
  pulseLatch();
}

// ----------------------- Drawing helpers -----------------------
void clearAll() {
  memset(fb, 0, sizeof(fb));
}

void fill(uint8_t r, uint8_t g, uint8_t b) {
  for (int row = 0; row < 8; row++) {
    fb[PLANE_R + row] = r ? 0xFF : 0x00;
    fb[PLANE_G + row] = g ? 0xFF : 0x00;
    fb[PLANE_B + row] = b ? 0xFF : 0x00;
  }
  sendFrame();
}

// setPixel(x,y, r,g,b) with x,y = 0..7 (x = column, y = row)
void setPixel(uint8_t x, uint8_t y, bool r, bool g, bool b) {
  if (x > 7 || y > 7) return;
  // MSB-left. If your columns are mirrored, swap to: uint8_t mask = (uint8_t)(1 << x);
  uint8_t mask = (uint8_t)(0x80 >> x);
  if (r) fb[PLANE_R + y] |=  mask; else fb[PLANE_R + y] &= ~mask;
  if (g) fb[PLANE_G + y] |=  mask; else fb[PLANE_G + y] &= ~mask;
  if (b) fb[PLANE_B + y] |=  mask; else fb[PLANE_B + y] &= ~mask;
}

// ----------------------- LED Animation (non-blocking) -----------------------
// Phases:
// 0: RED (700ms)  1: GREEN (700ms)  2: BLUE (700ms)  3: WHITE (900ms)
// 4: Draw border step-by-step (30ms/px)
// 5: Cyan fill scan inside border (60ms/px), then back to phase 0
uint8_t ledPhase = 0;
unsigned long lastLedTick = 0;

const uint16_t PHASE_DUR_MS[4] = {700, 700, 700, 900};
uint8_t borderStep = 0; // 0..27
uint8_t fillX = 1, fillY = 1;

void startPhase(uint8_t phase) {
  ledPhase = phase;
  lastLedTick = millis();
  switch (phase) {
    case 0: fill(1,0,0); break; // RED
    case 1: fill(0,1,0); break; // GREEN
    case 2: fill(0,0,1); break; // BLUE
    case 3: fill(1,1,1); break; // WHITE
    case 4:
      clearAll();
      sendFrame();
      borderStep = 0;
      break;
    case 5:
      // assume border already drawn; begin cyan scan inside
      fillX = 1; fillY = 1;
      break;
  }
}

void stepLedAnimation() {
  unsigned long now = millis();

  // Color hold phases
  if (ledPhase <= 3) {
    if (now - lastLedTick >= PHASE_DUR_MS[ledPhase]) {
      startPhase(ledPhase + 1);  // advance to next phase
    }
    return;
  }

  // Border drawing phase
  if (ledPhase == 4) {
    const uint16_t STEP_MS = 30;
    if (now - lastLedTick >= STEP_MS) {
      lastLedTick = now;

      if (borderStep < 16) {
        // top (y=0, x=0..7) then bottom (y=7, x=0..7)
        uint8_t y = (borderStep < 8) ? 0 : 7;
        uint8_t x = (borderStep < 8) ? borderStep : (borderStep - 8);
        setPixel(x, y, true, true, true);
      } else if (borderStep < 28) {
        // left & right sides (excluding corners)
        uint8_t i = borderStep - 16; // 0..11
        uint8_t y = i + 1;           // 1..12 -> we will clamp to 1..6
        if (y <= 6) {
          setPixel(0, y, true, true, true);
          setPixel(7, y, true, true, true);
        }
      }

      sendFrame();
      borderStep++;

      if (borderStep >= 28) {
        // move to cyan fill phase
        startPhase(5);
      }
    }
    return;
  }

  // Cyan fill scan inside the border
  if (ledPhase == 5) {
    const uint16_t STEP_MS = 60;
    if (now - lastLedTick >= STEP_MS) {
      lastLedTick = now;

      setPixel(fillX, fillY, false, true, true); // cyan
      sendFrame();

      // advance scan
      fillX++;
      if (fillX > 6) {
        fillX = 1;
        fillY++;
      }
      if (fillY > 6) {
        // cycle complete -> back to RED
        startPhase(0);
      }
    }
    return;
  }
}

// ----------------------- Setup & Loop -----------------------
void setup() {
  pinMode(DATA_PIN, OUTPUT);
  pinMode(CLK_PIN, OUTPUT);
  pinMode(LATCH_PIN, OUTPUT);
  digitalWrite(DATA_PIN, LOW);
  digitalWrite(CLK_PIN, LOW);
  digitalWrite(LATCH_PIN, LOW);

  clearAll();
  sendFrame();

  myServo.attach(SERVO_PIN);
  myServo.write(servoPos);

  startPhase(0); // begin LED show at RED
}

void loop() {
  unsigned long now = millis();

  // --- Servo: non-blocking sweep ---
  if (now - lastServoUpdate >= SERVO_INTERVAL_MS) {
    lastServoUpdate = now;
    servoPos += servoDir;
    if (servoPos >= 180) { servoPos = 180; servoDir = -1; }
    else if (servoPos <= 0) { servoPos = 0; servoDir = 1; }
    myServo.write(servoPos);
  }

  // --- LED animations: non-blocking state machine ---
  stepLedAnimation();
}
