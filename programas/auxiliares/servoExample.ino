#include <ESP32Servo.h>

Servo myservo;

int servoPin = 18;

void setup() {
  myservo.setPeriodHertz(50);
  myservo.attach(servoPin, 1000, 2000);
}

void loop() {
  for (int pos = 0; pos <= 180; pos++) {
    myservo.write(pos);
    delay(15);
  }

  for (int pos = 180; pos >= 0; pos--) {
    myservo.write(pos);
    delay(15);
  }
}