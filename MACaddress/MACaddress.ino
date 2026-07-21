#include <WiFi.h>

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  // Initialize Wi-Fi in Station Mode
  WiFi.mode(WIFI_STA);
  delay(100); // Give hardware time to boot Wi-Fi MAC
  
  Serial.println("\n-------------------------------------------");
  Serial.print("ESP32 Board MAC Address: ");
  Serial.println(WiFi.macAddress());
  Serial.println("-------------------------------------------");
}

void loop() {
  // Nothing to do here
}