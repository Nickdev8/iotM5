int pirPin = 2;       // PIR output to pin 2
int ledPin = 13;      // built-in LED
int motionCount = 0;  // counts motion detections

void setup() {
  pinMode(pirPin, INPUT);
  pinMode(ledPin, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  int val = digitalRead(pirPin);
  if (val == HIGH) {
    digitalWrite(ledPin, HIGH);
    motionCount++;  // increment counter
    Serial.print("Motion detected! Count: ");
    Serial.println(motionCount);
    delay(200);  // small delay so one motion doesn't count multiple times
  } else {
    digitalWrite(ledPin, LOW);
  }

  delay(200);  // wait 0.2 seconds before next check
}
