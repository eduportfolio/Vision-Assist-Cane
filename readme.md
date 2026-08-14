# 🚨 ESP32 Emergency SOS & Obstacle Warning System

An intelligent embedded system built on the **ESP32** microcontroller, integrating a **Neo-6M GPS Module**, an **HC-SR04 Ultrasonic Sensor**, and the **Telegram Bot API**. 

The system provides real-time local collision audio alerts via a buzzer, while allowing users to trigger an emergency SOS button that instantly transmits exact GPS coordinates alongside a direct Google Maps link to a specified Telegram group/channel.

---

## 📌 Key Features

* **🚨 Emergency SOS Alerts:** Instantly dispatches an emergency message with an accurate Google Maps location link to a Telegram group or channel upon pressing the SOS button.
* **🛰️ Real-Time GPS Tracking:** Uses the `TinyGPS++` library to process raw NMEA data streams over UART2, optimized to lock and verify real coordinates before transmission.
* **🦇 High-Frequency Obstacle Detection:** Measures distance continuously using non-blocking execution ($60\text{ms}$ interval) via the HC-SR04 sensor, triggering a buzzer alarm when obstacles are detected within $\le 20\text{cm}$.
* **🌐 Secure HTTPS Connection (JSON Payload):** Transmits data via the Telegram API using HTTP `POST` with a JSON formatted payload, eliminating the need for URL encoding overhead and ensuring proper multi-line message rendering.
* **🔄 Auto-Reconnect Mechanism:** Automatically checks and restores Wi-Fi and SSL connections if silent network drops occur.

---

## 🛠️ Hardware Wiring & Pinout

| Component | Component Pin | ESP32 Connection Pin | Notes |
| :--- | :--- | :--- | :--- |
| **Neo-6M GPS** | TX | `GPIO 16` (RX2) | Hardware UART2 |
| | RX | `GPIO 17` (TX2) | Hardware UART2 |
| **HC-SR04** | Trig | `GPIO 23` | Ultrasonic trigger pulse output |
| | Echo | `GPIO 18` | Stepped down to $3.3\text{V}$ via voltage divider |
| **SOS Button** | OUT / Signal | `GPIO 4` | Configured with `INPUT_PULLDOWN` |
| **Buzzer** | I/O (Signal) | `GPIO 19` | Status indicators & Audible alarm |

> ⚠️ **Hardware Safety Note (Echo Pin Stept-Down):**
> The Echo pin of the HC-SR04 outputs a $5\text{V}$ signal, whereas the ESP32 GPIO pins operate strictly at a $3.3\text{V}$ logic level. A voltage divider circuit must be placed before connecting to `GPIO 18`:
> * **R1 (Echo ➔ GPIO 18):** $1\text{k}\Omega$
> * **R2 (GPIO 18 ➔ GND):** $2\text{k}\Omega$ *(achieved by wiring two $1\text{k}\Omega$ resistors in series)*.

---

## 💻 Software Setup & Dependencies

### 1. Required Libraries (Arduino IDE)
Install the following dependencies via the **Library Manager** in Arduino IDE:
* `TinyGPS++` by Mikal Hart
* `WiFiClientSecure` *(Built-in with ESP32 Core)*
* `HTTPClient` *(Built-in with ESP32 Core)*

### 2. Configuration Parameters

Update your network credentials and Telegram Bot configurations directly within the `.ino` sketch:

```cpp
// Wi-Fi Configuration
const char* ssid     = "YOUR_WIFI_NAME";     
const char* password = "YOUR_WIFI_PASSWORD";        

// Telegram Bot Configuration
String botToken = "YOUR_BOT_TOKEN"; 
String chatId   = "YOUR_CHAT_ID"; 
⚡ System Workflow
Đoạn mã
flowchart TD
    A[Boot ESP32] --> B[Connect to Wi-Fi & Initialize GPS UART2]
    B --> C{Main Loop}
    C -->|Continuous Stream| D[Update NMEA GPS via UART2]
    C -->|Every 60ms| E[Measure Distance via HC-SR04]
    E -->|< 20cm| F[Activate Buzzer Alarm]
    C -->|SOS Button = HIGH| G[Wait up to 5s for GPS Lock]
    G -->|Lock Acquired| H[Send Telegram POST JSON & Beep 3 Times]
    G -->|Lock Failed| I[Sound 2 Long Beeps for GPS Error]
📊 Repository Structure
Plaintext
├── ESP32_SOS_GPS_Telegram.ino  # Main application source code
├── README.md                   # Project documentation
└── schematics/                 # Wiring diagrams & schematics (optional)
📝 License
This project is open-source and distributed under the MIT License. Feel free to modify, distribute, and integrate it into your personal or commercial applications.