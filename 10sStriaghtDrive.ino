#include <LiquidCrystal.h>

int en = 9, rs = 8, d4 = 4, d5 = 5, d6 = 6, d7 = 7;
LiquidCrystal lcd(rs,en,d4,d5,d6,d7);
int counter;
int V0 = 10;
int enAB = 11,in1 = 13,in2 = 12, in3 = 3, in4 = 2;

void setup()
{
  pinMode(enAB, OUTPUT);
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);
  lcd.begin(16,2);
  counter = 0;
  analogWrite(V0,255);
}

void loop()
{
  lcd.clear();
  if (counter < 10) {
    moveForward();
    counter++;
    lcd.print("Time: ");
    lcd.print(counter);
    
    delay(1000);
  } else {
    stop();
    lcd.print("Time: ");
    lcd.print(counter);
    lcd.setCursor(0, 1);
    lcd.print("END");
    delay(10000);
  }
}

void moveForward() 
{
  analogWrite(enAB, 0.5 * 255);
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

void stop()
{
  analogWrite(enAB, 0);
}