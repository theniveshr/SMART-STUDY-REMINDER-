#define TILT_SENSOR D6  

void setup() {
    Serial.begin(115200);
    pinMode(TILT_SENSOR, INPUT);
}

void loop() {
    int state = digitalRead(TILT_SENSOR);
    if (state == LOW) {
        Serial.println("Tilt Detected!");
    } else {
        Serial.println("No Tilt.");
    }
    delay(500);
}
