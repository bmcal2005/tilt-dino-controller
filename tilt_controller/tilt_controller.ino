// Tilt Controller: ESP32 + MPU6050 as a Bluetooth keyboard
//  Mode 0 (Dino): flick wrist UP = jump (space), flick DOWN = duck (down arrow)
//  Mode 1 (Steer): tilt hand left/right = hold left/right arrows, flick up = space
//  Press the BOOT button on the ESP32 to switch modes.
// Libraries: ESP32-BLE-Keyboard (T-vK). MPU6050 is read directly over I2C, no library needed.

#include <Wire.h>
#include <BleKeyboard.h>

BleKeyboard kb("Tilt Controller", "Bhav", 100);

const int MPU = 0x68;          // try 0x69 if nothing reads
const int BOOT_BTN = 0;

// ---- tune these after watching the Serial Plotter ----
int   FLICK_AXIS = 0;          // which gyro axis is "flick up/down": 0=X, 1=Y, 2=Z
float FLICK_SIGN = 1.0;        // set to -1.0 if up and down are reversed
float FLICK_THRESH = 250.0;    // deg/s needed to count as a flick
int   TILT_AXIS = 1;           // which accel axis changes when you tilt left/right
float TILT_THRESH = 0.35;      // g of tilt before steering kicks in
const unsigned long COOLDOWN_MS = 220;
const unsigned long DUCK_MS = 400;
// -------------------------------------------------------

float acc[3], gyr[3], gyrBias[3] = {0, 0, 0};
int mode = 0;
unsigned long lastFlick = 0, duckUntil = 0;
bool ducking = false, leftHeld = false, rightHeld = false;

void writeReg(byte reg, byte val) {
  Wire.beginTransmission(MPU); Wire.write(reg); Wire.write(val); Wire.endTransmission();
}

void readMPU() {
  Wire.beginTransmission(MPU); Wire.write(0x3B); Wire.endTransmission(false);
  Wire.requestFrom(MPU, 14);
  int16_t raw[7];
  for (int i = 0; i < 7; i++) raw[i] = (Wire.read() << 8) | Wire.read();
  for (int i = 0; i < 3; i++) {
    acc[i] = raw[i] / 16384.0;                    // +-2 g
    gyr[i] = raw[i + 4] / 32.8 - gyrBias[i];      // +-1000 deg/s
  }
}

void calibrate() {               // keep the sensor still for ~1 s at boot
  float sum[3] = {0, 0, 0};
  for (int n = 0; n < 200; n++) {
    readMPU();
    for (int i = 0; i < 3; i++) sum[i] += gyr[i] + gyrBias[i];
    delay(5);
  }
  for (int i = 0; i < 3; i++) gyrBias[i] = sum[i] / 200.0;
}

void releaseSteer() {
  if (leftHeld)  { kb.release(KEY_LEFT_ARROW);  leftHeld = false; }
  if (rightHeld) { kb.release(KEY_RIGHT_ARROW); rightHeld = false; }
}

void setup() {
  Serial.begin(115200);
  pinMode(BOOT_BTN, INPUT_PULLUP);
  Wire.begin(21, 22);
  writeReg(0x6B, 0x00);          // wake up
  writeReg(0x1B, 0x10);          // gyro +-1000 deg/s
  writeReg(0x1C, 0x00);          // accel +-2 g
  delay(100);
  calibrate();
  kb.begin();
}

void loop() {
  readMPU();
  float flick = FLICK_SIGN * gyr[FLICK_AXIS];
  float tilt = acc[TILT_AXIS];

  // Serial Plotter view for tuning
  Serial.printf("flick:%.0f tilt_x100:%.0f gx:%.0f gy:%.0f gz:%.0f\n", flick, tilt * 100, gyr[0], gyr[1], gyr[2]);

  // mode switch on BOOT button
  static bool lastBtn = HIGH;
  bool btn = digitalRead(BOOT_BTN);
  if (lastBtn == HIGH && btn == LOW) { mode = 1 - mode; releaseSteer(); Serial.printf("MODE %d\n", mode); }
  lastBtn = btn;

  if (!kb.isConnected()) { delay(10); return; }
  unsigned long now = millis();

  // flicks
  if (now - lastFlick > COOLDOWN_MS) {
    if (flick > FLICK_THRESH) {
      kb.write(' ');                               // jump
      lastFlick = now;
    } else if (flick < -FLICK_THRESH && mode == 0) {
      kb.press(KEY_DOWN_ARROW);                    // duck (dino needs it held)
      ducking = true; duckUntil = now + DUCK_MS;
      lastFlick = now;
    }
  }
  if (ducking && now > duckUntil) { kb.release(KEY_DOWN_ARROW); ducking = false; }

  // steering
  if (mode == 1) {
    if (tilt > TILT_THRESH && !leftHeld)  { kb.press(KEY_LEFT_ARROW);  leftHeld = true; }
    if (tilt <= TILT_THRESH && leftHeld)  { kb.release(KEY_LEFT_ARROW); leftHeld = false; }
    if (tilt < -TILT_THRESH && !rightHeld) { kb.press(KEY_RIGHT_ARROW);  rightHeld = true; }
    if (tilt >= -TILT_THRESH && rightHeld) { kb.release(KEY_RIGHT_ARROW); rightHeld = false; }
  }
  delay(10);
}
