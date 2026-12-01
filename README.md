# ESP32 360° Autonomous Ultrasonic Radar (Dual-Laptop Wi-Fi Telemetry)

An autonomous 360-degree ultrasonic radar system built with an **ESP32**, a single **180° servo motor**, and **two back-to-back ultrasonic sensors**. The ESP32 runs a non-blocking scanning state machine and hosts a self-contained HTTP + WebSocket server, allowing one laptop to handle firmware development/USB debugging while a second laptop displays the live 360° radar interface wirelessly in any web browser.

---

## 🌟 Key Features

* **Full 360° Coverage with a 180° Servo:** Two ultrasonic sensors mounted 180° apart on a single servo horn scan `0°–180°` and `180°–360°` simultaneously without wire tangling or slip rings.
* **Acoustic Crosstalk Prevention:** Sequential sensor triggering with a `20 ms` acoustic decay guard prevents Sensor 2 from picking up stray echoes from Sensor 1.
* **Autonomous & Non-Blocking Architecture:** Driven by a `millis()` state machine so servo motion, ultrasonic polling, HTTP page serving, and WebSocket streaming run concurrently without blocking.
* **Dual-Mode Wi-Fi (`WIFI_AP_STA`):**
  * **Always-On Access Point (`ESP32-Radar-AP`):** Broadcasts its own local Wi-Fi network at `http://192.168.4.1`, bypassing campus firewalls and router client isolation.
  * **Optional Station Mode (`STA`):** Simultaneously connects to an existing router or mobile hotspot if configured.
* **Zero-Install Web Radar Dashboard:** Embedded HTML5 Canvas, CSS, and JavaScript interface stored in `PROGMEM`—no Python, Node.js, or external apps required on the viewing laptop.
* **Live Calibration Controls:** Adjust maximum display range (`50–400 cm`) and fine-tune angular mounting offsets for both sensors directly in the browser UI.

---

## 🛠️ Hardware Requirements

* **Microcontroller:** ESP32 Development Board (38-pin / 30-pin ESP32-WROOM-32 DevKit)
* **Actuator:** 1× Micro Servo Motor (SG90 or MG90S, ~180° mechanical travel)
* **Sensors:** 2× Ultrasonic Distance Sensors (HC-SR04 or 3.3V-compatible HC-SR04P / RCWL-1601)
* **Prototyping & Power:**
  * Breadboard and jumper wires
  * 2× **1 kΩ** resistors and 2× **2 kΩ** resistors *(required for 5V-to-3.3V Echo voltage dividers if using standard 5V HC-SR04 sensors)*
  * $470\text{ }\mu\text{F}$–$1000\text{ }\mu\text{F}$ electrolytic capacitor *(recommended across `5V` and `GND` rails to prevent brownout resets during Wi-Fi + servo current spikes)*

---

## 🔌 Wiring & Pinout

> **⚠️ Hardware Safety Note:** Standard HC-SR04 sensors output a **5V** signal on the `Echo` pin, whereas ESP32 GPIOs are strictly **3.3V tolerant**. Use a simple voltage divider (`1 kΩ` series resistor from Echo to GPIO, and `2 kΩ` resistor from GPIO to GND) on each Echo line. Avoid strapping pin `GPIO 12` so boot voltage selection is never interrupted.

| Component | Pin | ESP32 GPIO / Rail | Notes |
|---|---|---|---|
| **Servo Motor** | Signal | **GPIO 13** | 50Hz hardware LEDC PWM |
| | VCC | **5V Rail (`VIN`)** | Use external 5V supply with shared GND if USB power causes resets |
| | GND | **GND Rail** | Common ground with ESP32 |
| **Sensor 1 (Front: `0°–180°`)** | TRIG | **GPIO 25** | Trigger output |
| | ECHO | **GPIO 14** | Connect via `1 kΩ / 2 kΩ` voltage divider (if 5V sensor) |
| | VCC / GND | **5V / GND** | Power rails |
| **Sensor 2 (Back: `180°–360°`)** | TRIG | **GPIO 27** | Trigger output |
| | ECHO | **GPIO 26** | Connect via `1 kΩ / 2 kΩ` voltage divider (if 5V sensor) |
| | VCC / GND | **5V / GND** | Power rails |

---

## 📂 Repository Structure

```text
├── platformio.ini          # PlatformIO board config & library dependencies
└── src/
    ├── main.cpp            # Non-blocking scanning state machine, HTTP & WebSocket servers
    └── radar_webpage.h     # Embedded HTML5/CSS/JS 360° radar dashboard (PROGMEM)
```

---

## 🚀 Setup & Installation (VS Code + PlatformIO)

1. **Clone the Repository:**
   ```bash
   git clone https://github.com/<your-username>/<your-repo-name>.git
   cd <your-repo-name>
   ```
2. **Open in VS Code:**
   * Install the **PlatformIO IDE** extension in VS Code.
   * Open the cloned project folder and trust the workspace when prompted.
3. **Configure Wi-Fi Credentials (`src/main.cpp`):**
   Open `src/main.cpp` and update the network settings at the top of the file:
   ```cpp
   const char* AP_SSID = "ESP32-Radar-AP";
   const char* AP_PASS = "radar1234";      // Must be at least 8 characters

   // Optional: Connect to an existing router/hotspot simultaneously
   const char* STA_SSID = "YOUR_WIFI_SSID";
   const char* STA_PASS = "YOUR_WIFI_PASSWORD";
   ```
4. **Build & Upload:**
   * Click the **PlatformIO Build (`✓`)** icon on the bottom status bar to automatically download `ESP32Servo` and `WebSockets` and compile the firmware.
   * Connect the ESP32 via USB and click **PlatformIO Upload (`→`)**. *(Hold the `BOOT` button on the ESP32 if the terminal pauses at `Connecting....`)*.

---

## 🖥️ How to Run (Two-Laptop Operation)

1. **Developer / Host Laptop (Optional after upload):**
   * Open the Serial Monitor at **`115200` baud** to view live `SEQ` debug telemetry and verify the ESP32's IP addresses.
   * Closing the Serial Monitor or VS Code will **not** stop the radar; the ESP32 operates autonomously as long as it has 5V power.
2. **Viewer / Professor's Laptop:**
   * Connect to the Wi-Fi network **`ESP32-Radar-AP`** using password **`radar1234`** *(accept "Stay Connected" if warned about no internet access)*.
   * Open any modern web browser and navigate to:
     ```text
     http://192.168.4.1
     ```
   * The dashboard will automatically establish a WebSocket stream on port `81` (`LIVE STREAMING`) and plot real-time detections from both sensors.

---

### 🔧 Troubleshooting

* **Page `http://192.168.4.1` won't load:** Ensure your browser uses `http://` (not `https://`), verify your laptop is connected to `ESP32-Radar-AP`, and test connectivity with `ping 192.168.4.1`.
* **ESP32 keeps resetting (`Brownout detector was triggered`):** Add a $470\text{ }\mu\text{F}$–$1000\text{ }\mu\text{F}$ capacitor across the breadboard `5V` and `GND` rails, or power the servo from a dedicated 5V battery/adapter with a common ground.
* **Misaligned sensor angles on screen:** Use the **Sensor 1 Offset (°)** and **Sensor 2 Offset (°)** sliders in the webpage sidebar to calibrate the physical mounting angles in real time.
