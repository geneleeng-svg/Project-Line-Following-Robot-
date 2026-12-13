#include <LiquidCrystal.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// ---------- LCD ----------
int en = 9, rs = 8, d4 = 4, d5 = 5, d6 = 6, d7 = 7;
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);
int V0 = 10;  // backlight

// ---------- Motors ----------
int enA = 11, enB = 3, in1 = A2, in2 = 12, in3 = A3, in4 = A1; // 2-> A3, 13->A2

// ---------- Encoders (D0 and D1: unplug these wires when uploading) ----------
int ECL = 0, ECR = 1;
int priorStateECL = 0, currentStateECL, priorStateECR = 0, currentStateECR;
long pulseECL = 0, pulseECR = 0;
const double gap = 3.14159 * 6.6 / 40;   // cm per pulse change
double distance = 0;

// ---------- Ultrasound HC SR04
int trigPin = 13, echoPin = 2;

/*// ---------- IR sensors ----------
int IRleft = A2, IRright = A3;*/

// ---------- Timer and finish ----------
unsigned long startTime = 0, lastLcdUpdate = 0, finishTime = 0;
bool finished = false;
//int stopReadCnt = 0;

// ---------- Turn hold (line following) ----------
unsigned long turnUntil = 0;
//int turnDir = 0;                          // 1 = left, 2 = right
const unsigned long holdTime = 500;      // your value: long holds can make it wobble

// Ultrasound distance calculating
unsigned int obsDis;
const unsigned int minObsDis = 20;

void setup() {
  pinMode(enA, OUTPUT);
  pinMode(enB, OUTPUT);
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);
  lcd.begin(16, 2);
  analogWrite(V0, 255);
  /*pinMode(ECR, INPUT);
  pinMode(ECL, INPUT);
  pinMode(IRleft, INPUT);
  pinMode(IRright, INPUT);*/
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  startTime = millis();
  lcd.clear();
  lcd.print("Ultrasound");
}

void loop() {
  // read distance
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  obsDis = (0.0343 * pulseIn(echoPin, HIGH)) / 2.0;

  if (!finished) {
    if (obsDis < minObsDis) {
      turnUntil = millis() + holdTime;
    }
    if (millis() < turnUntil) {
      moveRight();
    }else {
      moveForward();
    }
  }
  else {
    stop();
  }

  // ----- LCD update every 200 ms -----
  /*if (millis() - lastLcdUpdate >= 200) {
    lastLcdUpdate = millis();

    unsigned long endTime = finished ? finishTime : millis();
    double seconds = (endTime - startTime) / 1000.0;
x`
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
  }*/
}

/*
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
} */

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
  analogWrite(enA, 1 * 255);
  analogWrite(enB, 1 * 255);
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, HIGH);
}

void moveLeft() {
  analogWrite(enA, 0.5 * 255);
  analogWrite(enB, 0.5 * 255);
  digitalWrite(in1, LOW);
  digitalWrite(in2, HIGH);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

/* void spinInPlace() {                      // wheels turn in opposite directions
  analogWrite(enA, spinPower * 255);
  analogWrite(enB, spinPower * 255);
  digitalWrite(in1, HIGH);                // motor A forward
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);                 // motor B backward
  digitalWrite(in4, HIGH);
} */

void stop() {
  analogWrite(enA, 0);
  analogWrite(enB, 0);
}
