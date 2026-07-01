#include <Arduino.h>
#line 1 "E:\\Project-I\\Blink\\Blink.ino"
// ESP32 Blink Test
// Blinks the onboard LED on GPIO 2

#define LED_PIN 2  // Onboard LED on most ESP32 DevKit boards

#line 6 "E:\\Project-I\\Blink\\Blink.ino"
void setup();
#line 12 "E:\\Project-I\\Blink\\Blink.ino"
void loop();
#line 6 "E:\\Project-I\\Blink\\Blink.ino"
void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  Serial.println("ESP32 Blink Test Started!");
}

void loop() {
  digitalWrite(LED_PIN, HIGH);  // LED ON
  Serial.println("LED ON");
  delay(1000);

  digitalWrite(LED_PIN, LOW);   // LED OFF
  Serial.println("LED OFF");
  delay(1000);
}

