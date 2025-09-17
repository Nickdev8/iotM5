#include <Servo.h>

Servo myServo;

void setup() {
  myServo.attach(3);
}

void loop() {
  for (int pos = 0; pos <= 180; pos++) {
    myServo.write(pos);
    delay(5);
  }

  for (int pos = 180; pos >= 0; pos--) {
    myServo.write(pos);
    delay(5);
  }
}
