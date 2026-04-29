#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

#define TRIG_PIN 5
#define ECHO_PIN 18

int ledPin = 4;
int motorPin = 19;
int waterPin = 34;

// WiFi
const char* ssid = "Gopss...🖤🦋";
const char* password = "Gopss@2006";

// Firebase base URL only
String firebaseHost = "https://aqualure-pro-default-rtdb.asia-southeast1.firebasedatabase.app";

void connectWiFi() {
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi Connected!");
}

int firebasePut(String path, String value) {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient https;
  String url = firebaseHost + path + ".json";

  int httpCode = -999;

  if (https.begin(client, url)) {
    https.addHeader("Content-Type", "application/json");

    httpCode = https.PUT(value);

    String response = https.getString();

    Serial.print("PUT ");
    Serial.print(path);
    Serial.print(" -> ");
    Serial.print(value);
    Serial.print(" | HTTP: ");
    Serial.println(httpCode);

    Serial.print("Response: ");
    Serial.println(response);

    https.end();
  } else {
    Serial.println("HTTPS begin failed");
  }

  return httpCode;
}

// NEW: Read value from Firebase
String firebaseGet(String path) {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient https;
  String url = firebaseHost + path + ".json";

  String response = "";

  if (https.begin(client, url)) {
    int httpCode = https.GET();

    Serial.print("GET ");
    Serial.print(path);
    Serial.print(" | HTTP: ");
    Serial.println(httpCode);

    if (httpCode > 0) {
      response = https.getString();
      Serial.print("Response: ");
      Serial.println(response);
    }

    https.end();
  } else {
    Serial.println("HTTPS GET begin failed");
  }

  return response;
}

float readDistance() {
  long duration;

  // Ensure clean trigger pulse
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(5);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Wait for echo, timeout after 30ms
  duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {
    return -1.0;
  }

  float distance = duration * 0.0343 / 2.0;

  // Reject impossible values
  if (distance < 2 || distance > 400) {
    return -1.0;
  }

  return distance;
}

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(ledPin, OUTPUT);
  pinMode(motorPin, OUTPUT);
  pinMode(waterPin, INPUT);

  // UPDATED: default attraction OFF
  digitalWrite(ledPin, LOW);
  digitalWrite(motorPin, LOW);

  connectWiFi();
}

void loop() {
  float distance = readDistance();
  int waterValue = analogRead(waterPin);

  bool fishDetected = false;
  bool waterPresence = false;

  // NEW: read attraction command from Firebase
  String attractionValue = firebaseGet("/AquaLurePro/device1/control/attraction");
  bool attractionOn = false;

  if (attractionValue == "true") {
    attractionOn = true;
  } else {
    attractionOn = false;
  }

  // Fish detection logic
  if (distance != -1.0 && distance >= 3 && distance <= 25) {
    fishDetected = true;
  } else {
    fishDetected = false;
  }

  // Water presence logic
  if (waterValue > 1500) {
    waterPresence = true;
  } else {
    waterPresence = false;
  }

  // NEW: control motor and LED from app/Firebase
  if (attractionOn) {
    digitalWrite(ledPin, HIGH);
    digitalWrite(motorPin, HIGH);
  } else {
    digitalWrite(ledPin, LOW);
    digitalWrite(motorPin, LOW);
  }

  // Serial Monitor output
  Serial.print("Distance: ");
  if (distance == -1.0) {
    Serial.print("No Echo");
  } else {
    Serial.print(distance);
    Serial.print(" cm");
  }

  Serial.print(" | Water Value: ");
  Serial.print(waterValue);

  Serial.print(" | Fish Detected: ");
  Serial.print(fishDetected ? "YES" : "NO");

  Serial.print(" | Water Presence: ");
  Serial.print(waterPresence ? "YES" : "NO");

  Serial.print(" | Attraction: ");
  Serial.println(attractionOn ? "ON" : "OFF");

  // Send sensor data to Firebase
  firebasePut("/AquaLurePro/device1/sensorData/distance", String(distance, 2));
  firebasePut("/AquaLurePro/device1/sensorData/waterValue", String(waterValue));
  firebasePut("/AquaLurePro/device1/sensorData/fishDetected", fishDetected ? "true" : "false");
  firebasePut("/AquaLurePro/device1/sensorData/waterPresence", waterPresence ? "true" : "false");

  Serial.println("-----------------------------------");

  delay(2000);
}