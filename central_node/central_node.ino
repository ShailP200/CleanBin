#include <WiFi.h>
#include <WebServer.h>
#include <LiquidCrystal.h>
#include <HTTPClient.h>

// Wi-Fi credentials -- fill in your own network before flashing
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

WebServer server(80);

// LCD pin definitions
const int rs = 4, en = 2, d4 = 27, d5 = 26, d6 = 25, d7 = 23;
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);

const int ledPin = 5;             // LED pin
const int buzzerPin = 18;         // Buzzer pin
const int buttonDisplayPin = 17;  // Button for toggling LCD display

bool isLEDOn = false;
bool isBuzzerOn = false;
bool isDisplayingSensorData = false;   // Tracks whether sensor data is displayed
String currentDistance = "No Data";    // Tracks the latest distance received
bool lastDisplayState = false;         // Tracks the previous display state to avoid redundant updates

unsigned long lastButtonPressTime = 0;
const unsigned long debounceDelay = 50;

unsigned long lastLCDUpdate = 0;
const unsigned long lcdInitDelay = 2000; // Simulated delay for LCD initialization
bool lcdInitDone = false;

unsigned long lastWiFiCheck = 0;
const unsigned long wifiRetryDelay = 500;
bool wifiConnectedLogged = false;

// IFTTT webhook URL -- fill in your own key before flashing
const char* iftttUrl = "https://maker.ifttt.com/trigger/CleanBin/with/key/YOUR_IFTTT_KEY";

void setup() {
  Serial.begin(115200);

  // Initialize pins
  pinMode(ledPin, OUTPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(buttonDisplayPin, INPUT_PULLUP);
  digitalWrite(ledPin, LOW);
  digitalWrite(buzzerPin, LOW);

  // Initialize LCD
  lcd.begin(16, 2);
  lcd.print("Initializing...");
  lastLCDUpdate = millis();

  // Connect to Wi-Fi
  WiFi.begin(ssid, password);
  lastWiFiCheck = millis();

  // Start server
  server.on("/ledOn", handleLEDon);
  server.on("/ledOff", handleLEDoff);
  server.on("/sensorData", handleSensorData);
  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  // Handle LCD initialization delay
  if (!lcdInitDone && millis() - lastLCDUpdate >= lcdInitDelay) {
    lcd.clear();
    lcd.print("CleanBin");
    lcdInitDone = true;
    Serial.println("LCD initialized.");
  }

  // Handle Wi-Fi connection retry delay
  if (WiFi.status() != WL_CONNECTED && millis() - lastWiFiCheck >= wifiRetryDelay) {
    Serial.print(".");
    lastWiFiCheck = millis();
  } else if (WiFi.status() == WL_CONNECTED && !wifiConnectedLogged) {
    Serial.println("\nWi-Fi connected!");
    wifiConnectedLogged = true;
  }

  server.handleClient();
  handleDisplayButton();

  // Update LCD based on the toggle state only when necessary
  if (isDisplayingSensorData && lastDisplayState != isDisplayingSensorData) {
    updateLCDWithSensorData(currentDistance);
    lastDisplayState = isDisplayingSensorData;
  } else if (!isDisplayingSensorData && lastDisplayState != isDisplayingSensorData) {
    displayCleanBin();
    lastDisplayState = isDisplayingSensorData;
  }

  // Check and send IFTTT notification
  if (isLEDOn && isBuzzerOn) {
    sendIFTTTNotification();
  }
}

// Handle request to turn LED on
void handleLEDon() {
  toggleLED(true);
  toggleBuzzer(true);
  server.send(200, "text/plain", "LED and Buzzer turned on.");
}

// Handle request to turn LED off
void handleLEDoff() {
  toggleLED(false);
  toggleBuzzer(false);
  server.send(200, "text/plain", "LED and Buzzer turned off.");
}

// Handle request to update sensor data
void handleSensorData() {
  if (server.hasArg("distance")) {
    currentDistance = server.arg("distance");
    Serial.println("Received sensor data: " + currentDistance);

    if (isDisplayingSensorData) {
      updateLCDWithSensorData(currentDistance);
    }
  } else {
    server.send(400, "text/plain", "No sensor data received.");
  }
}

// Toggle LED state
void toggleLED(bool state) {
  isLEDOn = state;
  digitalWrite(ledPin, isLEDOn ? HIGH : LOW);
  Serial.println(isLEDOn ? "LED ON" : "LED OFF");
}

// Toggle Buzzer state
void toggleBuzzer(bool state) {
  isBuzzerOn = state;
  digitalWrite(buzzerPin, isBuzzerOn ? HIGH : LOW);
  Serial.println(isBuzzerOn ? "Buzzer ON" : "Buzzer OFF");
}

// Send notification to IFTTT webhook
void sendIFTTTNotification() {
  static bool notificationSent = false;
  if (!notificationSent) {
    if (WiFi.status() == WL_CONNECTED) {
      HTTPClient http;
      String iftttUrlWithValue = String(iftttUrl) + "?value1=1";
      http.begin(iftttUrlWithValue);

      int httpResponseCode = http.GET();
      if (httpResponseCode > 0) {
        Serial.println("IFTTT Notification sent successfully with value 1.");
      } else {
        Serial.println("Error sending IFTTT Notification.");
      }
      http.end();
    } else {
      Serial.println("Wi-Fi not connected. Cannot send IFTTT Notification.");
    }
    notificationSent = true;
  }
}

// Handle button for toggling LCD display
void handleDisplayButton() {
  static bool buttonPrevState = HIGH;
  bool buttonState = digitalRead(buttonDisplayPin);
  unsigned long currentTime = millis();

  if (buttonState == LOW && buttonPrevState == HIGH && currentTime - lastButtonPressTime > debounceDelay) {
    lastButtonPressTime = currentTime;
    isDisplayingSensorData = !isDisplayingSensorData;
    Serial.println(isDisplayingSensorData ? "LCD set to display sensor data." : "LCD set to display 'CleanBin'.");
  }

  buttonPrevState = buttonState;
}

// Update LCD with sensor data
void updateLCDWithSensorData(String distance) {
  lcd.clear();
  float dist = distance.toFloat();

  if (dist > 24) {
    lcd.print("100% empty");
  } else if (dist <= 24 && dist > 22) {
    lcd.print("90% empty");
  } else if (dist <= 22 && dist > 18) {
    lcd.print("80% empty");
  } else if (dist <= 18 && dist > 16) {
    lcd.print("70% empty");
  } else if (dist <= 16 && dist > 14) {
    lcd.print("Trash 50% Full");
  } else if (dist <= 14 && dist > 12) {
    lcd.print("Trash 60% Full");
  } else if (dist <= 12 && dist > 9) {
    lcd.print("Trash 70% Full");
  } else if (dist <= 9 && dist > 6) {
    lcd.print("Trash 80% Full");
  } else if (dist <= 6 && dist > 3) {
    lcd.print("Trash 90% Full");
  } else if (dist <= 3) {
    lcd.print("Trash Can Full");
  }

  Serial.println("Updated LCD with sensor data: " + distance);
}

// Display idle screen
void displayCleanBin() {
  lcd.clear();
  lcd.print("CleanBin");
  Serial.println("LCD set to display 'CleanBin'.");
}
