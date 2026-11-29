// ESP32-C3 + MPU-6050 tilt controller (sends "x,y" over serial)
// Wiring: SDA=GPIO4, SCL=GPIO5, VCC=5V, GND=GND
//
// ORIENTATION (plane model), using the chip's own axes:
//   Nose  = +Y  (VCC end of the board; INT is the tail, -Y)
//   Top   = +Z  (component side with the MPU-6050 chip)
//   Right wing = +X
//
//   Roll  : right wing down -> positive x
//   Pitch : nose up         -> positive y
#include <Wire.h>

const int SDA_PIN = 4;          //Keep this pin as 4, as it is the default SDA pin for ESP32-C3
const int SCL_PIN = 5;          //keep this pin as 5, as it is the default SCL pin for ESP32-C3
const int BUTTON_PIN = 9;        // BOOT button: re-centre
const uint8_t MPU = 0x68;

const float MAX_TILT = 35.0;     // degrees for full stick
const float DEAD_ZONE = 3.0;     // degrees ignored around centre
const int ROLL_SIGN = 1;         // set to -1 if left/right is reversed
const int PITCH_SIGN = -1;        // set to -1 if up/down is reversed

float roll = 0, pitch = 0;
float roll0 = 0, pitch0 = 0;
float rollRateBias = 0, pitchRateBias = 0;
unsigned long lastMicros = 0;

// Reads the sensor and returns angles/rates in plane frame
bool readMPU(float &accRoll, float &accPitch, float &rollRate, float &pitchRate) {
  Wire.beginTransmission(MPU);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MPU, (uint8_t)14) != 14) return false;

  int16_t v[7];                  // ax, ay, az, temp, gx, gy, gz
  for (int i = 0; i < 7; i++) {
    uint8_t hi = Wire.read();
    uint8_t lo = Wire.read();
    v[i] = (int16_t)((hi << 8) | lo);
  }
  float ax = v[0], ay = v[1], az = v[2];

  // Accelerometer angles (degrees)
  accRoll  = atan2(-ax, az) * RAD_TO_DEG;                          // right wing down = +
  accPitch = atan2(ay, sqrt(ax * ax + az * az)) * RAD_TO_DEG;      // nose up = +

  // Gyro rates (deg/s)
  rollRate  = v[5] / 131.0;      // rotation about nose axis (Y):  right wing down = +
  pitchRate = v[4] / 131.0;      // rotation about wing axis (X):  nose up = +
  return true;
}

// Wake the sensor (it starts in sleep mode)
void wakeMPU() {
  Wire.beginTransmission(MPU);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission();
  delay(100);
}

// Hold the sensor still and level while this runs
void calibrate() {
  float sr = 0, sp = 0, srr = 0, spr = 0;
  int n = 0;
  for (int i = 0; i < 200; i++) {
    float r, p, rr, pr;
    if (readMPU(r, p, rr, pr)) {
      sr += r; sp += p; srr += rr; spr += pr; n++;
    }
    delay(5);
  }
  if (n > 0) {
    roll0 = sr / n;  pitch0 = sp / n;
    rollRateBias = srr / n; pitchRateBias = spr / n;
    roll = roll0;    pitch = pitch0;
  }
  lastMicros = micros();
}

int8_t toStick(float angle) {
  if (fabs(angle) < DEAD_ZONE) return 0;
  float a = (fabs(angle) - DEAD_ZONE) / (MAX_TILT - DEAD_ZONE);
  a = constrain(a, 0.0f, 1.0f);
  return (int8_t)((angle > 0 ? a : -a) * 127);
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);
  delay(1000);
  wakeMPU();
  calibrate();
}

void loop() {
  static bool wasPressed = false;
  bool pressed = digitalRead(BUTTON_PIN) == LOW;
  if (pressed && !wasPressed) calibrate();
  wasPressed = pressed;

  float accRoll, accPitch, rollRate, pitchRate;
  if (readMPU(accRoll, accPitch, rollRate, pitchRate)) {
    unsigned long now = micros();
    float dt = (now - lastMicros) / 1000000.0;
    lastMicros = now;

    // complementary filter: smooth and drift-free
    roll  = 0.96 * (roll  + (rollRate  - rollRateBias)  * dt) + 0.04 * accRoll;
    pitch = 0.96 * (pitch + (pitchRate - pitchRateBias) * dt) + 0.04 * accPitch;

    int8_t x = toStick(ROLL_SIGN  * (roll  - roll0));
    int8_t y = toStick(PITCH_SIGN * (pitch - pitch0));
    Serial.printf("%d,%d\n", x, y);
  } else {
    Serial.println("MPU-6050 not found");
    delay(500);
    wakeMPU();
  }
  delay(20);
}