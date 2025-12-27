#include <WiFi.h>
#include <HTTPClient.h>

const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* serverUrl = "http://qnozn-109-87-57-218.a.free.pinggy.link/api/iot/measurements/";
const char* apiKey = "JRhVTu-2WtP5NPshU2MMj18ms6aRy8YxudwI7466V9U";

const int pot_pH = 34;
const int pot_Temp = 35;
const int pot_Turb = 32;
const int pot_Nit = 33;
const int btn_Send = 15;

const int led_Green = 25;
const int led_Red = 26;

float pH_value = 7.0;
float temperature = 20.0;
float turbidity = 10.0;
float nitrates = 5.0;

bool sendEnabled = false;
unsigned long lastSend = 0;
const long sendInterval = 10000;

void setup() {
  Serial.begin(115200);
  
  pinMode(led_Green, OUTPUT);
  pinMode(led_Red, OUTPUT);
  pinMode(btn_Send, INPUT_PULLUP);
  
  digitalWrite(led_Green, LOW);
  digitalWrite(led_Red, HIGH);
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  digitalWrite(led_Green, HIGH);
  digitalWrite(led_Red, LOW);
}

void loop() {
  readSensors();
  displayData();
  
  if (digitalRead(btn_Send) == LOW) {
    sendEnabled = !sendEnabled;
    if (sendEnabled) {
      digitalWrite(led_Green, HIGH);
      digitalWrite(led_Red, HIGH);
    } else {
      digitalWrite(led_Green, HIGH);
      digitalWrite(led_Red, LOW);
    }
    delay(500);
  }
  
  if (sendEnabled && millis() - lastSend >= sendInterval) {
    sendToServer();
    lastSend = millis();
  }
  
  delay(100);
}

void readSensors() {
  int raw_pH = analogRead(pot_pH);
  int raw_Temp = analogRead(pot_Temp);
  int raw_Turb = analogRead(pot_Turb);
  int raw_Nit = analogRead(pot_Nit);
  
  pH_value = map(raw_pH, 0, 4095, 40, 90) / 10.0;
  temperature = map(raw_Temp, 0, 4095, 50, 350) / 10.0;
  turbidity = map(raw_Turb, 0, 4095, 0, 100);
  nitrates = map(raw_Nit, 0, 4095, 0, 80);
  
  pH_value = constrain(pH_value, 4.0, 9.0);
  temperature = constrain(temperature, 5.0, 35.0);
  turbidity = constrain(turbidity, 0.0, 100.0);
  nitrates = constrain(nitrates, 0.0, 80.0);
}

void displayData() {
  static unsigned long lastDisplay = 0;
  if (millis() - lastDisplay < 1000) return;
  lastDisplay = millis();
  
  Serial.print("pH: ");
  Serial.print(pH_value, 1);
  Serial.print(" | Temp: ");
  Serial.print(temperature, 1);
  Serial.print("C | Turb: ");
  Serial.print(turbidity, 0);
  Serial.print(" | NO3: ");
  Serial.print(nitrates, 1);
  Serial.print(" | Auto: ");
  Serial.println(sendEnabled ? "ON" : "OFF");
}

void sendToServer() {
  if (WiFi.status() != WL_CONNECTED) return;
  
  HTTPClient http;
  http.begin(serverUrl);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-API-Key", apiKey);
  
  String jsonData = "{";
  jsonData += "\"ph\":" + String(pH_value, 2) + ",";
  jsonData += "\"temperature\":" + String(temperature, 2) + ",";
  jsonData += "\"turbidity\":" + String(turbidity, 1) + ",";
  jsonData += "\"oxygen\":" + String(6.5, 2) + ",";
  jsonData += "\"nitrates\":" + String(nitrates, 2);
  jsonData += "}";
  
  Serial.println("Sending: " + jsonData);
  
  int httpCode = http.POST(jsonData);
  
  if (httpCode > 0) {
    Serial.print("Response: ");
    Serial.println(httpCode);
    if (httpCode == 201) {
      Serial.println("Data saved to server!");
      blinkLED(led_Green, 3);
    }
  } else {
    Serial.print("Error: ");
    Serial.println(httpCode);
    blinkLED(led_Red, 3);
  }
  
  http.end();
}

void blinkLED(int pin, int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(pin, HIGH);
    delay(100);
    digitalWrite(pin, LOW);
    delay(100);
  }
}