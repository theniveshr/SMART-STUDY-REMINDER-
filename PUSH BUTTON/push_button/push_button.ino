#define BUTTON_PIN D3  

void setup() {
    Serial.begin(115200);
    pinMode(BUTTON_PIN, INPUT_PULLUP);
}

void loop() {
    if (digitalRead(BUTTON_PIN) == LOW) {
        Serial.println("Button Pressed!");
    } else {
        Serial.println("Button Not Pressed.");
    }
    delay(500);
}
