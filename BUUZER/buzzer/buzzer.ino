#define BUZZER_PIN D5

void setup() {
    pinMode(BUZZER_PIN, OUTPUT);
}

void loop() {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(500);  // Sound ON for 0.5s
    digitalWrite(BUZZER_PIN, LOW);
    delay(500);  // Sound OFF for 0.5s
}
