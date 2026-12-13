#include <LiquidCrystal.h>

int en = 9, rs = 8, d4 = 4, d5 = 5, d6 = 6, d7 = 7;
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);
int V0 = 10; // backlight
int enA = 11, enB =3, in1 = 13, in2 = 12, in3 = 2, in4 = A1;

void setup() {
  pinMode(enA, OUTPUT);
  pinMode(enB, OUTPUT);
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);
  lcd.begin(16, 2);
  analogWrite(V0, 255);

  Serial.begin(9600);
  lcd.clear();
  lcd.print("BT connected");
}

void loop(){
  char bt = Serial.read();

  if(bt == 'W'){
    moveForward();
  }
  else if(bt == 'G'){
    moveBackward();
  }
  else if(bt == 'L'){
    moveRight();
  }
  else if(bt == 'R'){
    moveLeft();
  }
  else if (bt == 'S') {
    stop();
  }
}

void moveForward() {
  analogWrite(enA, 0.6 * 255);
  analogWrite(enB, 0.6 * 255);
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

void moveBackward() {
  analogWrite(enA, 0.6 * 255);
  analogWrite(enB, 0.6 * 255);
  digitalWrite(in1, LOW);
  digitalWrite(in2, HIGH);
  digitalWrite(in3, LOW);
  digitalWrite(in4, HIGH);
}

void moveRight() {
  analogWrite(enA, 0.6 * 255);
  analogWrite(enB, 0.6 * 255);
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, HIGH);
}

void moveLeft() {
  analogWrite(enA, 0.6 * 255);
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

