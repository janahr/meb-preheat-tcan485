# VW MEB Battery Preheating for LILYGO T-CAN485

> 🔋 Enable manual battery preheating for pre-2024 VW MEB platform vehicles using an affordable ESP32 board

[![License](https://img.shields.io/badge/license-GPLv3-blue.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-ESP32-green.svg)](https://www.espressif.com/en/products/socs/esp32)
[![Arduino](https://img.shields.io/badge/Arduino-compatible-blue.svg)](https://www.arduino.cc/)
[![PRs Welcome](https://img.shields.io/badge/PRs-welcome-brightgreen.svg)](CONTRIBUTING.md)

Port of Fredrik Gustafsson's [meb-preheat](https://github.com/jagheterfredrik/meb-preheat) project to the LILYGO T-CAN485 board, making it easier and more accessible to add battery preheating to older MEB vehicles.

![Dashboard Preview](docs/images/dashboard-preview.png)

## 📖 Table of Contents

- [What This Does](#-what-this-does)
- [Why This Matters](#-why-this-matters)
- [Compatible Vehicles](#-compatible-vehicles)
- [Features](#-features)
- [Hardware Required](#-hardware-required)
- [Quick Start](#-quick-start)
- [Documentation](#-documentation)
- [Web Dashboard](#-web-dashboard)
- [Key Improvements](#-key-improvements-over-original)
- [Safety & Disclaimers](#%EF%B8%8F-safety--disclaimers)
- [Contributing](#-contributing)
- [Credits](#-credits)
- [License](#-license)

## 🚗 What This Does

Enables **manual battery preheating/preconditioning** for pre-2024 VW MEB platform vehicles. These vehicles have all the hardware needed for battery heating but lack the software interface to activate it manually before DC fast charging.

When the battery is cold, charging speeds can be significantly reduced. This system allows you to:
- Manually trigger battery heating while driving
- Pre-warm the battery before arriving at a DC fast charger
- Maximize charging speeds in cold weather
- Monitor battery temperature in real-time

## 💡 Why This Matters

Cold batteries charge slowly. A 20-minute charge could turn into 45+ minutes when the battery is cold. By preheating the battery during your drive to the charger, you can:

- ⚡ **Save time**: Arrive at the charger with an optimal battery temperature
- 🔋 **Maximize efficiency**: Get full charging power from the start
- 🌡️ **Better for the battery**: Reduce stress from charging when cold

## 🎯 Compatible Vehicles

- **Volkswagen**: ID.3, ID.4, ID.5, ID.Buzz
- **Skoda**: Enyaq iV
- **Cupra**: Born
- **Audi**: Q4 e-tron

**Requirements:**
- Pre-2024 model year (2024+ models have this feature built-in)
- MEB platform
- Software version that lacks manual preheating UI

## ✨ Features

### Basic Version
- ✅ Automatic battery heating when temperature is below optimal
- ✅ Real-time CAN bus monitoring
- ✅ Serial console output with status information
- ✅ LED status indicators
- ✅ Minimal setup - just upload and connect

### Enhanced Version (Includes all basic features plus:)
- 🌐 **WiFi web dashboard** - Monitor from any device
- 📊 **Real-time statistics** - Track heating cycles and performance
- 📱 **Responsive design** - Works on phone, tablet, desktop
- 🔄 **OTA updates** - Update firmware wirelessly
- 📈 **Historical data** - See temperature trends
- 🎨 **Modern UI** - Beautiful, professional interface

## 🔧 Hardware Required

| Item | Price | Link | Notes |
|------|-------|------|-------|
| **LILYGO T-CAN485** | ~$12 | [Purchase](https://lilygo.cc/products/t-can485) | ESP32 with built-in CAN |
| **USB-C Cable** | ~$5 | Any quality cable | For programming & power |
| **CAN Connection** | Varies | See [hardware guide](docs/HARDWARE_SETUP.md) | Access to vehicle CAN bus |

**Total Cost: ~$17-25** (vs $40-50+ for original USB2CANFDv1 solution)

### Why T-CAN485?

- ✅ **No soldering required** - Built-in CAN transceiver
- ✅ **Easy programming** - USB-C upload (no ST-Link needed)
- ✅ **More affordable** - Half the cost of original solution
- ✅ **Arduino compatible** - Familiar development environment
- ✅ **ESP32 powered** - WiFi, Bluetooth, plenty of processing power

## 🚀 Quick Start

### 1. Install Arduino IDE & ESP32 Support

```bash
# Add ESP32 board manager URL in Arduino IDE:
# File → Preferences → Additional Board Manager URLs:
https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json

# Then: Tools → Board → Boards Manager → Search "ESP32" → Install
```

### 2. Download This Project

```bash
git clone https://github.com/yourusername/meb-preheat-tcan485.git
cd meb-preheat-tcan485
```

### 3. Configure & Upload

1. Open `meb_preheat_tcan485.ino` (basic) or `meb_preheat_tcan485_enhanced.ino` (WiFi)
2. For enhanced version: Edit WiFi credentials
   ```cpp
   const char* WIFI_SSID = "YourNetwork";
   const char* WIFI_PASSWORD = "YourPassword";
   ```
3. Select **Tools → Board → ESP32 Dev Module**
4. Select your COM port
5. Click Upload ⬆️

### 4. Connect to Vehicle

See [Hardware Setup Guide](docs/HARDWARE_SETUP.md) for detailed wiring instructions.

**Basic connection:**
- CAN-H → Vehicle CAN-H
- CAN-L → Vehicle CAN-L
- GND → Vehicle GND
- Power via USB-C from vehicle USB port

### 5. Use It!

**Basic Version:**
- Connect USB power
- System automatically activates heating when battery is cold
- Monitor via Serial console (115200 baud)

**Enhanced Version:**
- Connect to WiFi
- Open browser to `http://meb-preheat.local`
- View real-time dashboard

## 📚 Documentation

| Document | Description |
|----------|-------------|
| [Installation Guide](INSTALLATION.md) | Detailed setup instructions |
| [Hardware Setup](docs/HARDWARE_SETUP.md) | Vehicle wiring guide |
| [Usage Guide](docs/USAGE.md) | How to use the system |
| [API Documentation](docs/API.md) | REST API reference |
| [Troubleshooting](docs/TROUBLESHOOTING.md) | Common issues & solutions |
| [FAQ](docs/FAQ.md) | Frequently asked questions |

## 🎨 Web Dashboard

The enhanced version includes a beautiful, modern web interface:

**Features:**
- 📊 Real-time battery status
- 🌡️ Temperature monitoring (min/max)
- ⚡ Charging power predictions
- 📈 Session statistics
- 🔥 Heating cycle tracking
- 📱 Fully responsive design
- 🌙 Dark mode optimized

**Preview:**
```
http://meb-preheat.local
```

See [dashboard.html](dashboard.html) for the standalone version or try the [React component](dashboard.jsx).

## 🔄 Key Improvements Over Original

| Original (USB2CANFDv1) | This Port (T-CAN485) |
|------------------------|----------------------|
| Zephyr RTOS | Arduino Framework |
| ST-Link programmer needed | USB-C upload |
| $40-50+ hardware | ~$12 hardware |
| Complex setup | Simple Arduino IDE |
| Serial output only | Web dashboard available |
| Manual code updates | OTA updates (enhanced) |
| No statistics tracking | Full session stats |

**Same reliability, easier implementation, more features!**

## ⚠️ Safety & Disclaimers

### Important Warnings

- **Use at your own risk** - This modifies vehicle behavior
- **May void warranty** - Consult your dealer first
- **No guarantees** - This is experimental software
- **Safety features intact** - Vehicle BMS has built-in protections
- **Test carefully** - Verify operation before relying on it

### What Could Go Wrong?

The vehicle's BMS (Battery Management System) has multiple safety layers:
- Temperature limits (won't overheat)
- Power limits (caps heating power)
- Fault detection (stops on errors)

This system sends the same messages the BMS expects from the factory preheating feature. It cannot override safety limits.

### Recommendations

- ✅ Test in safe conditions first
- ✅ Monitor serial output initially
- ✅ Keep original wiring accessible
- ✅ Document your installation
- ✅ Join the community for support

## 🤝 Contributing

Contributions are welcome! Please see [CONTRIBUTING.md](CONTRIBUTING.md) for guidelines.

**Ways to contribute:**
- 🐛 Report bugs
- 💡 Suggest features
- 📝 Improve documentation
- 🔧 Submit pull requests
- ⭐ Star the project!

## 🙏 Credits

- **Original Author**: Fredrik Gustafsson ([@jagheterfredrik](https://github.com/jagheterfredrik))
- **Original Project**: [meb-preheat](https://github.com/jagheterfredrik/meb-preheat)
- **Hardware**: LILYGO T-CAN485 by [Xinyuan LILYGO](https://github.com/Xinyuan-LilyGO)
- **Community**: VW ID.4 Forum contributors

## 📄 License

This project is licensed under the GNU General Public License v3.0 - see the [LICENSE](LICENSE) file for details.

This is a derivative work based on [meb-preheat](https://github.com/jagheterfredrik/meb-preheat) and maintains compatibility with its licensing.

## 🔗 Useful Links

- [Original meb-preheat Project](https://github.com/jagheterfredrik/meb-preheat)
- [LILYGO T-CAN485 Hardware Repo](https://github.com/Xinyuan-LilyGO/T-CAN485)
- [VW ID.4 Forum Discussion](https://www.vwidtalk.com/threads/preheating-for-pre-2024-id-4.18511/)
- [InsideEVs Article](https://insideevs.com/news/774611/vw-id3-id4-skoda-enyaq-battery-preconditioning-mod/)
- [ESP32 Arduino Core](https://github.com/espressif/arduino-esp32)

## 📧 Support

- 💬 [Discussions](https://github.com/yourusername/meb-preheat-tcan485/discussions)
- 🐛 [Issue Tracker](https://github.com/yourusername/meb-preheat-tcan485/issues)
- 📧 Email: your.email@example.com

---

<p align="center">
  Made with ❤️ for the EV community
  <br>
  <sub>Not affiliated with Volkswagen AG</sub>
</p>

