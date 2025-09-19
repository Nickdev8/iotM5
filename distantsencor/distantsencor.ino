#define trigPin 4
#define echoPin 10

void setup() {
  Serial.begin(9600);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
}

void loop() {
  long duration;
  int distance;

  // Trigger-pulse sturen
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Echo tijd meten
  duration = pulseIn(echoPin, HIGH);

  // Afstand berekenen (in cm)
  distance = duration * 0.034 / 2;

  // Alleen de waarde printen (Serial Plotter-friendly)
  Serial.println(distance);

  delay(50); // Sneller updaten voor vloeiendere grafiek
}
