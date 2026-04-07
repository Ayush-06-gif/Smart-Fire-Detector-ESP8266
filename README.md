# 🔥 Smart Fire & Smoke Detection System

An intelligent IoT fire detection system powered by **ESP8266 (NodeMCU)** with predictive analytics, real-time web dashboard, and Telegram alerts.

---

## ✨ Features

| Feature | Description |
|---------|-------------|
| 💨 **Smoke Monitoring** | Real-time MQ-2 smoke sensor with exponential moving average smoothing |
| 🌡️ **Temperature Tracking** | DHT11 temperature and humidity monitoring |
| 🧠 **Predictive Fire Logic** | Multi-factor risk scoring using thresholds, rate-of-change, and combined analysis |
| 📊 **Web Dashboard** | Premium dark-themed UI with live gauges, trend charts, and controls |
| 📱 **Telegram Alerts** | Instant notifications on risk level changes with bot commands |
| 🔔 **Audible Alarms** | Buzzer patterns (slow/fast/continuous) based on risk level |
| 💡 **Visual Indicators** | Red/Green LED status indicators |
| 🌐 **mDNS Support** | Access dashboard via `http://firedetector.local` |

---

## 🏗️ System Architecture

```
┌─────────────────┐     ┌────────────────────────────────────┐
│   MQ-2 Sensor   │────▶│                                    │
│   (Smoke/Gas)   │     │         ESP8266 NodeMCU             │
│                 │     │                                     │
│   DHT11 Sensor  │────▶│  ┌──────────────────────────────┐  │──▶  🔔 Buzzer
│   (Temp/Humid)  │     │  │   Sensor Manager (EMA)       │  │──▶  🔴 Red LED
│                 │     │  │   Prediction Engine (Score)   │  │──▶  🟢 Green LED
│                 │     │  │   Alert Manager (Telegram)    │  │
│                 │     │  │   Web Dashboard (WebSocket)   │  │
│                 │     │  └──────────────────────────────┘  │
│                 │     └────────────┬───────────┬───────────┘
│                 │                  │           │
│                 │            ┌─────▼─────┐  ┌──▼──────────┐
│                 │            │ Dashboard  │  │  Telegram   │
│                 │            │ (Browser)  │  │  Bot API    │
│                 │            └───────────┘  └─────────────┘
└─────────────────┘
```

---

## 📦 Hardware Required

| Component | Qty | Notes |
|-----------|-----|-------|
| ESP8266 NodeMCU | 1 | Main controller |
| MQ-2 Gas/Smoke Sensor | 1 | Analog output |
| DHT11 Sensor | 1 | Temperature & humidity |
| Piezo Buzzer | 1 | Active or passive |
| Red LED + 220Ω resistor | 1 | Danger indicator |
| Green LED + 220Ω resistor | 1 | Safe indicator |
| 100kΩ resistor | 1 | For voltage divider |
| 220kΩ resistor | 1 | For voltage divider |
| 4.7kΩ–10kΩ resistor | 1 | Pull-up for DHT11 |
| Breadboard + Jumper Wires | — | — |
| USB Cable | 1 | For power and programming |

---

## 🔌 Wiring Guide

### Pin Connections

| Component | Pin | ESP8266 Pin | GPIO |
|-----------|-----|-------------|------|
| MQ-2 | VCC | Vin (5V) | — |
| MQ-2 | GND | GND | — |
| MQ-2 | AOUT | A0 ⚠️ | ADC0 |
| DHT11 | VCC | 3.3V | — |
| DHT11 | GND | GND | — |
| DHT11 | DATA | D4 | GPIO2 |
| Buzzer | + | D5 | GPIO14 |
| Buzzer | − | GND | — |
| Red LED | Anode (+) | D6 | GPIO12 |
| Red LED | Cathode (−) | GND | via 220Ω |
| Green LED | Anode (+) | D7 | GPIO13 |
| Green LED | Cathode (−) | GND | via 220Ω |

### ⚠️ CRITICAL: MQ-2 Voltage Divider

The ESP8266 ADC (A0) accepts **0–1V only**. The MQ-2 outputs **0–5V**.

**You MUST use a voltage divider** between MQ-2 AOUT and A0:

```
MQ-2 AOUT ──── [100kΩ] ──┬── A0 (ESP8266)
                          │
                       [220kΩ]
                          │
                         GND
```

This gives a ratio of: `1V = 5V × 220k / (100k + 220k)` ≈ 3.4V →  safe range mapping.

---

## 🚀 Setup Instructions

### 1. Install Arduino IDE

1. Download Arduino IDE from [arduino.cc](https://www.arduino.cc/en/software)
2. Go to **File → Preferences** → Add to "Additional Board Manager URLs":
   ```
   http://arduino.esp8266.com/stable/package_esp8266com_index.json
   ```
3. Go to **Tools → Board → Board Manager** → Search "ESP8266" → Install

### 2. Install Required Libraries

Go to **Sketch → Include Library → Manage Libraries** and install:

| Library | Author |
|---------|--------|
| DHT sensor library | Adafruit |
| ESPAsyncWebServer | me-no-dev |
| ESPAsyncTCP | me-no-dev |
| ArduinoJson | Benoît Blanchon |
| UniversalTelegramBot | Brian Lough |

> **Note:** ESPAsyncWebServer and ESPAsyncTCP may need to be installed manually from GitHub:
> - https://github.com/me-no-dev/ESPAsyncWebServer
> - https://github.com/me-no-dev/ESPAsyncTCP

### 3. Setup Telegram Bot

1. Open Telegram → Search for **@BotFather**
2. Send `/newbot` and follow instructions
3. Copy the **Bot Token** (looks like `123456:ABC-DEF...`)
4. Search for **@myidbot** → Send `/getid`
5. Copy your **Chat ID** (a number like `123456789`)

### 4. Configure the System

Open `config.h` and update:

```cpp
#define WIFI_SSID       "YourWiFiName"
#define WIFI_PASSWORD   "YourWiFiPassword"
#define TELEGRAM_BOT_TOKEN  "123456:ABC-DEF..."
#define TELEGRAM_CHAT_ID    "123456789"
```

### 5. Upload the Code

1. Select Board: **Tools → Board → NodeMCU 1.0 (ESP-12E Module)**
2. Select Port: **Tools → Port → COM# (your ESP8266)**
3. Click **Upload** (→ button)

### 6. Upload Dashboard Files

1. Install the **ESP8266 LittleFS Data Upload** tool
2. Ensure the `data/` folder contains `index.html`, `style.css`, `script.js`
3. Go to **Tools → ESP8266 LittleFS Data Upload**

### 7. Access the Dashboard

1. Open Serial Monitor (115200 baud)
2. Wait for WiFi connection — note the IP address
3. Open a browser and go to: `http://<IP-ADDRESS>`
4. Or use: `http://firedetector.local` (mDNS)

---

## 🧠 Prediction Logic

The system uses a **multi-factor scoring** approach:

| Factor | Score Range | Condition |
|--------|-------------|-----------|
| Smoke Level | 0 / +2 / +4 | Normal / Warning (>350) / Danger (>500) |
| Temperature | 0 / +2 / +4 | Normal / Warning (>45°C) / Danger (>60°C) |
| Smoke Rate | 0 / +1 / +3 | Stable / Moderate (>5/s) / Rapid (>15/s) |
| Temp Rate | 0 / +1 / +3 | Stable / Moderate (>0.5°C/s) / Rapid (>1.5°C/s) |
| Combined | 0 / +2 | Both smoke AND temp elevated |

**Total Score → Risk Level:**
- **0–2**: ✅ SAFE
- **3–5**: ⚠️ WARNING
- **6–8**: 🔥 DANGER
- **9+**: 🚨 CRITICAL

---

## 📱 Telegram Commands

| Command | Description |
|---------|-------------|
| `/start` | Welcome message with instructions |
| `/status` | Current sensor readings and risk level |
| `/silence` | Mute the buzzer alarm |
| `/test` | Trigger a test alarm |
| `/help` | Show available commands |

---

## 📁 Project Structure

```
SmartFireDetector/
├── SmartFireDetector.ino    # Main sketch (entry point)
├── config.h                  # Configuration (WiFi, Telegram, thresholds)
├── sensor_manager.h/.cpp     # Sensor reading + EMA smoothing
├── prediction_engine.h/.cpp  # Fire risk scoring engine
├── alert_manager.h/.cpp      # Telegram + buzzer + LED control
├── web_dashboard.h/.cpp      # Async web server + WebSocket
└── data/                     # Dashboard files (upload to LittleFS)
    ├── index.html            # Dashboard HTML
    ├── style.css             # Premium dark theme
    └── script.js             # WebSocket client + charts
```

---

## ⚠️ Safety Disclaimer

> This is an **educational/demonstration project** designed for learning IoT concepts. It should **NOT** be used as a primary fire safety device. Always use certified, UL-listed smoke detectors and fire alarms for actual fire protection.

---

## 📄 License

This project is open source for educational purposes.
