# 🤖 RoboSoccer 5.0 — ESP32 Wi-Fi Bot

> Built for **RoboSoccer 5.0** · Paradox '26 · IIT Madras  
> Drive a 4-wheel robot from any phone browser — no app, no router, no extra radio.

---

## 📦 Bill of Materials

| Component | Qty | Notes |
|---|---|---|
| ESP32 DevKit V1 (30-pin) | 1 | Brain + Wi-Fi AP |
| L298N Dual H-Bridge Motor Driver | 2 | One per side |
| BO Motor 300 RPM | 4 | Two per L298N |
| 12V LiPo Battery 2200mAh | 1 | Powers everything |
| Chassis + wheels | 1 set | Any 4-wheel platform |
| Jumper wires | — | Male-to-male & female-to-male |

---

## ⚡ Wiring

### Power

```
LiPo (+) ──→ 12V terminal on BOTH L298N boards
LiPo (−) ──→ GND on BOTH L298N boards
L298N #1 5V out ──→ ESP32 VIN
All GNDs (ESP32 + both L298N) MUST be tied together
```

> ⚠️ **Critical:** Without a common ground, nothing moves.

---

### Driver 1 · Left Side (L298N #1)

| L298N Pin | ESP32 GPIO | Motor |
|---|---|---|
| ENA (PWM) | GPIO 13 | Front Left — speed |
| IN1 | GPIO 12 | Front Left — direction |
| IN2 | GPIO 14 | Front Left — direction |
| ENB (PWM) | GPIO 27 | Rear Left — speed |
| IN3 | GPIO 26 | Rear Left — direction |
| IN4 | GPIO 25 | Rear Left — direction |

### Driver 2 · Right Side (L298N #2)

| L298N Pin | ESP32 GPIO | Motor |
|---|---|---|
| ENA (PWM) | GPIO 33 | Front Right — speed |
| IN1 | GPIO 32 | Front Right — direction |
| IN2 | GPIO 23 | Front Right — direction |
| ENB (PWM) | GPIO 22 | Rear Right — speed |
| IN3 | GPIO 21 | Rear Right — direction |
| IN4 | GPIO 19 | Rear Right — direction |

---

### Pins to Avoid on ESP32

| Pins | Reason |
|---|---|
| GPIO 0, 2, 12, 15 | Strapping pins — wrong level blocks boot |
| GPIO 6 – 11 | Connected to internal flash |
| GPIO 34 – 39 | Input-only, no output |

---

## 🧠 How It Works

```
Phone → Wi-Fi → ESP32 (AP + WebSocket server) → L298N × 2 → 4 BO Motors
```

1. ESP32 boots and broadcasts its own Wi-Fi access point
2. Anyone connects to it from their phone's Wi-Fi settings
3. Open `192.168.4.1` in any browser — the controller page loads
4. D-pad buttons send WebSocket commands in real time
5. ESP32 decodes commands → drives motors via L298N PWM

No app install. No router. No internet needed.

---

## 🚗 Drive Logic (Tank Steering)

| Command | Left Side | Right Side | Result |
|---|---|---|---|
| Forward | Forward | Forward | Straight ahead |
| Backward | Reverse | Reverse | Straight back |
| Turn Left | Reverse | Forward | Pivot left |
| Turn Right | Forward | Reverse | Pivot right |
| Curve FL | Half speed fwd | Full speed fwd | Gentle left curve |
| Curve FR | Full speed fwd | Half speed fwd | Gentle right curve |
| Stop | Off | Off | Full stop |

---

## 🛠️ Software Setup

### 1. Install Arduino IDE
Download from [arduino.cc](https://www.arduino.cc/en/software)

### 2. Add ESP32 Board Support
In Arduino IDE → Preferences → Additional Board Manager URLs, add:
```
https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
```
Then: Tools → Board Manager → search **esp32** → Install

### 3. Install Required Library
In Arduino IDE → Library Manager → search and install:
- **WebSockets** by Markus Sattler

> `WiFi.h` and `WebServer.h` are built into the ESP32 Arduino core — no extra install needed.

### 4. Board Settings
```
Board:         ESP32 Dev Module
Upload Speed:  921600
Partition:     Default
```

### 5. Flash
- Connect ESP32 via USB
- Open `robosoccer_bot.ino`
- Click Upload
- Once flashed, unplug USB — bot runs on battery alone

---

## 📱 How to Play

```
1. Power on the bot (connect LiPo)
2. On your phone → Settings → Wi-Fi
3. Connect to:  Robosoccer-Bot
   Password:    goal1234
4. Open browser → go to:  192.168.4.1
5. Use the D-pad to drive 🎮
```

Works on any phone (Android / iOS) in any browser. Keyboard arrow keys work too if testing from a laptop.

---

## 📁 File Structure

```
robosoccer-5.0-esp32-bot/
├── robosoccer_bot.ino     # Main ESP32 sketch (firmware + web UI embedded)
└── README.md              # This file
```

---

## 🔧 Troubleshooting

| Problem | Fix |
|---|---|
| Motor spins wrong direction | Swap that motor's IN1/IN2 pair in code |
| Bot drifts left/right | Lower PWM speed on the faster side in `curveFL`/`curveFR` |
| Can't connect to Wi-Fi | Hold EN pin low to reset ESP32; reflash |
| Page doesn't load | Make sure you're on `192.168.4.1`, not searching it in Google |
| Motors don't move at all | Check common ground between ESP32 and both L298N boards |
| ESP32 won't flash | Hold BOOT button while clicking Upload, release after it starts |

---

## 📐 Specs

| Parameter | Value |
|---|---|
| Motor voltage | 11.1V (3S LiPo) |
| Motor speed | 300 RPM (no load) |
| L298N max current | 2A per channel |
| PWM default duty | 200 / 255 (~78%) |
| PWM frequency | 1 kHz |
| Wi-Fi standard | 802.11 b/g/n (2.4 GHz) |
| Control protocol | WebSocket (port 81) |
| Web server port | HTTP port 80 |
| AP IP address | 192.168.4.1 |

---

## 🏟️ Built For

**RoboSoccer 5.0** — Technical robotics competition  
**Paradox '26** — Annual technical festival  
**IIT Madras**

---

## 📄 License

MIT — free to use, modify, and build on.
