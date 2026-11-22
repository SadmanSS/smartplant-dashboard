# 🌱 SmartPlant – IoT Plant Monitoring Dashboard

SmartPlant is an IoT-based plant monitoring system that allows users to monitor plant conditions in real time using an ESP32 and multiple sensors.

The system collects sensor readings and sends them to an MQTT broker. A web-based dashboard receives and displays the latest readings live, without requiring a database or data storage.

## ✨ Features

- 🌿 Real-time soil moisture monitoring
- 🌡️ Temperature monitoring
- 💧 Air humidity monitoring
- ☀️ Light condition detection
- 📡 Wireless communication using ESP32
- 🔄 Live sensor updates through MQTT
- 🌐 Web dashboard accessible through the internet
- 📱 Responsive dashboard interface
- 🚫 No database or historical data storage

## 🛠️ Hardware Components

| Component | Purpose |
|---|---|
| ESP32 | Main microcontroller and Wi-Fi connectivity |
| Capacitive Soil Moisture Sensor | Measures soil moisture |
| DHT22 | Measures temperature and air humidity |
| LDR Sensor Module | Detects light conditions |
| Jumper Wires | Hardware connections |
| Breadboard | Circuit assembly |

## 💻 Technologies Used

**Hardware & Embedded Systems**
- ESP32
- Arduino IDE
- C++
- Wi-Fi

**Communication**
- MQTT Protocol
- MQTT over TLS
- Secure WebSockets

**Web Development**
- HTML5
- CSS3
- JavaScript
- MQTT.js

**Hosting**
- GitHub Pages

## 🔌 Pin Configuration

| Sensor | ESP32 Pin |
|---|---|
| Soil Moisture Analog Output | GPIO 34 |
| DHT22 Data | GPIO 27 |
| LDR Digital Output | GPIO 26 |

## 🔄 System Architecture

```text
       Sensors
          |
          v
        ESP32
          |
          | Wi-Fi
          v
     MQTT Broker
          |
          | Secure WebSockets
          v
    Web Dashboard
          |
          v
    Live Sensor Data
```

## 📡 MQTT Configuration

The ESP32 publishes sensor readings to:

```text
smartplant/live
```

The dashboard subscribes to the same topic and receives incoming messages.

Example JSON message:

```json
{
  "moisture": 45,
  "temperature": 29.4,
  "humidity": 72.0,
  "light": "Bright"
}
```

**MQTT Broker:** `broker.mqtty.com`

**ESP32 MQTT Port:** `8883`

**Website WebSocket Port:** `8884`

## 📊 Dashboard Information

The dashboard displays:

- Soil moisture percentage
- Temperature in Celsius
- Air humidity percentage
- Light condition (Bright/Dark)
- MQTT connection status
- Last data update time

## 🚀 Installation and Setup

### 1. Clone the Repository

```bash
git clone https://github.com/YOUR_USERNAME/smartplant-dashboard.git
```

### 2. Open the Project

Open the project folder in Visual Studio Code.

### 3. Configure MQTT Credentials

Open `script.js` and configure the website's read-only MQTT credentials.

### 4. Run Locally

Open `index.html` using the VS Code Live Server extension.

### 5. Deploy with GitHub Pages

1. Open your GitHub repository.
2. Navigate to Settings.
3. Select Pages.
4. Choose Deploy from a branch.
5. Select the `main` branch and `/ (root)` folder.
6. Save the configuration.

Your dashboard will be available at:

```text
https://YOUR_USERNAME.github.io/smartplant-dashboard/
```

## 🔐 Security

- The ESP32 uses MQTT over TLS for secure communication.
- The website uses secure WebSockets (WSS).
- Separate MQTT credentials are used for the ESP32 and website.
- The website credential should have read-only access restricted to the `smartplant/` topic namespace.
- Never commit Wi-Fi passwords or ESP32 publishing credentials to GitHub.

**Note:** Browser-side MQTT credentials are visible to visitors. Use a restricted read-only credential and rotate it if exposed.

## 📌 Data Storage

SmartPlant is designed for live monitoring only.

- No database is used.
- No sensor history is stored by the dashboard.
- No historical charts or analytics are maintained.
- Sensor readings are displayed as they arrive.

## 👨‍💻 Project Status

**Development Status:** Active Development

More sensors and automated plant watering functionality may be integrated in future versions.

---

**SmartPlant – Making Plant Monitoring Smarter with IoT.** 🌱
