#include <Arduino.h>
#line 1 "E:\\Project-I\\RFID_Dashboard\\RFID_Dashboard.ino"
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <SPI.h>
#include <MFRC522.h>
#include <ArduinoOTA.h>

// Wi-Fi Credentials
const char* ssid = "HEARTWARE";
const char* password = "Mani@0bottu";

#define RST_PIN 22
#define SS_PIN 5

// NEW HARDWARE PINS
#define BUZZER_PIN 4
#define RED_LED 14
#define GREEN_LED 13

MFRC522 mfrc522(SS_PIN, RST_PIN);
MFRC522::MIFARE_Key key;

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

bool writeMode = false;
String textToWrite = "";

#include "index.h"

#line 30 "E:\\Project-I\\RFID_Dashboard\\RFID_Dashboard.ino"
void notifyClients(String msg);
#line 34 "E:\\Project-I\\RFID_Dashboard\\RFID_Dashboard.ino"
void beep(int count);
#line 43 "E:\\Project-I\\RFID_Dashboard\\RFID_Dashboard.ino"
void handleWebSocketMessage(void *arg, uint8_t *data, size_t len);
#line 56 "E:\\Project-I\\RFID_Dashboard\\RFID_Dashboard.ino"
void onEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len);
#line 64 "E:\\Project-I\\RFID_Dashboard\\RFID_Dashboard.ino"
void setup();
#line 145 "E:\\Project-I\\RFID_Dashboard\\RFID_Dashboard.ino"
void loop();
#line 30 "E:\\Project-I\\RFID_Dashboard\\RFID_Dashboard.ino"
void notifyClients(String msg) {
  ws.textAll(msg);
}

void beep(int count) {
  for (int i=0; i<count; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(100);
    digitalWrite(BUZZER_PIN, LOW);
    if(i < count - 1) delay(100);
  }
}

void handleWebSocketMessage(void *arg, uint8_t *data, size_t len) {
  AwsFrameInfo *info = (AwsFrameInfo*)arg;
  if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
    data[len] = 0;
    String message = (char*)data;
    if (message.startsWith("WRITE:")) {
      writeMode = true;
      textToWrite = message.substring(6);
      Serial.println("Entering Write Mode. Waiting for card... Data: " + textToWrite);
    }
  }
}

void onEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
  if (type == WS_EVT_DATA) {
    handleWebSocketMessage(arg, data, len);
  }
}

bool scannerWorking = false;

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, HIGH); // Red means standby
  
  // Connect to Wi-Fi
  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_8_5dBm); // Save power to prevent brownouts
  WiFi.begin(ssid, password);
  
  Serial.print("Connecting to Wi-Fi");
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if(WiFi.status() == WL_CONNECTED) {
    Serial.println("\nConnected to Wi-Fi!");
    Serial.print("Dashboard URL: http://");
    Serial.println(WiFi.localIP());
    
    // Turn on Built-in Blue LED to indicate Wi-Fi connection
    pinMode(2, OUTPUT);
    digitalWrite(2, HIGH);
  } else {
    Serial.println("\nFailed to connect to Wi-Fi. Check SSID and Password.");
  }

  // Setup OTA (Over-The-Air) Updates
  ArduinoOTA.setHostname("esp32-rfid");
  ArduinoOTA.begin();

  // Wait 1 second for power to stabilize before RFID
  delay(1000);

  // Now start SPI and RFID
  SPI.begin();
  mfrc522.PCD_Init();
  
  Serial.println("\n--- RFID SELF-TEST ---");
  byte v = mfrc522.PCD_ReadRegister(mfrc522.VersionReg);
  Serial.print("Firmware Version: 0x");
  Serial.print(v, HEX);
  if (v == 0x00 || v == 0xFF) {
    Serial.println(" = (unknown)\nWARNING: Communication failure, is the MFRC522 properly connected?");
    scannerWorking = false;
  } else {
    Serial.println();
    scannerWorking = true;
  }
  Serial.println("----------------------\n");
  
  // Default MIFARE key
  for (byte i = 0; i < 6; i++) {
    key.keyByte[i] = 0xFF;
  }
  


  // Connected! One quick beep.
  beep(1);

  // Start Web Server
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(200, "text/html", index_html);
  });

  ws.onEvent(onEvent);
  server.addHandler(&ws);
  server.begin();
  
  Serial.println("Ready. Server running.");
}

void loop() {
  ArduinoOTA.handle(); // Handle wireless code uploads
  ws.cleanupClients();

  // ONLY attempt to read if the scanner actually initialized successfully!
  // Otherwise, the MFRC522 library will freeze the ESP32 while trying to talk to a dead SPI bus!
  if (!scannerWorking) {
    delay(100);
    return;
  }

  // Look for new cards
  if (!mfrc522.PICC_IsNewCardPresent() || !mfrc522.PICC_ReadCardSerial()) {
    delay(50);
    return;
  }

  Serial.println("Card Tapped!");
  
  // Turn off red, turn on green, beep twice!
  digitalWrite(RED_LED, LOW);
  digitalWrite(GREEN_LED, HIGH);
  beep(2);
  
  // Get UID
  String uid = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    uid += String(mfrc522.uid.uidByte[i] < 0x10 ? "0" : "");
    uid += String(mfrc522.uid.uidByte[i], HEX);
    uid.toUpperCase();
  }
  
  byte blockAddr = 4; // Block 4 (Sector 1, first block)
  
  if (writeMode) {
    // WRITE LOGIC
    MFRC522::StatusCode status;
    status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, blockAddr, &key, &(mfrc522.uid));
    if (status != MFRC522::STATUS_OK) {
      Serial.println("Auth failed for write");
      notifyClients("{\"type\":\"write_fail\"}");
    } else {
      byte dataBlock[16] = {0};
      textToWrite.getBytes(dataBlock, 16);
      
      status = mfrc522.MIFARE_Write(blockAddr, dataBlock, 16);
      if (status == MFRC522::STATUS_OK) {
        Serial.println("Write success");
        notifyClients("{\"type\":\"write_success\"}");
      } else {
        Serial.println("Write failed");
        notifyClients("{\"type\":\"write_fail\"}");
      }
    }
    writeMode = false; // reset mode
  } else {
    // READ LOGIC
    MFRC522::StatusCode status;
    byte buffer[18];
    byte size = sizeof(buffer);
    
    status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, blockAddr, &key, &(mfrc522.uid));
    String readData = "Auth Failed / Empty";
    
    if (status == MFRC522::STATUS_OK) {
      status = mfrc522.MIFARE_Read(blockAddr, buffer, &size);
      if (status == MFRC522::STATUS_OK) {
        readData = "";
        for (byte i = 0; i < 16; i++) {
          if (buffer[i] >= 32 && buffer[i] <= 126) {
            readData += (char)buffer[i];
          }
        }
        if (readData.length() == 0) readData = "(Empty Block)";
      }
    }
    
    // Send to clients
    String json = "{\"type\":\"scan\",\"uid\":\"" + uid + "\",\"text\":\"" + readData + "\"}";
    notifyClients(json);
  }

  // Restore LEDs
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, HIGH);

  // Halt and stop crypto so we don't spam read the same tap infinitely
  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
}

