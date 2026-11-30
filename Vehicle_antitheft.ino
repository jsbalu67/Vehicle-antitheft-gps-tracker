#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SoftwareSerial.h>
#include <TinyGPS++.h>

#define RELAY_PIN 7
#define BUTTON_PIN 5
#define BUZZER_PIN 6
#define X_PIN A1
#define Y_PIN A2
#define Z_PIN A3
#define GPS_POWER 4

int xBase = 0, yBase = 0, zBase = 0;
bool buzzerState = false;
bool gpsActive = false;
bool locationTracked = false;
unsigned long buzzerStartTime = 0;
const int rashThreshold = 50;
const unsigned long buzzerDuration = 3000;
const unsigned long cooldownTime = 5000;

LiquidCrystal_I2C lcd(0x27, 16, 2);

SoftwareSerial BTSerial(10, 11);
SoftwareSerial gpsSerial(3, 2);
TinyGPSPlus gps;

bool motorState = false;
bool lastButtonState = HIGH;
unsigned long lastButtonPress = 0;
const unsigned long debounceDelay = 300;

void updateLCD(String line1, String line2) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

void setup() {
  Serial.begin(9600);
  BTSerial.begin(9600);
  gpsSerial.begin(9600);
  BTSerial.listen();

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(GPS_POWER, OUTPUT);

  digitalWrite(RELAY_PIN, HIGH);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(GPS_POWER, LOW);

  lcd.init();
  lcd.backlight();
  updateLCD("System Ready", "");

  Serial.println("Calibrating...");
  for (int i = 0; i < 50; i++) {
    xBase += analogRead(X_PIN);
    yBase += analogRead(Y_PIN);
    zBase += analogRead(Z_PIN);
    delay(10);
  }
  xBase /= 50;
  yBase /= 50;
  zBase /= 50;
  Serial.println("Calibration Complete!");
}

void loop() {
  bool buttonState = digitalRead(BUTTON_PIN);
  if (buttonState == LOW && lastButtonState == HIGH && (millis() - lastButtonPress > debounceDelay)) {
    lastButtonPress = millis();
    motorState = !motorState;
    digitalWrite(RELAY_PIN, motorState ? LOW : HIGH);
    updateLCD("Vehicle", motorState ? "ON" : "OFF");
    Serial.println(motorState ? "Vehicle Started (Button)" : "Vehicle Stopped (Button)");
    BTSerial.println(motorState ? "ALERT! Vehicle Started (Button)" : "ALERT! Vehicle Stopped (Button)");
  }
  lastButtonState = buttonState;

  int xValue = analogRead(X_PIN) - xBase;
  int yValue = analogRead(Y_PIN) - yBase;
  int zValue = analogRead(Z_PIN) - zBase;
  int motionMagnitude = sqrt(sq(xValue) + sq(yValue) + sq(zValue));

  static int lastMagnitude = 0;
  int change = abs(motionMagnitude - lastMagnitude);
  lastMagnitude = motionMagnitude;

  if (motionMagnitude > rashThreshold && change > 100 && (buzzerStartTime == 0 || millis() - buzzerStartTime > cooldownTime)) {
    buzzerStartTime = millis();
    updateLCD("ALERT!", "Intruder Detected!");
    Serial.println("ALERT! INTRUDER DETECTED!");
    BTSerial.println("ALERT! Intruder Detected");
    tone(BUZZER_PIN, 1000);
    buzzerState = true;

    gpsActive = true;
    locationTracked = false;
    digitalWrite(GPS_POWER, HIGH);
    Serial.println("GPS Activated...");
  }

  if (buzzerState && (millis() - buzzerStartTime >= buzzerDuration)) {
    buzzerState = false;
    noTone(BUZZER_PIN);
    updateLCD("System Stable", "");
  }

  if (gpsActive && !locationTracked) {
    gpsSerial.listen();
    unsigned long gpsStartTime = millis();
    while (millis() - gpsStartTime < 15000) {
      while (gpsSerial.available() > 0) {
        gps.encode(gpsSerial.read());
      }
      if (gps.location.isValid()) {
        break;
      }
    }
    BTSerial.listen();

    if (gps.location.isValid()) {
      float latitude = gps.location.lat();
      float longitude = gps.location.lng();
      Serial.print("Latitude: "); Serial.println(latitude, 6);
      Serial.print("Longitude: "); Serial.println(longitude, 6);
      updateLCD("Lat: " + String(latitude, 6), "Lon: " + String(longitude, 6));
      BTSerial.println("GPS Location:");
      BTSerial.print("Lat: "); BTSerial.println(latitude, 6);
      BTSerial.print("Lon: "); BTSerial.println(longitude, 6);
      delay(2000);
      String gmapsLink = "http://maps.google.com/?q=" + String(latitude, 6) + "," + String(longitude, 6);
      BTSerial.println("Google Maps Link:");
      BTSerial.println(gmapsLink);
      locationTracked = true;
    } else {
      Serial.println("GPS Fix Timeout");
    }
    gpsActive = false;
    digitalWrite(GPS_POWER, LOW);
    Serial.println("GPS Deactivated after tracking...");
  }

  if (BTSerial.available()) {
    String command = BTSerial.readStringUntil('\n');
    command.trim();
    if (command == "1") {
      motorState = true;
      digitalWrite(RELAY_PIN, LOW);
      updateLCD("Vehicle ON", "(BT Control)");
      Serial.println("Engine ON via Bluetooth");
      BTSerial.println("ALERT! Vehicle Started (Bluetooth)");
    } else if (command == "0") {
      motorState = false;
      digitalWrite(RELAY_PIN, HIGH);
      updateLCD("Vehicle OFF", "(BT Control)");
      Serial.println("Engine OFF via Bluetooth");
      BTSerial.println("ALERT! Vehicle Stopped (Bluetooth)");
    }
  }
}
