#include <WiFi.h>
#include <PubSubClient.h>
#include <ESP32Servo.h> // REQUIRED: Install this library

// 1. Network & Server Settings
const char* ssid = "YOUR_WIFI_SSID";         
const char* password = "YOUR_WIFI_PASSWORD"; 
const char* mqtt_server = "34.xx.xx.xx"; // Replace with your external IP

//  2. Pin Definitions
const int trigPin = 5;
const int echoPin = 18;
const int pirPin = 13;   // New: PIR Motion Sensor
const int servoPin = 14; // New: Servo Motor

// 3. Configuration
const int BIN_HEIGHT_CM = 50; 
const int SERVO_OPEN_ANGLE = 90;  // to open lid
const int SERVO_CLOSE_ANGLE = 0;  // to close lid
const int LID_OPEN_DURATION = 3000;

// 4. Timing Variables
unsigned long lastMsgTime = 0;
const long interval = 5000; // Publish every 5 seconds
unsigned long lidTimer = 0;
bool isLidOpen = false;

// 5. Objects
WiFiClient espClient;
PubSubClient client(espClient);
Servo lidServo;

void setup() {
  Serial.begin(115200);

  // Configure Pins
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(pirPin, INPUT);

  // Configure Servo
  lidServo.attach(servoPin);
  lidServo.write(SERVO_CLOSE_ANGLE); // Start closed

  // Connect to WiFi & MQTT
  setup_wifi();
  client.setServer(mqtt_server, 1883);
}

void setup_wifi() {
  delay(10);
  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    String clientId = "ESP32Client-";
    clientId += String(random(0xffff), HEX);
    if (client.connect(clientId.c_str(), "student", "usm2026")) {
      Serial.println("connected");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      delay(5000);
    }
  }
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  // Part A: Pir & Servo Logic (Always Active)
  int motionDetected = digitalRead(pirPin);

  // 1. If motion detected and lid is closed -> Open it
  if (motionDetected == HIGH && !isLidOpen) {
    Serial.println("Motion Detected! Opening Lid.");
    lidServo.write(SERVO_OPEN_ANGLE);
    isLidOpen = true;
    lidTimer = millis(); // Reset the timer
  }

  // 2. Keep the lid open if motion continues
  if (motionDetected == HIGH && isLidOpen) {
    lidTimer = millis(); // Reset timer to keep it open longer
  }

  // 3. If time is up -> Close it
  if (isLidOpen && (millis() - lidTimer > LID_OPEN_DURATION)) {
    Serial.println("Closing Lid.");
    lidServo.write(SERVO_CLOSE_ANGLE);
    isLidOpen = false;
  }

  // Part B: Ultrasonic & Mqtt (Runs Every 5 Seconds)
  unsigned long now = millis();
  if (now - lastMsgTime > interval) {
    lastMsgTime = now;
    
    // Only measure if lid is closed (to avoid sensor reading the lid itself or open air)
    // Optional: Remove the '!isLidOpen' check if your sensor is mounted on the body, not the lid.
    if (!isLidOpen) { 
        readAndPublishSensorData();
    }
  }
}

void readAndPublishSensorData() {
  // Clear trigger
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  // Send pulse
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  // Read echo
  long duration = pulseIn(echoPin, HIGH);
  int distance = duration * 0.034 / 2;

  // Calculate percentage
  int fillLevel = map(distance, 0, BIN_HEIGHT_CM, 100, 0);
  fillLevel = constrain(fillLevel, 0, 100);

  Serial.print("Dist: "); Serial.print(distance);
  Serial.print("cm | Fill: "); Serial.println(fillLevel);

  // Publish
  String payload = "{\"binId\": \"bin_001\", \"fillLevel\": " + String(fillLevel) + "}";
  client.publish("dustbin/data", payload.c_str());
}

