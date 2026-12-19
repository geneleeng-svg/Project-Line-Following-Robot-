// C++ code
//
#include <LiquidCrystal.h>

int en = 9, rs = 8, d4 = 4, d5 = 5, d6 = 6, d7 = 7;
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);
int V0 = 10; // backlight
int enA = 11, enB =3, in1 = 13, in2 = 12, in3 = 2, in4 = A1;
int ECR = A4, ECL = A5    ;
int priorStateECL, currentStateECL, priorStateECR, currentStateECR;
long pulseECL = 0, pulseECR = 0;
const double gap = 3.14159*6.6/40;
int IRleft = A2, IRright = A3;
bool stopped = false;
unsigned long startTime, lastLcdUpdate = 0, finishTime = 0;
bool finished = false;
int stopReadCnt = 0;

unsigned long turnUntil = 0;
int turnDir = 0;                      // 1 = left, 2 = right
const unsigned long holdTime = 1500;    // keep turning for 80 ms
double distance = 0;

void setup() {
  pinMode(enA, OUTPUT);
  pinMode(enB, OUTPUT);
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);
  lcd.begin(16, 2);
  analogWrite(V0, 255);
  pinMode(ECR,INPUT);
  pinMode(ECL,INPUT);
  pinMode(IRleft,INPUT);
  pinMode(IRright,INPUT);

  priorStateECL = digitalRead(ECL);
  priorStateECR = digitalRead(ECR);
  startTime = millis();
}

void loop(){
  int L = digitalRead(IRleft);
  int R = digitalRead(IRright); 
  if (!finished){
    if(L == 0  && R == 0){
      if (stopReadCnt >=5) {
        finished = true;
        finishTime = millis();
        stop();
      } else {
        stopReadCnt ++;
      }
    } else {
      stopReadCnt = 0;
      if (L == 0 && R == 1){
        turnDir = 1;
        turnUntil = millis() + holdTime;
      }else if (L == 1 && R == 0) {
        turnDir = 2;
        turnUntil = millis() + holdTime;
      }
      if (millis() < turnUntil) {
        if (turnDir == 1) {
          if (L == 1 && R == 0) {
            turnUntil = millis();
          }
          moveLeft();
        }else{
          if (L ==0 && R == 1) {
            turnUntil = millis();
          }
          moveRight();
        }
      }
      else{
        moveForward();
      }
    }
  }else{
     stop();
  }

  //Encoder counting
  currentStateECL = digitalRead(ECL);
  if (currentStateECL != priorStateECL) {
    pulseECL ++;
  }
  currentStateECR = digitalRead(ECR);
  if (currentStateECR != priorStateECR) {
    pulseECR ++;
  }
  priorStateECL = currentStateECL;
  priorStateECR = currentStateECR;
  if (distance > 130 && !stopped) {
    stop();
    delay(2000);
    stopped = true;
  }
  //LCD update very 200ms
  if (millis() - lastLcdUpdate >= 200){
    lastLcdUpdate = millis();

    unsigned long endTime;
    if (finished) {
      endTime = finishTime;
    } else {
      endTime = millis();
    }
    double seconds = (endTime - startTime) / 1000.0;
    distance = gap * (pulseECL + pulseECR)/2.0;
    lcd.setCursor(0,0);
    lcd.print("Time: ");
    lcd.print(seconds, 1);
    lcd.print("s");
    lcd.setCursor(0,1);
    lcd.print("Distance: ");
    lcd.print(distance, 1);
    lcd.print("cm");
  }
}

void moveForward() {
  analogWrite(enA, 0.375 * 255);
  analogWrite(enB, 0.375 * 255);
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

void moveRight() {
  analogWrite(enA, 0.6 * 255);
  analogWrite(enB, 0 * 255);
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, HIGH);
}

void moveLeft() {
  analogWrite(enA, 0 * 255);
  analogWrite(enB, 0.6 * 255);
  digitalWrite(in1, LOW);
  digitalWrite(in2, HIGH);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

void stop() {
  analogWrite(enA, 0);
  analogWrite(enB, 0);
}
