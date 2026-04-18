#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <Wire.h>
#include <LiquidCrystal_PCF8574.h>

// WiFi Configuration
const char* ssid = "Nivesh Redmi";
const char* password = "12345678";

// Google Sheets Configuration
const char* GAS_URL = "https://script.google.com/macros/s/AKfycbycj_X8W9PsPJchN055KtEEQKLi-MWQgyV8evXe0kQXZ6bUi6yQj1ag-T3tqkCRr-2LxQ/exec";

// Hardware Configuration
#define TILT_SENSOR_PIN D6
#define BUZZER_PIN D7
LiquidCrystal_PCF8574 lcd(0x27); // Use 0x3F if address doesn't work

// Timing Configuration (milliseconds)
const unsigned long STUDY_DURATION = 1 * 60 * 1000; // 1 minute study
const unsigned long BREAK_DURATION = 1 * 60 * 1000; // 1 minute break
const unsigned long DATA_SEND_INTERVAL = 30 * 1000; // Send data every 30 seconds
const unsigned long POSTURE_CHECK_INTERVAL = 1000;   // Check posture every second

// Runtime Variables
unsigned long lastModeSwitchTime = 0;
unsigned long lastDataSendTime = 0;
unsigned long lastPostureCheckTime = 0;
bool isBreakTime = false;
int initialPosture = HIGH;
int postureAlerts = 0;
unsigned long studyTimeSec = 0;
unsigned long breakTimeSec = 0;

// WiFi Client for HTTP requests
WiFiClientSecure client;

// Function Prototypes
void startNewSession();
void switchMode();
void checkPosture();
void sendDataToGoogleSheets();
void updateDisplay();
void beep(int duration, int count);
bool ensureWiFiConnection();

void setup() {
  Serial.begin(115200);
  Serial.println("\nBooting...");

  pinMode(TILT_SENSOR_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  Wire.begin(D2, D1);
  lcd.begin(16, 2);
  lcd.setBacklight(255);
  lcd.print("Booting...");

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");

  unsigned long wifiTimeout = millis() + 20000;
  while (WiFi.status() != WL_CONNECTED && millis() < wifiTimeout) {
    delay(500);
    Serial.print(".");
    lcd.setCursor(0, 1);
    lcd.print("WiFi...");
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\nFailed to connect to WiFi!");
    lcd.clear();
    lcd.print("WiFi Failed!");
    while (1) { delay(1000); }
  }

  Serial.println("\nWiFi Connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  lcd.clear();
  lcd.print("WiFi Connected!");
  delay(2000);

  client.setInsecure();

  initialPosture = digitalRead(TILT_SENSOR_PIN);
  startNewSession();
}

void loop() {
  unsigned long currentTime = millis();

  if ((!isBreakTime && (currentTime - lastModeSwitchTime >= STUDY_DURATION)) ||
      (isBreakTime && (currentTime - lastModeSwitchTime >= BREAK_DURATION))) {
    switchMode();
  }

  if (!isBreakTime && (currentTime - lastPostureCheckTime >= POSTURE_CHECK_INTERVAL)) {
    checkPosture();
    lastPostureCheckTime = currentTime;
  }

  if (!isBreakTime) {
    studyTimeSec = (currentTime - lastModeSwitchTime) / 1000;
  } else {
    breakTimeSec = (currentTime - lastModeSwitchTime) / 1000;
  }

  if (currentTime - lastDataSendTime >= DATA_SEND_INTERVAL) {
    sendDataToGoogleSheets();
    lastDataSendTime = currentTime;
  }

  updateDisplay();
  delay(100);
}

void startNewSession() {
  lcd.clear();
  lcd.print("Study Time Start");
  beep(200, 2);
  lastModeSwitchTime = millis();
  lastDataSendTime = millis();
  lastPostureCheckTime = millis();
  isBreakTime = false;
  postureAlerts = 0;
}

void switchMode() {
  if (!isBreakTime) {
    studyTimeSec = STUDY_DURATION / 1000;
    lcd.clear();
    lcd.print("BREAK TIME!");
    beep(1000, 1);
  } else {
    breakTimeSec = BREAK_DURATION / 1000;
    lcd.clear();
    lcd.print("STUDY TIME!");
    beep(200, 3);
  }

  sendDataToGoogleSheets();
  postureAlerts = 0;
  lastModeSwitchTime = millis();
  isBreakTime = !isBreakTime;
}

void checkPosture() {
  int currentPosture = digitalRead(TILT_SENSOR_PIN);
  lcd.setCursor(0, 1);
  if (currentPosture != initialPosture) {
    postureAlerts++;
    lcd.print("Bad Posture    ");
    beep(300, 1);
  } else {
    lcd.print("Good Posture   ");
  }
}

bool ensureWiFiConnection() {
  if (WiFi.status() == WL_CONNECTED) return true;

  Serial.println("WiFi disconnected. Reconnecting...");
  lcd.setCursor(0, 1);
  lcd.print("Reconnecting WiFi");

  WiFi.disconnect();
  WiFi.begin(ssid, password);

  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startTime < 10000) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nReconnected!");
    lcd.setCursor(0, 1);
    lcd.print("WiFi Connected ");
    return true;
  }

  Serial.println("\nReconnect failed!");
  lcd.setCursor(0, 1);
  lcd.print("WiFi Failed    ");
  return false;
}

void sendDataToGoogleSheets() {
  if (!ensureWiFiConnection()) {
    Serial.println("Cannot send data - no WiFi connection");
    return;
  }

  HTTPClient http;
  String url = String(GAS_URL) +
               "?study=" + String(studyTimeSec) +
               "&break=" + String(breakTimeSec) +
               "&alerts=" + String(postureAlerts) +
               "&status=" + String(isBreakTime ? "Break" : "Study");

  Serial.println("Sending to: " + url);

  if (http.begin(client, url)) {
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    http.setTimeout(15000);
    http.setReuse(false);

    int httpCode = http.GET();

    if (httpCode > 0) {
      Serial.printf("HTTP Response code: %d\n", httpCode);
      if (httpCode == HTTP_CODE_OK) {
        String payload = http.getString();
        Serial.println("Server response: " + payload);
      }
    } else {
      Serial.printf("HTTP GET failed, error: %s\n", http.errorToString(httpCode).c_str());
    }

    http.end();
  } else {
    Serial.println("Failed to start HTTP connection");
  }
}

void updateDisplay() {
  lcd.setCursor(0, 0);
  unsigned long remainingTime;

  if (!isBreakTime) {
    remainingTime = (STUDY_DURATION - (millis() - lastModeSwitchTime)) / 1000;
    lcd.print("Study: ");
  } else {
    remainingTime = (BREAK_DURATION - (millis() - lastModeSwitchTime)) / 1000;
    lcd.print("Break: ");
  }

  lcd.print(remainingTime);
  lcd.print("s ");

  lcd.setCursor(13, 0);
  lcd.print(WiFi.status() == WL_CONNECTED ? "W" : "X");
}

void beep(int duration, int count) {
  for (int i = 0; i < count; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(duration);
    digitalWrite(BUZZER_PIN, LOW);
    if (count > 1) delay(200);
  }
}