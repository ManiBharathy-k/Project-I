void setup() {
  // Initialize the built-in LED pin as an output
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
}

void loop() {
  // ESP8266 built-in LEDs are usually Active-LOW (LOW = ON)
  digitalWrite(LED_BUILTIN, LOW);   // Turn the LED on
  Serial.println("LED ON");
  delay(100);                       // Wait 100ms
  
  digitalWrite(LED_BUILTIN, HIGH);  // Turn the LED off
  Serial.println("LED OFF");
  delay(100);                       // Wait 100ms
}
