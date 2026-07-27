#include <WiFi.h>
#include <HTTPClient.h>
#include <Ultrasonic.h>
#include <WebServer.h>

// Wi-Fi credentials -- fill in your own network before flashing
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Central (parent) node's IP and endpoints
const char* parentEndpointSensor = "http://10.0.0.56/sensorData";
const char* parentEndpointOn = "http://10.0.0.56/ledOn";
const char* parentEndpointOff = "http://10.0.0.56/ledOff";

const int trigPin = 13;
const int echoPin = 12;
const int buzzerPin = 5;
const int buttonPin = 14;

bool isBuzzerOn = false;
bool stopMeasurements = false;

unsigned long lastSendTime = 0;          // Last time data was sent
unsigned long lastWifiCheckTime = 0;     // Last Wi-Fi check time
const unsigned long sendInterval = 2000; // Interval for sending data in ms
const unsigned long wifiCheckInterval = 500; // Interval for checking Wi-Fi status in ms

WebServer server(80);

void setup() {
  Serial.begin(115200);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(buttonPin, INPUT_PULLUP);
  digitalWrite(buzzerPin, LOW);

  // Connect to Wi-Fi
  Serial.print("Connecting to Wi-Fi...");
  WiFi.begin(ssid, password);

  // Handle non-blocking Wi-Fi connection
  while (WiFi.status() != WL_CONNECTED) {
    unsigned long currentTime = millis();
    if (currentTime - lastWifiCheckTime >= wifiCheckInterval) {
      lastWifiCheckTime = currentTime;
      Serial.print(".");
    }
  }
  Serial.println("\nWi-Fi connected!");

  // Setup HTTP server
  server.on("/reset", handleResetRequest);
  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();

  if (digitalRead(buttonPin) == LOW) {
    resetBuzzer();
  }

  if (stopMeasurements) {
    return;
  }

  measureAndSendDistance();
}

// Measure distance and send data if valid
void measureAndSendDistance() {
  float distance = getDistance();

  if (distance < 0) {
    // Invalid distance reading, skip further processing
    return;
  }

  // Trigger alert if distance <= 3 inches
  if (distance <= 3.0 && !isBuzzerOn) {
    activateBuzzer();
    notifyParentLEDon();
    stopMeasurements = true; // Stop further measurements
  }

  // Send distance data to central node at regular intervals
  unsigned long currentTime = millis();
  if (currentTime - lastSendTime >= sendInterval) {
    lastSendTime = currentTime;
    sendSensorData(distance);
  }
}

// Get distance from ultrasonic sensor
float getDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000); // Timeout after 30ms

  if (duration > 0) {
    float distance = duration * 0.0133; // Convert duration to inches
    Serial.print("Distance: ");
    Serial.print(distance);
    Serial.println(" inches");
    return distance;
  } else {
    Serial.println("No valid reading from sensor.");
    return -1.0; // Indicate invalid reading
  }
}

// Activate buzzer
void activateBuzzer() {
  tone(buzzerPin, 2000);
  isBuzzerOn = true;
  Serial.println("Buzzer activated.");
}

// Notify central node to turn on LED
void notifyParentLEDon() {
  sendRequest(parentEndpointOn);
}

// Notify central node to turn off LED
void notifyParentLEDoff() {
  sendRequest(parentEndpointOff);
}

// Handle reset request from central node
void handleResetRequest() {
  resetBuzzer();
  server.send(200, "text/plain", "Buzzer reset!");
}

// Reset buzzer and resume measurements
void resetBuzzer() {
  noTone(buzzerPin);
  isBuzzerOn = false;
  stopMeasurements = false;
  notifyParentLEDoff();
  Serial.println("Buzzer reset and measurements resumed.");
}

// Send distance to central node
void sendSensorData(float distance) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String url = String(parentEndpointSensor) + "?distance=" + String(distance, 2);
    http.begin(url);

    int httpResponseCode = http.GET();
    http.end();

    if (httpResponseCode == 200) {
      Serial.println("Sensor data sent to central node: " + String(distance, 2));
    } else {
      Serial.println("Failed to send sensor data to central node.");
    }
  }
}

// Generic function to send HTTP GET request
void sendRequest(const char* endpoint) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(endpoint);

    int httpResponseCode = http.GET();
    http.end();

    if (httpResponseCode == 200) {
      Serial.println(String("Request sent to ") + endpoint);
    } else {
      Serial.println(String("Failed to send request to ") + endpoint);
    }
  }
}
