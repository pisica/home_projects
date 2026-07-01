
void setup() {
  pinMode(D1, OUTPUT);
  Serial.begin(115200);
}

void loop() {
  digitalWrite(D1, HIGH);
  Serial.println("D1 HIGH");
  delay(3000);

  digitalWrite(D1, LOW);
  Serial.println("D1 LOW");
  delay(3000);
}
