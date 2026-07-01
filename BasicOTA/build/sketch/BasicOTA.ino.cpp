#include <Arduino.h>
#line 1 "E:\\Project-I\\BasicOTA\\BasicOTA.ino"
#include <WiFi.h>
#include <ArduinoOTA.h>

#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif

const char* ssid = "HEARTWARE";
const char* password = "Mani@0bottu";

#line 11 "E:\\Project-I\\BasicOTA\\BasicOTA.ino"
void setup();
#line 43 "E:\\Project-I\\BasicOTA\\BasicOTA.ino"
void loop();
#line 11 "E:\\Project-I\\BasicOTA\\BasicOTA.ino"
void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  Serial.println("Booting...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  
  while (WiFi.waitForConnectResult() != WL_CONNECTED) {
    Serial.println("Connection Failed! Rebooting...");
    delay(5000);
    ESP.restart();
  }

  // ── OTA Setup ──────────────────────────────────────────────
  ArduinoOTA.setHostname("ESP32-NewBoard");
  ArduinoOTA.setPassword("ota1234");
  
  ArduinoOTA.onStart([]() { Serial.println("Start OTA"); });
  ArduinoOTA.onEnd([]() { Serial.println("\nEnd"); });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("Progress: %u%%\r", (progress / (total / 100)));
  });
  ArduinoOTA.onError([](ota_error_t error) { Serial.printf("Error[%u]\n", error); });
  
  ArduinoOTA.begin();
  
  Serial.println("Ready!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  // Blink the LED without blocking OTA (using millis)
  static unsigned long lastMillis = 0;
  if (millis() - lastMillis >= 1000) {
    lastMillis = millis();
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
  }
  
  ArduinoOTA.handle();
}

