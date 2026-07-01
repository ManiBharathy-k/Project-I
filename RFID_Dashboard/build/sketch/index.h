#line 1 "E:\\Project-I\\RFID_Dashboard\\index.h"
#ifndef INDEX_H
#define INDEX_H

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Live RFID Dashboard</title>
  <link href="https://fonts.googleapis.com/css2?family=Inter:wght@300;500;700&display=swap" rel="stylesheet">
  <style>
    :root {
      --bg-color: #0f172a;
      --glass-bg: rgba(30, 41, 59, 0.7);
      --glass-border: rgba(255, 255, 255, 0.1);
      --accent: #3b82f6;
      --accent-hover: #60a5fa;
      --text-main: #f8fafc;
      --text-muted: #94a3b8;
    }
    body {
      margin: 0;
      padding: 0;
      font-family: 'Inter', sans-serif;
      background: var(--bg-color);
      color: var(--text-main);
      display: flex;
      justify-content: center;
      align-items: center;
      min-height: 100vh;
      background-image: radial-gradient(circle at top right, #1e293b, #0f172a);
    }
    .dashboard {
      width: 90%;
      max-width: 600px;
      padding: 2rem;
      background: var(--glass-bg);
      backdrop-filter: blur(10px);
      -webkit-backdrop-filter: blur(10px);
      border: 1px solid var(--glass-border);
      border-radius: 20px;
      box-shadow: 0 25px 50px -12px rgba(0, 0, 0, 0.5);
    }
    h1 {
      text-align: center;
      font-weight: 700;
      margin-bottom: 0.5rem;
      background: linear-gradient(to right, #60a5fa, #a78bfa);
      -webkit-background-clip: text;
      -webkit-text-fill-color: transparent;
    }
    p.subtitle {
      text-align: center;
      color: var(--text-muted);
      margin-bottom: 2rem;
    }
    .card {
      background: rgba(255, 255, 255, 0.03);
      border-radius: 12px;
      padding: 1.5rem;
      margin-bottom: 1.5rem;
      border: 1px solid var(--glass-border);
      transition: transform 0.3s ease, box-shadow 0.3s ease;
    }
    .card:hover {
      transform: translateY(-2px);
      box-shadow: 0 10px 15px -3px rgba(0, 0, 0, 0.3);
    }
    .status-dot {
      display: inline-block;
      width: 12px;
      height: 12px;
      border-radius: 50%;
      background: #ef4444;
      margin-right: 8px;
      box-shadow: 0 0 10px #ef4444;
      transition: background 0.3s, box-shadow 0.3s;
    }
    .status-dot.active {
      background: #10b981;
      box-shadow: 0 0 10px #10b981;
    }
    .data-row {
      display: flex;
      justify-content: space-between;
      margin: 1rem 0;
      padding-bottom: 0.5rem;
      border-bottom: 1px solid var(--glass-border);
    }
    .data-label {
      color: var(--text-muted);
      font-weight: 500;
    }
    .data-value {
      font-weight: 700;
      letter-spacing: 1px;
    }
    input[type="text"] {
      width: 100%;
      padding: 12px;
      margin: 10px 0;
      background: rgba(0, 0, 0, 0.2);
      border: 1px solid var(--glass-border);
      border-radius: 8px;
      color: white;
      font-family: 'Inter', sans-serif;
      box-sizing: border-box;
    }
    input[type="text"]:focus {
      outline: none;
      border-color: var(--accent);
    }
    button {
      width: 100%;
      padding: 12px;
      background: var(--accent);
      color: white;
      border: none;
      border-radius: 8px;
      font-weight: 700;
      cursor: pointer;
      transition: background 0.2s;
    }
    button:hover {
      background: var(--accent-hover);
    }
    button.writing {
      background: #f59e0b;
      animation: pulse 1.5s infinite;
    }
    @keyframes pulse {
      0% { opacity: 1; }
      50% { opacity: 0.6; }
      100% { opacity: 1; }
    }
  </style>
</head>
<body>
  <div class="dashboard">
    <h1>RFID Dashboard</h1>
    <p class="subtitle"><span class="status-dot" id="ws-status"></span> <span id="ws-text">Connecting to Reader...</span></p>

    <div class="card">
      <h3 style="margin-top: 0;">Scanner Status</h3>
      <div class="data-row">
        <span class="data-label">Card UID:</span>
        <span class="data-value" id="val-uid">WAITING FOR TAP</span>
      </div>
      <div class="data-row">
        <span class="data-label">Card Data:</span>
        <span class="data-value" id="val-data">---</span>
      </div>
    </div>

    <div class="card">
      <h3 style="margin-top: 0;">Write to Card</h3>
      <p style="font-size: 0.85rem; color: var(--text-muted);">Enter max 16 characters to write to the next tapped card.</p>
      <input type="text" id="write-input" maxlength="16" placeholder="Enter text (e.g. Admin, URL, ID)">
      <button id="btn-write" onclick="startWriteMode()">Write to Next Tap</button>
    </div>
  </div>

  <script>
    var gateway = `ws://${window.location.hostname}/ws`;
    var websocket;
    
    function initWebSocket() {
      websocket = new WebSocket(gateway);
      websocket.onopen = onOpen;
      websocket.onclose = onClose;
      websocket.onmessage = onMessage;
    }
    
    function onOpen(event) {
      document.getElementById('ws-status').classList.add('active');
      document.getElementById('ws-text').innerText = "Live Connected";
    }
    
    function onClose(event) {
      document.getElementById('ws-status').classList.remove('active');
      document.getElementById('ws-text').innerText = "Disconnected. Reconnecting...";
      setTimeout(initWebSocket, 2000);
    }
    
    function onMessage(event) {
      var data = JSON.parse(event.data);
      if (data.type === "scan") {
        document.getElementById('val-uid').innerText = data.uid;
        document.getElementById('val-data').innerText = data.text;
        document.getElementById('val-uid').style.color = "#10b981";
        setTimeout(() => { document.getElementById('val-uid').style.color = "var(--text-main)"; }, 500);
      } else if (data.type === "write_success") {
        alert("Successfully wrote to card!");
        document.getElementById('btn-write').innerText = "Write to Next Tap";
        document.getElementById('btn-write').classList.remove('writing');
      } else if (data.type === "write_fail") {
        alert("Failed to write to card. Try holding it longer.");
        document.getElementById('btn-write').innerText = "Write to Next Tap";
        document.getElementById('btn-write').classList.remove('writing');
      }
    }
    
    function startWriteMode() {
      var text = document.getElementById('write-input').value;
      if (text.length === 0) { alert("Please enter some text!"); return; }
      
      document.getElementById('btn-write').innerText = "Waiting for Tap...";
      document.getElementById('btn-write').classList.add('writing');
      
      websocket.send("WRITE:" + text);
    }
    
    window.addEventListener('load', onLoad);
    function onLoad(event) {
      initWebSocket();
    }
  </script>
</body>
</html>
)rawliteral";

#endif
