# 🌾 GRAINAGE — Grain Spoilage Monitoring & Control System (IoT Based)

> A full-stack IoT system that monitors grain storage environments in real-time using an ESP32 microcontroller, a Node.js backend, and a React dashboard — built during a university IoT hackathon.

![MIT License](https://img.shields.io/badge/License-MIT-green.svg)
![ESP32](https://img.shields.io/badge/ESP32-PlatformIO-blue.svg)
![React](https://img.shields.io/badge/React-Vite-61DAFB.svg)
![Node.js](https://img.shields.io/badge/Node.js-Express-339933.svg)
![Wokwi](https://img.shields.io/badge/Wokwi-Simulator-purple.svg)
![PlatformIO](https://img.shields.io/badge/PlatformIO-Arduino-orange.svg)

---

## 📖 Overview

**GRAINAGE** is an end-to-end IoT solution designed to prevent grain spoilage in storage facilities. It continuously monitors critical environmental and physical parameters — temperature, humidity, gas levels, moisture, force, weight, flame, and vibration — and takes automated corrective actions when unsafe conditions are detected.

The system operates in **two modes**:

| Mode | Description |
|------|-------------|
| **🖥️ Simulation Mode** | Uses the [Wokwi Simulator](https://wokwi.com/) inside VS Code. Virtual sensors (potentiometers, buttons, switches) let you simulate real-world conditions without any hardware. |
| **🔌 Hardware Mode** | Connect real sensors to a physical ESP32 board. The firmware is **identical** — just flash it and update the backend server URL. All real sensor readings will appear live on the dashboard. |

---

## ✨ Features

### Sensors (9 Total)
| Sensor | Type | Measures |
|--------|------|----------|
| DHT22 | Digital | Temperature (°C) & Humidity (%) |
| MQ-135 | Analog | Air Quality Index (0–1000) |
| MQ-9 | Analog | Combustible Gas Index (0–1000) |
| Capacitive Moisture Sensor | Analog | Soil/Grain Moisture (0–100%) |
| FSR (Force Sensitive Resistor) | Analog | Pressure/Force (0–100 N) |
| Load Cell | Analog | Grain Weight (0–100 Kg) |
| Flame IR Sensor | Digital | Fire Detection (ON/OFF) |
| Vibration Switch | Digital | Vibration/Tampering (ON/OFF) |
| LCD 16x2 (I2C) | Display | Rotating sensor readout on ESP32 |

### Actuators (4 Total)
| Actuator | Function |
|----------|----------|
| 🟢 Green LED | ON when system is SAFE |
| 🔴 Red LED | ON during WARNING or CRITICAL |
| 🔊 Buzzer | Active alarm during CRITICAL state |
| 🌀 DC Fan (via Relay) | Proactive ventilation before conditions go critical |

### Dashboard Features
- 🎨 **Dark cyberpunk "Nexus" UI** with glassmorphism and glowing sensor cards
- 📊 **Multi-parameter telemetry chart** (Temperature, Humidity, Air Quality, Moisture) via Recharts
- 🟢🔴 **Live actuator status panel** — virtual LEDs, Buzzer, and Fan indicators
- 📋 **Data Archives** — scrollable historical log with color-coded status tags
- ⏸️ **Mission Control** — Pause, Resume, and Abort data stream
- 🔊 **Browser buzzer alarm** — your laptop speakers will beep during CRITICAL state (Web Audio API)
- ⚡ **WebSocket-powered** — zero-polling, instant real-time updates

---

## 🏗️ System Architecture

```mermaid
graph LR
    A["🔧 ESP32<br/>(Sensors + Actuators)"] -->|HTTP POST /api/data| B["🖥️ Node.js Backend<br/>(Express + Socket.IO)"]
    B -->|WebSocket| C["🌐 React Dashboard<br/>(Vite + Recharts)"]
    B -->|REST GET /api/data| D["📱 Any HTTP Client"]
    A -->|I2C| E["📺 LCD 16x2 Display"]
```

---

## 🛠️ Tech Stack

| Layer | Technology |
|-------|-----------|
| Microcontroller | ESP32 DevKit V4 (Arduino Framework) |
| Build System | PlatformIO |
| Simulator | Wokwi for VS Code |
| Backend | Node.js, Express.js, Socket.IO |
| Frontend | React 19, Vite, Recharts, Lucide Icons |
| Display | LCD 16x2 I2C (LiquidCrystal_I2C) |
| Communication | HTTP + WebSocket |

---

## 📁 Project Structure

```
iot-grainage/
├── esp32/                    # ESP32 firmware & simulation
│   ├── src/
│   │   └── sketch.ino        # Main firmware (sensors, actuators, LCD, WiFi)
│   ├── diagram.json           # Wokwi simulator wiring diagram
│   ├── platformio.ini         # PlatformIO dependencies & board config
│   └── wokwi.toml             # Wokwi firmware paths
│
├── backend/                   # Node.js real-time server
│   ├── server.js              # Express + Socket.IO server
│   └── package.json
│
├── frontend/                  # React dashboard
│   ├── src/
│   │   ├── App.jsx            # Main dashboard component
│   │   └── index.css          # Cyberpunk design system
│   └── package.json
│
├── screenshots/               # Dashboard & simulator screenshots
├── .gitignore
├── LICENSE
└── README.md
```

---

## ⚙️ Threshold Configuration

All thresholds are centralized at the top of `sketch.ino` for easy tuning:

| Parameter | ⚠️ Warning | 🔴 Critical | 🌀 Fan Activates |
|-----------|-----------|------------|-----------------|
| Temperature | ≥ 25°C | > 35°C | > 30°C |
| Humidity | ≥ 60% | > 75% | > 65% |
| Air Quality (MQ-135) | > 300 | > 600 | > 400 |
| Combustible Gas (MQ-9) | > 300 | > 600 | > 400 |
| Moisture | > 60% | > 80% | > 70% |
| Force (Pressure) | > 80 N | — | — |
| Grain Weight | < 20 Kg | — | — |
| Flame | — | Instant CRITICAL | — |
| Vibration | +1 warning | — | — |

**Status Logic:**
- `SAFE` → No thresholds breached
- `WARNING` → More than 2 warning-level breaches simultaneously
- `CRITICAL` → Any single critical threshold breached OR flame detected

---

## 🚀 Getting Started

### Prerequisites

| Tool | Required For |
|------|-------------|
| [Node.js](https://nodejs.org/) (v18+) | Backend & Frontend |
| [VS Code](https://code.visualstudio.com/) | IDE |
| [PlatformIO Extension](https://platformio.org/install/ide?install=vscode) | ESP32 firmware compilation |
| [Wokwi Extension](https://marketplace.visualstudio.com/items?itemName=Wokwi.wokwi-vscode) | Hardware simulation (requires license key) |

### Step-by-Step Setup

#### 1. Clone the Repository
```bash
git clone https://github.com/Purv007/iothack.git
cd iothack
```

#### 2. Install Backend Dependencies
```bash
cd backend
npm install
```

#### 3. Install Frontend Dependencies
```bash
cd ../frontend
npm install
```

#### 4. Build the ESP32 Firmware
```bash
cd ../esp32
pio run
```
> This downloads all required libraries (DHT, ArduinoJson, LiquidCrystal_I2C) and compiles the firmware binary.

#### 5. Start the Backend Server
```bash
cd ../backend
npm run dev
```
> The server starts on `http://localhost:4000`

#### 6. Start the Frontend Dashboard
```bash
cd ../frontend
npm run dev
```
> The dashboard opens at `http://localhost:5173`

#### 7. Start the Wokwi Simulation
1. Open the `esp32/` folder in VS Code
2. Press `F1` → type `Wokwi: Start Simulator`
3. The ESP32 boots, connects to WiFi, and starts streaming sensor data

#### 8. Interact!
- **Adjust potentiometer dials** in the Wokwi UI to change sensor values
- **Click the Vibrate button** to trigger vibration detection
- **Toggle the Flame switch** to simulate fire detection
- Watch the dashboard update in real-time!

---

## 🔌 Hardware Deployment

The same firmware runs on real hardware with **zero code changes** — only the server URL needs updating.

### Steps for Physical ESP32

1. Open `esp32/src/sketch.ino`
2. Change this line:
   ```cpp
   const char* SERVER_URL = "http://host.wokwi.internal:4000/api/data";
   ```
   To your backend machine's IP:
   ```cpp
   const char* SERVER_URL = "http://192.168.1.100:4000/api/data";
   ```
3. Update WiFi credentials:
   ```cpp
   const char* WIFI_SSID     = "YourWiFiName";
   const char* WIFI_PASSWORD = "YourWiFiPassword";
   ```
4. Flash the firmware to your ESP32 via USB:
   ```bash
   pio run --target upload
   ```

### Hardware Pin Mapping

| ESP32 Pin | Connected Sensor/Actuator |
|-----------|--------------------------|
| GPIO 15 | DHT22 (Data) |
| GPIO 34 | MQ-135 (Analog) |
| GPIO 35 | MQ-9 (Analog) |
| GPIO 32 | FSR Force Sensor (Analog) |
| GPIO 33 | Load Cell (Analog) |
| GPIO 36 | Capacitive Moisture Sensor (Analog) |
| GPIO 25 | Vibration Switch (Digital, Pull-up) |
| GPIO 26 | Flame IR Sensor (Digital, Pull-down) |
| GPIO 14 | Red LED |
| GPIO 12 | Green LED |
| GPIO 27 | Buzzer |
| GPIO 13 | Relay Module (Fan Control) |
| GPIO 21 | LCD SDA (I2C) |
| GPIO 22 | LCD SCL (I2C) |

> **Note:** All analog sensors use ADC1 pins (32–36), which are safe to use alongside WiFi. ADC2 pins are blocked by the ESP32's WiFi driver.

---

## 🌍 Real-World Applications

While this project was built for grain storage monitoring, the same architecture and ideology can be adapted for a wide range of IoT use cases:

| Domain | Application |
|--------|------------|
| 🌾 **Agriculture** | Grain silos, cold storage warehouses, greenhouse climate control, soil health monitoring |
| 🏭 **Industrial** | Factory floor environment monitoring, chemical storage safety, server room climate control |
| 🏠 **Smart Home** | Home air quality monitoring, gas leak detection, kitchen fire prevention |
| 🏥 **Healthcare** | Medical storage (vaccines, blood banks) temperature compliance, pharmaceutical warehouse monitoring |
| 🚚 **Supply Chain** | Cold chain logistics for perishable goods, container environment tracking during transit |
| ⛏️ **Mining** | Underground mine ventilation monitoring, toxic gas detection, structural vibration analysis |
| 🐄 **Animal Husbandry** | Poultry farm temperature control, dairy storage monitoring, livestock barn ventilation |
| 🏗️ **Construction** | Concrete curing environment monitoring, hazardous material storage safety |

> The core principle is the same everywhere: **sense → evaluate → actuate → visualize**. Swap the sensors and thresholds, and this system becomes a universal IoT monitoring platform.

---

## 📸 Screenshots

### Command Center — Normal State
![Normal](./screenshots/normal.png)

### Command Center — Critical Alert
![Critical Alert](./screenshots/alert.png)

### Data Archives
![Data Archives](./screenshots/archieves.png)

### Wokwi Simulator
![Wokwi Simulator](./screenshots/wokwi.png)

---

## 🏆 Acknowledgments

This project was built during an **IoT Hackathon** organized at VIT Vellore University. It demonstrates real-world applications of embedded systems, real-time communication, and modern web technologies working together to solve agricultural storage challenges.

---

## 📄 License

This project is licensed under the **MIT License** — see the [LICENSE](LICENSE) file for details.

Copyright © 2026 Purv Patel

---

<p align="center">
  Made with ❤️ for smarter grain storage
</p>
