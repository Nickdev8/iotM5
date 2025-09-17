int leds[] = {13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0};
int numLeds = 14;

void setup() {
  for (int i = 0; i < numLeds; i++) {
    pinMode(leds[i], OUTPUT);
  }
}

void loop() {
  for (int i = 0; i < numLeds; i++) {
    turnOnOne(i);
    delay(30);
  }

  for (int i = numLeds - 2; i > 0; i--) {
    turnOnOne(i);
    delay(80);
  }
}

void turnOnOne(int index) {
  for (int i = 0; i < numLeds; i++) {
    digitalWrite(leds[i], LOW);
  }
  digitalWrite(leds[index], HIGH);
}
