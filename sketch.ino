// Smart Environmental Hazard Detection System - ESP32 + ThingSpeak

#include <WiFi.h>
#include <HTTPClient.h>

// WiFi Config (Wokwi Virtual WiFi)
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// ThingSpeak Config
const char* server = "http://api.thingspeak.com";
const char* apiKey = "R88DB98F3NR00NSJ";

// Pin Definitions (based on your diagram.json)
const int gasSensorPin = 34;  // MQ-2 AOUT -> GPIO34 (ADC)
const int ledPin = 12;        // LED -> GPIO12
const int buzzerPin = 13;     // Buzzer -> GPIO13

// Settings
const int gasThreshold = 1500;
const unsigned long uploadInterval = 15000;

// Variables
unsigned long lastUploadTime = 0;
int gasLevel = 0;
int alarmStatus = 0;
float dangerPercent = 0;

void setup() {
  Serial.begin(115200);
  Serial.println("\n=== Gas Leakage Detection System ===\n");
  
  pinMode(ledPin, OUTPUT);
  pinMode(buzzerPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  digitalWrite(buzzerPin, LOW);
  
  connectWiFi();
  Serial.println("System Ready!\n");
}

void loop() {
  gasLevel = analogRead(gasSensorPin);
  dangerPercent = (gasLevel / 4095.0) * 100.0;
  
  if (gasLevel > gasThreshold) {
    alarmStatus = 1;
    digitalWrite(ledPin, HIGH);
    tone(buzzerPin, 1000);
    Serial.print("WARNING! Gas Level: ");
    Serial.print(gasLevel);
    Serial.print(" (");
    Serial.print(dangerPercent, 1);
    Serial.println("%) - DANGER!");
  } else {
    alarmStatus = 0;
    digitalWrite(ledPin, LOW);
    noTone(buzzerPin);
    Serial.print("Safe. Gas Level: ");
    Serial.print(gasLevel);
    Serial.print(" (");
    Serial.print(dangerPercent, 1);
    Serial.println("%)");
  }
  
  if (millis() - lastUploadTime >= uploadInterval) {
    uploadToThingSpeak();
    lastUploadTime = millis();
  }
  
  delay(1000);
}

void connectWiFi() {
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println(" Connected!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println(" Failed!");
  }
}

void uploadToThingSpeak() {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
    return;
  }
  
  HTTPClient http;
  
  // Field1: gas_level, Field2: danger_percent, Field3: alarm
  String url = String(server) + "/update?api_key=" + apiKey;
  url += "&field1=" + String(gasLevel);
  url += "&field2=" + String(dangerPercent, 1);
  url += "&field3=" + String(alarmStatus);
  
  Serial.println("\n--- Uploading to ThingSpeak ---");
  
  http.begin(url);
  int httpCode = http.GET();
  
  if (httpCode > 0) {
    Serial.print("Entry: ");
    Serial.println(http.getString());
    Serial.println("Upload successful!");
  } else {
    Serial.print("Upload failed: ");
    Serial.println(httpCode);
  }
  
  http.end();
  Serial.println("-------------------------------\n");
}



