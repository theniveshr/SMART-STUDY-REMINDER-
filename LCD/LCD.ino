#define trigPin 3
#define echoPin 4
#define LDR_Pin 7
#define LED_Pin 9

long duration;
int distance;

void setup() {
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(LDR_Pin, INPUT);
  pinMode(LED_Pin, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  // Read LDR state
  int LDR_State = digitalRead(LDR_Pin); // LOW = dark, HIGH = light

  // Trigger ultrasonic pulse
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Read echo and calculate distance
  duration = pulseIn(echoPin, HIGH);
  distance = duration * 0.034 / 2;

  // Debug info
  Serial.println("=========================");
  Serial.print("LDR State: ");
  Serial.println(LDR_State);
  Serial.print("Distance (cm): ");
  Serial.println(distance);

  // Condition: dark + object within 50 cm
  if (LDR_State == LOW && distance <= 20) {
    digitalWrite(LED_Pin, LOW);  // Turn on LED
    Serial.println("LED ON - Dark & Object Detected");
  } else {
    digitalWrite(LED_Pin, HIGH);   // Turn off LED
    Serial.println("LED OFF - Bright or No Nearby Object");
  }

  Serial.println("=========================\n");

  delay(1000);  // 1 second delay
}