/*
 * ================================================================
 *  RoboSoccer 5.0 — ESP32 Wi-Fi Bot
 *  Paradox '26 · IIT Madras
 * ================================================================
 *  Hardware:
 *    - ESP32 DevKit V1 (30-pin)
 *    - 2 × L298N Dual H-Bridge Motor Driver
 *    - 4 × BO Motor 300 RPM
 *    - 1 × 12V LiPo 2200mAh
 *
 *  Control:
 *    - ESP32 creates Wi-Fi AP  →  SSID: Robosoccer-Bot / PW: goal1234
 *    - Open 192.168.4.1 in any phone browser
 *    - D-pad sends WebSocket commands in real time
 *
 *  Libraries required:
 *    - WebSockets by Markus Sattler  (Library Manager)
 *    - WiFi.h / WebServer.h          (built into ESP32 core)
 *
 *  Board settings:
 *    Board         : ESP32 Dev Module
 *    Upload Speed  : 921600
 *    Partition     : Default
 * ================================================================
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>

// ─── Wi-Fi credentials ────────────────────────────────────────────
const char* SSID     = "Robosoccer-Bot";
const char* PASSWORD = "goal1234";

// ─── Driver 1 · LEFT side (L298N #1) ─────────────────────────────
#define ENA   13    // PWM  – Front Left  (Motor A speed)
#define L_IN1 12    //        Front Left  direction
#define L_IN2 14    //        Front Left  direction
#define ENB   27    // PWM  – Rear Left   (Motor B speed)
#define L_IN3 26    //        Rear Left   direction
#define L_IN4 25    //        Rear Left   direction

// ─── Driver 2 · RIGHT side (L298N #2) ────────────────────────────
#define EN2   33    // PWM  – Front Right (Motor A speed)
#define R_IN1 32    //        Front Right direction
#define R_IN2 23    //        Front Right direction
#define EN3   22    // PWM  – Rear Right  (Motor B speed)
#define R_IN3 21    //        Rear Right  direction
#define R_IN4 19    //        Rear Right  direction

// ─── LEDC PWM channels ───────────────────────────────────────────
#define CH0 0       // ENA – left front
#define CH1 1       // ENB – left rear
#define CH2 2       // EN2 – right front
#define CH3 3       // EN3 – right rear
#define PWM_FREQ 1000
#define PWM_RES  8  // 8-bit → 0–255

int currentSpeed = 200;   // default drive speed (adjust 0–255)

WebServer        server(80);
WebSocketsServer ws(81);

// ─── Embedded phone controller page ──────────────────────────────
const char CONTROLLER_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>Robosoccer Bot</title>
<style>
  @import url('https://fonts.googleapis.com/css2?family=Orbitron:wght@700;900&family=Share+Tech+Mono&display=swap');
  :root{--bg:#0E1A2B;--panel:#111e30;--border:#1a2d45;--acc:#ff6a00;--acc2:#00e5ff;--text:#c8d6e5;}
  *{box-sizing:border-box;margin:0;padding:0;touch-action:manipulation;}
  body{background:var(--bg);color:var(--text);font-family:'Share Tech Mono',monospace;
    min-height:100vh;display:flex;flex-direction:column;align-items:center;padding:16px;gap:14px;}
  h1{font-family:'Orbitron',sans-serif;font-size:1.3rem;letter-spacing:4px;
    color:var(--acc);text-shadow:0 0 24px rgba(255,106,0,.5);margin-top:8px;}
  #status{font-size:.7rem;letter-spacing:2px;color:#556;}
  #status span{color:#e74;}
  #status.ok span{color:#0f8;}
  .slider-wrap{width:100%;max-width:340px;display:flex;align-items:center;gap:10px;
    background:var(--panel);border:1px solid var(--border);border-radius:10px;padding:10px 14px;}
  .slbl{font-size:.68rem;letter-spacing:2px;white-space:nowrap;}
  input[type=range]{flex:1;-webkit-appearance:none;height:4px;background:var(--border);border-radius:2px;outline:none;}
  input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:18px;height:18px;
    border-radius:50%;background:var(--acc);box-shadow:0 0 8px var(--acc);}
  #sv{min-width:32px;text-align:right;color:var(--acc);font-size:.85rem;}
  .dpad{display:grid;grid-template-columns:repeat(3,74px);grid-template-rows:repeat(3,74px);gap:6px;margin:6px 0;}
  .btn{background:#0d1520;border:1px solid var(--border);border-radius:12px;
    color:var(--acc2);font-size:1.6rem;cursor:pointer;display:flex;align-items:center;
    justify-content:center;transition:background .08s,box-shadow .08s;
    -webkit-tap-highlight-color:transparent;user-select:none;}
  .btn:active,.btn.active{background:#091220;box-shadow:0 0 18px var(--acc2),inset 0 0 8px rgba(0,229,255,.1);border-color:var(--acc2);}
  .stop{color:var(--acc);font-family:'Orbitron',sans-serif;font-size:.85rem;letter-spacing:1px;}
  .stop:active{box-shadow:0 0 18px var(--acc);border-color:var(--acc);}
  .e{visibility:hidden;}
  .row2{display:flex;gap:8px;width:100%;max-width:340px;}
  .hbtn{flex:1;height:50px;font-size:.68rem;letter-spacing:2px;font-family:'Orbitron',sans-serif;}
  .ping{font-size:.62rem;color:#334;letter-spacing:2px;}
</style>
</head>
<body>
<h1>ROBOSOCCER</h1>
<div id="status">STATUS: <span id="ct">DISCONNECTED</span></div>
<div class="slider-wrap">
  <span class="slbl">SPEED</span>
  <input type="range" id="spd" min="80" max="255" value="200">
  <span id="sv">200</span>
</div>
<div class="dpad">
  <div class="e"></div>
  <div class="btn" id="F" ontouchstart="go('F')" ontouchend="go('S')" onmousedown="go('F')" onmouseup="go('S')">▲</div>
  <div class="e"></div>
  <div class="btn" id="L" ontouchstart="go('L')" ontouchend="go('S')" onmousedown="go('L')" onmouseup="go('S')">◀</div>
  <div class="btn stop" id="S" ontouchstart="go('S')" onmousedown="go('S')">STOP</div>
  <div class="btn" id="R" ontouchstart="go('R')" ontouchend="go('S')" onmousedown="go('R')" onmouseup="go('S')">▶</div>
  <div class="e"></div>
  <div class="btn" id="B" ontouchstart="go('B')" ontouchend="go('S')" onmousedown="go('B')" onmouseup="go('S')">▼</div>
  <div class="e"></div>
</div>
<div class="row2">
  <div class="btn hbtn" ontouchstart="go('FL')" ontouchend="go('S')" onmousedown="go('FL')" onmouseup="go('S')">↖ FWD-L</div>
  <div class="btn hbtn" ontouchstart="go('FR')" ontouchend="go('S')" onmousedown="go('FR')" onmouseup="go('S')">↗ FWD-R</div>
</div>
<div class="ping" id="pg">PING: --ms</div>
<script>
let ws,pi,ps;
const sl=document.getElementById('spd'),sv=document.getElementById('sv');
const sb=document.getElementById('status'),ct=document.getElementById('ct');
sl.oninput=()=>{sv.textContent=sl.value;send('P'+sl.value);};
function connect(){
  ws=new WebSocket('ws://'+location.hostname+':81/');
  ws.onopen=()=>{sb.classList.add('ok');ct.textContent='CONNECTED';pi=setInterval(ping,2000);};
  ws.onclose=()=>{sb.classList.remove('ok');ct.textContent='RECONNECTING...';clearInterval(pi);setTimeout(connect,1500);};
  ws.onmessage=e=>{if(e.data==='pong')document.getElementById('pg').textContent='PING: '+(Date.now()-ps)+'ms';};
}
function send(c){if(ws&&ws.readyState===1)ws.send(c);}
function go(c){send(c);}
function ping(){ps=Date.now();send('ping');}
const km={ArrowUp:'F',ArrowDown:'B',ArrowLeft:'L',ArrowRight:'R'};
document.addEventListener('keydown',e=>{if(km[e.key])go(km[e.key]);});
document.addEventListener('keyup',e=>{if(km[e.key])go('S');});
connect();
</script>
</body>
</html>
)rawliteral";

// ─── Motor helpers ────────────────────────────────────────────────
// Sets one motor channel: ch = LEDC channel, a/b = direction pins, dir = 1 (fwd) or -1 (rev)
void side(int ch, int a, int b, int dir) {
  ledcWrite(ch, currentSpeed);
  digitalWrite(a, dir > 0 ? HIGH : LOW);
  digitalWrite(b, dir < 0 ? HIGH : LOW);
}

void motorStop() {
  ledcWrite(CH0, 0); ledcWrite(CH1, 0);
  ledcWrite(CH2, 0); ledcWrite(CH3, 0);
}

// ─── Drive commands ───────────────────────────────────────────────
void driveForward() {
  side(CH0, L_IN1, L_IN2,  1); side(CH1, L_IN3, L_IN4,  1);
  side(CH2, R_IN1, R_IN2,  1); side(CH3, R_IN3, R_IN4,  1);
}

void driveBackward() {
  side(CH0, L_IN1, L_IN2, -1); side(CH1, L_IN3, L_IN4, -1);
  side(CH2, R_IN1, R_IN2, -1); side(CH3, R_IN3, R_IN4, -1);
}

void turnLeft() {
  // Right wheels forward, left wheels reverse → pivots left (R > L)
  side(CH0, L_IN1, L_IN2, -1); side(CH1, L_IN3, L_IN4, -1);
  side(CH2, R_IN1, R_IN2,  1); side(CH3, R_IN3, R_IN4,  1);
}

void turnRight() {
  // Left wheels forward, right wheels reverse → pivots right (L > R)
  side(CH0, L_IN1, L_IN2,  1); side(CH1, L_IN3, L_IN4,  1);
  side(CH2, R_IN1, R_IN2, -1); side(CH3, R_IN3, R_IN4, -1);
}

void curveFL() {
  // Forward but left side at half speed → gentle left curve
  ledcWrite(CH0, currentSpeed / 2); digitalWrite(L_IN1, HIGH); digitalWrite(L_IN2, LOW);
  ledcWrite(CH1, currentSpeed / 2); digitalWrite(L_IN3, HIGH); digitalWrite(L_IN4, LOW);
  side(CH2, R_IN1, R_IN2, 1);
  side(CH3, R_IN3, R_IN4, 1);
}

void curveFR() {
  // Forward but right side at half speed → gentle right curve
  side(CH0, L_IN1, L_IN2, 1);
  side(CH1, L_IN3, L_IN4, 1);
  ledcWrite(CH2, currentSpeed / 2); digitalWrite(R_IN1, HIGH); digitalWrite(R_IN2, LOW);
  ledcWrite(CH3, currentSpeed / 2); digitalWrite(R_IN3, HIGH); digitalWrite(R_IN4, LOW);
}

// ─── WebSocket event handler ──────────────────────────────────────
void onWsEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t len) {
  if (type == WStype_TEXT) {
    String msg = String((char*)payload);

    if      (msg == "F")           driveForward();
    else if (msg == "B")           driveBackward();
    else if (msg == "L")           turnLeft();
    else if (msg == "R")           turnRight();
    else if (msg == "FL")          curveFL();
    else if (msg == "FR")          curveFR();
    else if (msg == "S")           motorStop();
    else if (msg.startsWith("P"))  currentSpeed = constrain(msg.substring(1).toInt(), 0, 255);
    else if (msg == "ping")        ws.sendTXT(num, "pong");

  } else if (type == WStype_DISCONNECTED) {
    motorStop();   // safety: always stop if phone disconnects
  }
}

// ─── Setup ───────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);

  // Direction pins as OUTPUT
  int dpins[] = {L_IN1, L_IN2, L_IN3, L_IN4, R_IN1, R_IN2, R_IN3, R_IN4};
  for (int p : dpins) pinMode(p, OUTPUT);

  // Attach LEDC PWM channels to EN pins
  ledcSetup(CH0, PWM_FREQ, PWM_RES); ledcAttachPin(ENA, CH0);
  ledcSetup(CH1, PWM_FREQ, PWM_RES); ledcAttachPin(ENB, CH1);
  ledcSetup(CH2, PWM_FREQ, PWM_RES); ledcAttachPin(EN2, CH2);
  ledcSetup(CH3, PWM_FREQ, PWM_RES); ledcAttachPin(EN3, CH3);
  motorStop();

  // Start Wi-Fi Access Point
  WiFi.softAP(SSID, PASSWORD);
  Serial.print("[WiFi] AP started — IP: ");
  Serial.println(WiFi.softAPIP());   // always 192.168.4.1

  // HTTP server — serves controller page at root
  server.on("/", []() {
    server.send_P(200, "text/html", CONTROLLER_HTML);
  });
  server.begin();
  Serial.println("[HTTP] Server started on port 80");

  // WebSocket server on port 81
  ws.begin();
  ws.onEvent(onWsEvent);
  Serial.println("[WS]   WebSocket started on port 81");

  Serial.println("Ready — connect phone to: " + String(SSID));
  Serial.println("Open browser: http://192.168.4.1");
}

// ─── Loop ────────────────────────────────────────────────────────
void loop() {
  server.handleClient();
  ws.loop();
}
