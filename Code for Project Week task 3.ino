#include <LiquidCrystal.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// ---------- LCD ----------
int en = 9, rs = 8, d4 = 4, d5 = 5, d6 = 6, d7 = 7;
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);
int V0 = 10;  // backlight

// ---------- Motors ----------
int enA = 11, enB = 3, in1 = 13, in2 = 12, in3 = 2, in4 = A1;

// ---------- Encoders (D0 and D1: unplug these wires when uploading) ----------
int ECL = 0, ECR = 1;
int priorStateECL = 0, currentStateECL, priorStateECR = 0, currentStateECR;
long pulseECL = 0, pulseECR = 0;
const double gap = 3.14159 * 6.6 / 40;   // cm per pulse change
double distance = 0;

// ---------- IR sensors ----------
int IRleft = A2, IRright = A3;

// ---------- Timer and finish ----------
unsigned long startTime = 0, lastLcdUpdate = 0, finishTime = 0;
bool finished = false;
int stopReadCnt = 0;

// ---------- Turn hold (line following) ----------
unsigned long turnUntil = 0;
int turnDir = 0;                          // 1 = left, 2 = right
const unsigned long holdTime = 1500;      // your value: long holds can make it wobble

// ---------- Task 1: stop after the ramp (group 13) ----------
const double stopDistance = 130;          // cm
const unsigned long stopDuration = 2000;  // 2 seconds (odd group)
bool stopping = false;
bool stopDone = false;
unsigned long stopStartTime = 0;
double distanceAtTop = 0;                 // distance when the spin finishes

// ---------- MPU6050 (Adafruit library) ----------
Adafruit_MPU6050 mpu;
sensors_event_t a, g, temp;               // boxes the library fills with readings
const int SIGN = 1;                       // change to -1 if nose-up reads negative
double sumY = 0, sumZ = 0;
int samples = 0;
double rampAngle = 0;
unsigned long lastRead = 0;

// ---------- Top of the ramp: stop, calibrate, spin ----------
const unsigned long topStopTime = 4000;   // stop for 4 seconds
const double spinTarget = 345;            // stop early, the robot coasts a bit
const double spinPower = 0.5;
unsigned long stageStart = 0;
double gyroSum = 0;
long gyroCount = 0;
double gyroOffset = 0;                    // degrees per second
double spinAngle = 0;
unsigned long lastGyroTime = 0;

// ---------- Stage ----------
// 0 floor, 1 ramp, 2 top (stop + calibrate), 3 spin, 4 path after the ramp
const bool USE_RAMP = false;               // false = test Task 1 without a ramp
int stage = USE_RAMP ? 0 : 4;

void setup() {
  pinMode(enA, OUTPUT);
  pinMode(enB, OUTPUT);
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);
  lcd.begin(16, 2);
  analogWrite(V0, 255);
  pinMode(ECR, INPUT);
  pinMode(ECL, INPUT);
  pinMode(IRleft, INPUT);
  pinMode(IRright, INPUT);

  if (!mpu.begin()) {                     // wiring check shown on the LCD
    lcd.print("MPU not found");
    while (true) {}
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  Wire.setClock(400000);                  // faster I2C, so reads take less time XL: I dont think this is needed

  priorStateECL = digitalRead(ECL);
  priorStateECR = digitalRead(ECR);
  startTime = millis();
}

void loop() {
  if (stage != 3) readRamp();             // not needed while spinning

  // ----- Encoder counting and distance -----
  currentStateECL = digitalRead(ECL);
  if (currentStateECL != priorStateECL) pulseECL++;
  currentStateECR = digitalRead(ECR);
  if (currentStateECR != priorStateECR) pulseECR++;
  priorStateECL = currentStateECL;
  priorStateECR = currentStateECR;
  distance = gap * (pulseECL + pulseECR) / 2.0;

  // ----- Stages -----
  if (stage == 0) {                       // floor
    analogWrite(enA, 1.0 * 255);
    analogWrite(enB, 1.0 * 255);
    digitalWrite(in1, HIGH);
    digitalWrite(in2, LOW);
    digitalWrite(in3, HIGH);
    digitalWrite(in4, LOW);
    if (rampAngle > 7.5) stage = 1;       // ramp seen
  }
  else if (stage == 1) {                  // climbing
    analogWrite(enA, 1.0 * 255);
    analogWrite(enB, 1.0 * 255);
    digitalWrite(in1, HIGH);
    digitalWrite(in2, LOW);
    digitalWrite(in3, HIGH);
    digitalWrite(in4, LOW);    
    if (abs(rampAngle) < 5) {             // flat again: the top
      stop();
      stageStart = millis();              // one-time jobs
      gyroSum = 0;
      gyroCount = 0;
      stage = 2;
    }
  }
  else if (stage == 2) {                  // stopped, calibrating the gyro
    stop();
    unsigned long t = millis() - stageStart;
    if (t > 500) {                        // let the robot settle first
      gyroSum += readGyroZ();
      gyroCount++;
    }
    if (t >= topStopTime) {               // 4 seconds are over
      if (gyroCount > 0) gyroOffset = gyroSum / gyroCount;
      spinAngle = 0;                      // one-time jobs
      lastGyroTime = micros();
      stage = 3;
    }
  }
  else if (stage == 3) {                  // spinning 360 degrees
    spinInPlace();
    unsigned long now = micros();
    double rate = readGyroZ() - gyroOffset;                 // degrees per second
    spinAngle += rate * (now - lastGyroTime) / 1000000.0;   // add the little turn
    lastGyroTime = now;
    if (abs(spinAngle) >= spinTarget) {
      stop();
      distanceAtTop = distance;           // 130 cm counts from here
      stage = 4;
    }
  }
  else if (stage == 4) {                  // path after the ramp
    double distanceAfterRamp = distance - distanceAtTop;

    if (!stopping && !stopDone && distanceAfterRamp >= stopDistance) {
      stopping = true;
      stopStartTime = millis();
    }

    if (stopping) {
      stop();
      if (millis() - stopStartTime >= stopDuration) {
        stopping = false;
        stopDone = true;
      }
    }
    else if (!finished) {
      int L = digitalRead(IRleft);
      int R = digitalRead(IRright);
      if (L == 0 && R == 0) {             // both black: finish
        if (stopReadCnt >= 3) {
          finished = true;
          finishTime = millis();
          stop();
        } else {
          stopReadCnt++;
        }
      } else {
        stopReadCnt = 0;
        followLine();
      }
    }
    else {
      stop();
    }
  }

  // ----- LCD update every 200 ms -----
  if (millis() - lastLcdUpdate >= 200) {
    lastLcdUpdate = millis();

    unsigned long endTime = finished ? finishTime : millis();
    double seconds = (endTime - startTime) / 1000.0;

    lcd.setCursor(0, 0);
    lcd.print("T:");
    lcd.print(seconds, 1);
    lcd.print(stage == 3 ? "s R:" : "s A:");          // R = spin angle, A = ramp angle
    lcd.print(stage == 3 ? spinAngle : rampAngle, 1);
    lcd.print("   ");

    lcd.setCursor(0, 1);
    lcd.print("D:");
    lcd.print(distance, 1);
    lcd.print("cm S:");
    lcd.print(stage);
    lcd.print("  ");
  }
}

// ---------- Line following ----------
void followLine() {
  int L = digitalRead(IRleft);
  int R = digitalRead(IRright);

  if (L == 0 && R == 1) {
    turnDir = 1;
    turnUntil = millis() + holdTime;
  } else if (L == 1 && R == 0) {
    turnDir = 2;
    turnUntil = millis() + holdTime;
  }

  if (millis() < turnUntil) {
    if (turnDir == 1) {
      if (L == 1 && R == 0) turnUntil = millis(); // make it stop when overturn
      moveLeft();
    } else {
      if (L == 0 && R == 1) turnUntil = millis();
      moveRight();
    }
  } else {
    moveForward();
  }
}

// ---------- MPU6050 ----------
void readRamp() {
  if (millis() - lastRead < 20) return;
  lastRead = millis();

  mpu.getEvent(&a, &g, &temp);
  sumY += a.acceleration.y;
  sumZ += a.acceleration.z;
  samples++;

  if (samples >= 10) {
    rampAngle = SIGN * atan2(sumY / 10.0, sumZ / 10.0) * 180.0 / PI;
    sumY = 0;
    sumZ = 0;
    samples = 0;
  }
}

double readGyroZ() {                      // returns degrees per second
  mpu.getEvent(&a, &g, &temp);
  return g.gyro.z * RAD_TO_DEG;
}

// ---------- Motors ----------
void moveForward() {
  analogWrite(enA, 0.5 * 255);
  analogWrite(enB, 0.5 * 255);
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

void moveRight() {
  analogWrite(enA, 0.6 * 255);
  analogWrite(enB, 0);
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, HIGH);
}

void moveLeft() {
  analogWrite(enA, 0);
  analogWrite(enB, 0.6 * 255);
  digitalWrite(in1, LOW);
  digitalWrite(in2, HIGH);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

void spinInPlace() {                      // wheels turn in opposite directions
  analogWrite(enA, spinPower * 255);
  analogWrite(enB, spinPower * 255);
  digitalWrite(in1, HIGH);                // motor A forward
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);                 // motor B backward
  digitalWrite(in4, HIGH);
}

void stop() {
  analogWrite(enA, 0);
  analogWrite(enB, 0);
}
