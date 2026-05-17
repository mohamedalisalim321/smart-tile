# 🟦 Smart Tile
> An IoT-enabled smart floor tile that tracks steps, measures kinetic energy, and streams real-time telemetry to a sleek, responsive web dashboard. Built for ESP32/ESP8266 with zero external frontend dependencies.

![Platform](https://img.shields.io/badge/Platform-ESP32%2FESP8266-0078D7?logo=espressif&logoColor=white)
![Language](https://img.shields.io/badge/Language-C%2B%2B%2FArduino-1C90F0?logo=arduino&logoColor=white)
![Status](https://img.shields.io/badge/Status-Stable-brightgreen)
![License](https://img.shields.io/badge/License-MIT-blue.svg)

## ✨ Features
- 📊 **Embedded Web Dashboard** – Modern glassmorphism UI stored in `PROGMEM` (no external files)
- 📈 **Live Activity Graph** – Smooth Canvas-based visualization of press/release states
- ⚡ **Energy & Step Tracking** – Real-time kinematic energy calculation per impact
- 🔁 **REST API Endpoints** – `/data`, `/reset`, `/reboot` for remote monitoring & control
- 📱 **Fully Responsive** – Optimized for mobile & desktop, no CDN/external assets
- 💾 **RAM-Optimized** – All HTML/CSS/JS compressed & served directly from flash

## 🛠️ Hardware Requirements
| Component          | Recommendation                          |
|--------------------|-----------------------------------------|
| Microcontroller    | ESP32 or ESP8266                        |
| Sensor             | Piezo discs                             |
| Wiring             | Jumper wires, breadboard, 3.3V regulator|
| Power              | 5V USB or 3.7V LiPo (regulated to 3.3V) |

## 📦 Software & Dependencies
- Arduino IDE 2.x / PlatformIO / VS Code
- Required Libraries:
  - `ESPAsyncWebServer` *(or `WebServer` for ESP8266)*
  - `ArduinoJson`
  - `WiFi` *(built-in)*
    
## 🚀 Installation & Setup
1. **Clone the repository**
   ```bash
   git clone https://github.com/<your-username>/smart-tile.git
   cd smart-tile
   ```
2. **Install dependencies** via Arduino Library Manager or `platformio.ini`
3. **Configure credentials** in `config.h` (Wi-Fi SSID/Password, sensor pins, thresholds)
4. **Upload firmware** to your ESP board
5. **Open Serial Monitor** (115200 baud) to get the assigned IP address
6. **Access dashboard** at `http://<ESP_IP>`

## 🌐 API Endpoints
| Endpoint   | Method | Description                  | Response Example                          |
|------------|--------|------------------------------|-------------------------------------------|
| `/data`    | GET    | Live telemetry JSON          | `{"steps":42,"energyJ":1.234,"pressed":true,"ip":"192.168.1.10","uptime":"02:14:33"}` |
| `/reset`   | GET    | Clear step/energy counters   | `200 OK`                                  |
| `/reboot`  | GET    | Soft-restart the ESP         | `200 OK` *(disconnects briefly)*          |

## 🎨 Dashboard Preview
> <img width="567" height="648" alt="image" src="https://github.com/user-attachments/assets/f45f02ce-c577-4547-9c46-70b55385aa2a" />  
> Features live metrics, animated press state, and a smooth activity graph. Fully dark-mode & mobile-ready.

## 🤝 Contributing
1. Fork the repo
2. Create your feature branch (`git checkout -b feature/your-feature`)
3. Commit changes (`git commit -m 'Add your feature'`)
4. Push to branch (`git push origin feature/your-feature`)
5. Open a Pull Request

## 📜 License
Distributed under the **MIT License**. See `LICENSE` for details.

## 🙏 Acknowledgments
- ESP32/ESP8266 community & Espressif documentation
- Canvas API for lightweight, dependency-free graphing
