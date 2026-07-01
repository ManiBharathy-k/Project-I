#include <WiFi.h>
#include <WebServer.h>

const char* ap_ssid = "RFID-Scanner";
const char* ap_password = "12345678";

WebServer server(80);

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("Starting AP...");
  WiFi.mode(WIFI_AP);
  bool result = WiFi.softAP(ap_ssid, ap_password);
  
  if (result) {
    Serial.println("AP Started!");
    Serial.print("IP: ");
    Serial.println(WiFi.softAPIP());
  } else {
    Serial.println("AP FAILED!");
  }

  server.on("/", []() {
    server.send(200, "text/html", "<h1>ESP32 AP Works!</h1>");
  });
  server.begin();
  Serial.println("Server started!");
}

void loop() {
  server.handleClient();
  delay(10);
}
