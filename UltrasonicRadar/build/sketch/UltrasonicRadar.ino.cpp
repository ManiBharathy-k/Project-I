#include <Arduino.h>
#line 1 "E:\\Project-I\\UltrasonicRadar\\UltrasonicRadar.ino"
// ═══════════════════════════════════════════════════════════
//  ESP32 Ultrasonic Radar — Web Dashboard
//  Sensor: HC-SR04  |  Board: ESP32 DevKit (COM3)
//
//  WIRING:
//    HC-SR04 VCC  →  ESP32 Vin (5V)
//    HC-SR04 GND  →  ESP32 GND
//    HC-SR04 TRIG →  ESP32 GPIO 5
//    HC-SR04 ECHO →  ESP32 GPIO 18
//    BUZZER (+)   →  ESP32 GPIO 25
//    BUZZER (-)   →  ESP32 GND
//
//  HOW TO USE:
//    1. Flash this sketch
//    2. Make sure ESP32 is on same WiFi: HEARTWARE_5G
//    3. Check Serial Monitor for IP address
//    4. Open browser → http://<IP shown in Serial Monitor>
// ═══════════════════════════════════════════════════════════

#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoOTA.h>

// ── Sensor, Buzzer & RGB LED Pins ───────────────────────────
#define TRIG_PIN      5
#define ECHO_PIN      18
#define BUZZER_PIN    25
#define BUZZER2_PIN   26    // Second buzzer for chords!
#define LED_R_PIN     27    // RGB Red
#define LED_G_PIN     32    // RGB Green
#define LED_B_PIN     33    // RGB Blue
#define MAX_DIST      200   // Max range in cm
#define PING_COOLDOWN 600   // Min ms between pings

// ── WiFi Station (Home Network) ──────────────────────────────
const char* WIFI_SSID = "HEARTWARE";
const char* WIFI_PASS = "Mani@0bottu";

WebServer server(80);

unsigned long lastPingTime = 0;

// ── Sonar Ping Sound ─────────────────────────────────────────
// Polyphonic submarine ping — plays a chord using two buzzers
#line 45 "E:\\Project-I\\UltrasonicRadar\\UltrasonicRadar.ino"
void sonarPing(float distanceCm);
#line 67 "E:\\Project-I\\UltrasonicRadar\\UltrasonicRadar.ino"
float getRawDistance();
#line 79 "E:\\Project-I\\UltrasonicRadar\\UltrasonicRadar.ino"
float measureDistance();
#line 289 "E:\\Project-I\\UltrasonicRadar\\UltrasonicRadar.ino"
void updateLEDs(float dist);
#line 306 "E:\\Project-I\\UltrasonicRadar\\UltrasonicRadar.ino"
void handleRoot();
#line 310 "E:\\Project-I\\UltrasonicRadar\\UltrasonicRadar.ino"
void handleDistance();
#line 321 "E:\\Project-I\\UltrasonicRadar\\UltrasonicRadar.ino"
void setup();
#line 399 "E:\\Project-I\\UltrasonicRadar\\UltrasonicRadar.ino"
void loop();
#line 45 "E:\\Project-I\\UltrasonicRadar\\UltrasonicRadar.ino"
void sonarPing(float distanceCm) {
  unsigned long now = millis();
  if (now - lastPingTime < PING_COOLDOWN) return;
  lastPingTime = now;

  // Map distance to frequency: close = high, far = low
  int freq1 = map((int)distanceCm, 0, MAX_DIST, 2000, 500);
  freq1 = constrain(freq1, 500, 2000);

  // Calculate the second frequency to make a chord! 
  // Multiplying by 1.5 creates a "Perfect Fifth" interval which sounds very sci-fi
  int freq2 = freq1 * 1.5;

  // Play both at the EXACT same time!
  tone(BUZZER_PIN, freq1, 150);
  tone(BUZZER2_PIN, freq2, 150);
  delay(150);
  noTone(BUZZER_PIN);
  noTone(BUZZER2_PIN);
}

// ── Measure Distance ─────────────────────────────────────────
float getRawDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  // timeout 30000us
  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (!duration) return -1;
  return duration * 0.01715f;
}

float measureDistance() {
  // Take 3 readings to filter out WiFi interrupt spikes
  float readings[3];
  int validCount = 0;
  
  for (int i = 0; i < 3; i++) {
    float d = getRawDistance();
    if (d > 0 && d <= MAX_DIST) {
      readings[validCount++] = d;
    }
    delay(5); // Wait for echoes to die down before next ping
  }

  // If no valid readings, return -1 (CLEAR)
  if (validCount == 0) return -1;
  if (validCount == 1) return readings[0];
  if (validCount == 2) return (readings[0] + readings[1]) / 2.0f;
  
  // Sort 3 readings to find the median (middle) value
  if (readings[0] > readings[1]) { float t = readings[0]; readings[0] = readings[1]; readings[1] = t; }
  if (readings[1] > readings[2]) { float t = readings[1]; readings[1] = readings[2]; readings[2] = t; }
  if (readings[0] > readings[1]) { float t = readings[0]; readings[0] = readings[1]; readings[1] = t; }
  
  return readings[1]; // Return the median!
}

// ── Web Page (stored in Flash) ────────────────────────────────
const char PAGE[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32 Radar</title>
<style>
*{margin:0;padding:0;box-sizing:border-box}
body{background:#000;display:flex;flex-direction:column;align-items:center;justify-content:center;min-height:100vh;font-family:'Courier New',monospace;color:#00ff41;overflow:hidden}
h1{font-size:clamp(11px,2vw,17px);letter-spacing:.35em;margin-bottom:10px;text-shadow:0 0 14px #00ff41;opacity:.9;text-transform:uppercase}
#wrap{position:relative}
canvas{display:block;box-shadow:0 -20px 50px #00ff4111}
#scanlines{position:absolute;top:0;left:0;pointer-events:none;background:repeating-linear-gradient(0deg,rgba(0,0,0,.13) 0px,rgba(0,0,0,.13) 1px,transparent 1px,transparent 3px)}
#panel{display:flex;gap:12px;margin-top:14px;flex-wrap:wrap;justify-content:center}
.box{background:#000f00;border:1px solid #00ff4130;border-radius:10px;padding:10px 18px;text-align:center;min-width:95px;box-shadow:0 0 14px #00ff4111;transition:border-color .3s}
.box.active{border-color:#00ff4180;box-shadow:0 0 20px #00ff4133}
.lbl{font-size:9px;letter-spacing:.25em;opacity:.5;margin-bottom:5px;text-transform:uppercase}
.val{font-size:1.45rem;font-weight:700;text-shadow:0 0 10px #00ff41;letter-spacing:.05em}
#dot{display:inline-block;width:8px;height:8px;border-radius:50%;background:#00ff41;margin-right:8px;box-shadow:0 0 8px #00ff41;animation:blink 1.2s infinite}
@keyframes blink{0%,100%{opacity:1}50%{opacity:.15}}
</style>
</head>
<body>
<h1><span id="dot"></span>ESP32 Sonar Cone</h1>
<div id="wrap">
  <canvas id="c"></canvas>
  <div id="scanlines"></div>
</div>
<div id="panel">
  <div class="box" id="boxDist"><div class="lbl">Distance</div><div class="val" id="vDist">---</div></div>
  <div class="box" id="boxStat"><div class="lbl">Status</div><div class="val" id="vStat">INIT</div></div>
  <div class="box"><div class="lbl">Detections</div><div class="val" id="vObj">0</div></div>
  <div class="box"><div class="lbl">Beam</div><div class="val" id="vAng">FWD</div></div>
</div>

<script>
const canvas = document.getElementById('c');
const ctx = canvas.getContext('2d');
const sl = document.getElementById('scanlines');
const MAXD = 200, FADE = 4000, SPEED = 0.02;
let ang = Math.PI, blips = [], dist = -1, dir = 1;
let lastFetch = 0, S = 0, detections = 0;

function resize() {
  S = Math.min(window.innerWidth * 0.9, window.innerHeight * 0.8, 600);
  canvas.width = S; 
  canvas.height = S * 0.55; 
  sl.style.width = S + 'px'; 
  sl.style.height = (S * 0.55) + 'px';
}
resize();
window.addEventListener('resize', resize);

async function poll() {
  try {
    const res = await fetch('/distance');
    const j = await res.json();
    dist = j.distance;
    const bd = document.getElementById('boxDist');
    const bs = document.getElementById('boxStat');
    if (dist > 0) {
      const R = S / 2 - 20;
      const r = (dist / MAXD) * R;
      blips.push({ r, t: Date.now() });
      detections++;
      document.getElementById('vDist').textContent = dist.toFixed(1) + ' cm';
      document.getElementById('vStat').textContent = 'DETECT';
      document.getElementById('vObj').textContent = detections;
      bd.classList.add('active'); bs.classList.add('active');
    } else {
      document.getElementById('vDist').textContent = 'CLEAR';
      document.getElementById('vStat').textContent = 'SCANNING';
      bd.classList.remove('active'); bs.classList.remove('active');
    }
  } catch(e) {
    document.getElementById('vStat').textContent = 'OFFLINE';
  }
}

function draw() {
  const cx = S / 2, cy = S * 0.55 - 10, R = S / 2 - 20;
  ctx.fillStyle = '#000a00';
  ctx.fillRect(0, 0, canvas.width, canvas.height);
  ctx.save();
  
  // Create 180-degree semi-circle clipping mask
  ctx.beginPath(); 
  ctx.arc(cx, cy, R, Math.PI, Math.PI * 2); 
  ctx.lineTo(cx, cy); 
  ctx.clip();

  // Bouncing Sweep trail
  for (let i = 80; i > 0; i--) {
    const a = ang - (i * 0.015 * dir);
    ctx.beginPath(); ctx.moveTo(cx, cy);
    ctx.arc(cx, cy, R, a, a + 0.02); ctx.closePath();
    ctx.fillStyle = `rgba(0,255,65,${(1 - i / 80) * 0.15})`;
    ctx.fill();
  }

  // Distance rings (semi-circles)
  [50, 100, 150, 200].forEach(d => {
    const r = (d / MAXD) * R;
    ctx.beginPath(); ctx.arc(cx, cy, r, Math.PI, Math.PI * 2);
    ctx.strokeStyle = 'rgba(0,255,65,0.25)'; ctx.lineWidth = 1; ctx.stroke();
    ctx.fillStyle = 'rgba(0,255,65,0.45)';
    ctx.font = `${S * .025}px Courier New`;
    ctx.textAlign = 'left';
    ctx.fillText(d + 'cm', cx + 6, cy - r - 4);
  });

  // Crosshairs (Angles)
  ctx.strokeStyle = 'rgba(0,255,65,0.15)'; ctx.lineWidth = 1;
  ctx.setLineDash([4, 6]);
  [Math.PI, Math.PI*1.25, Math.PI*1.5, Math.PI*1.75, Math.PI*2].forEach(a => {
    ctx.beginPath(); ctx.moveTo(cx, cy);
    ctx.lineTo(cx + Math.cos(a)*R, cy + Math.sin(a)*R); ctx.stroke();
  });
  ctx.setLineDash([]);

  // Blips (Drawn as arcs since HC-SR04 has a wide beam)
  const now = Date.now();
  blips = blips.filter(b => now - b.t < FADE);
  blips.forEach(b => {
    const age = (now - b.t) / FADE;
    const alpha = Math.pow(1 - age, 1.5);
    
    // Draw arc wave representing beam width (straight ahead at Math.PI*1.5)
    ctx.beginPath(); 
    ctx.arc(cx, cy, b.r, Math.PI*1.35, Math.PI*1.65);
    ctx.strokeStyle = `rgba(0,255,100,${alpha * 0.9})`; 
    ctx.lineWidth = S * 0.025;
    ctx.lineCap = 'round';
    ctx.stroke();
    
    // Bright core line
    ctx.beginPath();
    ctx.arc(cx, cy, b.r, Math.PI*1.45, Math.PI*1.55);
    ctx.strokeStyle = `rgba(200,255,200,${alpha})`;
    ctx.lineWidth = S * 0.01;
    ctx.stroke();
  });

  // Bouncing Sweep line
  ctx.shadowBlur = 15; ctx.shadowColor = '#00ff41';
  ctx.beginPath(); ctx.moveTo(cx, cy);
  ctx.lineTo(cx + Math.cos(ang) * R, cy + Math.sin(ang) * R);
  ctx.strokeStyle = 'rgba(0,255,65,0.95)'; ctx.lineWidth = 2; ctx.stroke();
  ctx.shadowBlur = 0;

  ctx.restore();

  // Outer border arc and bottom line
  ctx.beginPath(); ctx.arc(cx, cy, R, Math.PI, Math.PI * 2);
  ctx.strokeStyle = 'rgba(0,255,65,0.6)'; ctx.lineWidth = 2; ctx.stroke();
  ctx.beginPath(); ctx.moveTo(cx - R, cy); ctx.lineTo(cx + R, cy); ctx.stroke();

  // Center origin dot
  ctx.beginPath(); ctx.arc(cx, cy, 6, Math.PI, Math.PI * 2);
  ctx.fillStyle = '#00ff41'; ctx.fill();
}

function loop() {
  requestAnimationFrame(loop);
  
  // Bounce sweep back and forth over 180 degrees
  ang += SPEED * dir;
  if (ang > Math.PI * 2) { ang = Math.PI * 2; dir = -1; }
  if (ang < Math.PI) { ang = Math.PI; dir = 1; }
  
  const now = Date.now();
  if (now - lastFetch > 250) { lastFetch = now; poll(); }
  draw();
}

poll(); loop();
</script>
</body>
</html>
)HTML";

// ── Update RGB LED (Common Anode = Active LOW) ────────────────
void updateLEDs(float dist) {
  // Clear all (HIGH = OFF for common anode)
  digitalWrite(LED_R_PIN, HIGH);
  digitalWrite(LED_G_PIN, HIGH);
  digitalWrite(LED_B_PIN, HIGH);

  if (dist > 0 && dist <= 30) {
    digitalWrite(LED_R_PIN, LOW); // Red ON
  } else if (dist > 30 && dist <= 100) {
    digitalWrite(LED_R_PIN, LOW); // Red ON
    digitalWrite(LED_G_PIN, LOW); // Green ON (R+G = Yellow)
  } else if (dist > 100) {
    digitalWrite(LED_G_PIN, LOW); // Green ON
  }
}

// ── HTTP Handlers ─────────────────────────────────────────────
void handleRoot() {
  server.send_P(200, "text/html", PAGE);
}

void handleDistance() {
  float d = measureDistance();
  updateLEDs(d);            // 💡 Update visual LED indicators!
  if (d > 0) sonarPing(d);  // 🔊 PING on detection!
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Cache-Control", "no-cache");
  server.send(200, "application/json",
    "{\"distance\":" + String(d, 1) + "}");
}

// ── Setup ─────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BUZZER2_PIN, OUTPUT);
  pinMode(LED_R_PIN, OUTPUT);
  pinMode(LED_G_PIN, OUTPUT);
  pinMode(LED_B_PIN, OUTPUT);

  // Turn all OFF initially (HIGH)
  digitalWrite(LED_R_PIN, HIGH);
  digitalWrite(LED_G_PIN, HIGH);
  digitalWrite(LED_B_PIN, HIGH);

  // Startup chord & RGB LED sequence!
  digitalWrite(LED_R_PIN, LOW); // Red
  tone(BUZZER_PIN, 800, 80);  tone(BUZZER2_PIN, 1200, 80); delay(120);
  
  digitalWrite(LED_R_PIN, LOW); digitalWrite(LED_G_PIN, LOW); // Yellow
  tone(BUZZER_PIN, 1200, 80); tone(BUZZER2_PIN, 1800, 80); delay(120);
  
  digitalWrite(LED_R_PIN, HIGH); digitalWrite(LED_G_PIN, LOW); // Green
  tone(BUZZER_PIN, 1800, 120); tone(BUZZER2_PIN, 2700, 120); delay(150);
  
  digitalWrite(LED_G_PIN, HIGH); // Off
  noTone(BUZZER_PIN);
  noTone(BUZZER2_PIN);

  Serial.println("\n╔══════════════════════════╗");
  Serial.println("║   ESP32 Radar System     ║");
  Serial.println("╚══════════════════════════╝");
  Serial.print("Connecting to WiFi: "); Serial.println(WIFI_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✓ Connected!");
    Serial.print("Radar URL : http://"); Serial.println(WiFi.localIP());
    Serial.println("Open this URL in your browser!");

    // ── OTA Setup (WiFi Flashing) ────────────────────────────
    ArduinoOTA.setHostname("ESP32-Radar");
    ArduinoOTA.setPassword("ota1234");  // OTA upload password
    ArduinoOTA.onStart([]() {
      Serial.println("OTA Update Starting...");
      tone(BUZZER_PIN, 1000, 200);
      tone(BUZZER2_PIN, 1500, 200);
    });
    ArduinoOTA.onEnd([]() {
      Serial.println("OTA Done!");
      tone(BUZZER_PIN, 2000, 300);
      tone(BUZZER2_PIN, 3000, 300);
    });
    ArduinoOTA.onError([](ota_error_t error) {
      Serial.printf("OTA Error[%u]\n", error);
    });
    ArduinoOTA.begin();
    Serial.println("OTA Ready  : Upload via WiFi anytime!");
    Serial.println("OTA Pass   : ota1234");
  } else {
    Serial.println("\n✗ WiFi Failed! Check SSID/Password.");
  }

  server.on("/", handleRoot);
  server.on("/distance", handleDistance);
  server.begin();
}

// ── Loop ──────────────────────────────────────────────────────
void loop() {
  ArduinoOTA.handle();   // Listen for OTA updates
  server.handleClient();
}

