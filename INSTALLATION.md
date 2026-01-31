# Installation Guide

## Prerequisites

### Required Hardware
- **LILYGO T-CAN485 board** (available at [lilygo.cc](https://lilygo.cc/products/t-can485))
- **USB-C cable** for programming and power
- **CAN bus connection** to your vehicle
- Computer with USB port

### Required Software
- Arduino IDE (2.0 or higher recommended)
- ESP32 board support for Arduino
- USB-to-Serial drivers (CH9102 for T-CAN485)

## Step-by-Step Installation

### 1. Install Arduino IDE

Download and install Arduino IDE from the official website:
- **Windows/Mac/Linux**: https://www.arduino.cc/en/software

### 2. Install ESP32 Board Support

1. Open Arduino IDE
2. Go to **File → Preferences** (or **Arduino IDE → Settings** on Mac)
3. In "Additional Board Manager URLs", add:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
4. Click **OK**
5. Go to **Tools → Board → Boards Manager**
6. Search for "ESP32"
7. Install **"esp32 by Espressif Systems"** (version 3.0.1 or newer)
8. Wait for installation to complete

### 3. Install USB Drivers (if needed)

The T-CAN485 uses the CH9102 USB-to-serial chip.

**Windows:**
- Download from: https://github.com/Xinyuan-LilyGO/CH9102_Driver
- Run the installer
- Restart your computer

**Mac:**
- Download from: https://github.com/Xinyuan-LilyGO/CH9102_Mac_Driver
- Install and allow in System Preferences → Security & Privacy

**Linux:**
- Drivers usually included in modern kernels
- If needed, add user to dialout group:
  ```bash
  sudo usermod -a -G dialout $USER
  ```
- Log out and back in

### 4. Configure Arduino IDE

1. Go to **Tools → Board → ESP32 Arduino**
2. Select **"ESP32 Dev Module"**
3. Configure settings:

| Setting | Value |
|---------|-------|
| Upload Speed | 921600 |
| CPU Frequency | 240MHz (WiFi/BT) |
| Flash Frequency | 80MHz |
| Flash Mode | QIO |
| Flash Size | 4MB (32Mb) |
| Partition Scheme | Default 4MB with spiffs |
| Core Debug Level | None (or Info for debugging) |
| Erase All Flash Before Sketch Upload | Disabled |

### 5. Select COM Port

1. Connect T-CAN485 to your computer via USB-C
2. Go to **Tools → Port**
3. Select the port showing "USB-SERIAL CH340" or similar
   - **Windows**: Usually COM3 or higher
   - **Mac**: Usually /dev/cu.usbserial-*
   - **Linux**: Usually /dev/ttyUSB0 or /dev/ttyACM0

### 6. Choose Your Version

Download one of the `.ino` files from this repository:

**Option A: Basic Version** (`meb_preheat_tcan485.ino`)
- Simple, standalone operation
- Serial monitor output only
- No WiFi required
- Best for: Simple installations, testing

**Option B: Enhanced Version** (`meb_preheat_tcan485_enhanced.ino`)
- WiFi web interface
- Real-time dashboard
- OTA updates
- Statistics tracking
- Best for: Permanent installations, remote monitoring

### 7. Configure WiFi (Enhanced Version Only)

If using the enhanced version, edit these lines near the top:

```cpp
const char* WIFI_SSID = "YourWiFiSSID";      // Change this
const char* WIFI_PASSWORD = "YourWiFiPassword";  // Change this
const char* HOSTNAME = "meb-preheat";        // Optional: change device name
```

You can also disable WiFi:
```cpp
#define ENABLE_WIFI false  // Set to false for standalone mode
```

### 8. Upload the Code

1. Open the `.ino` file in Arduino IDE
2. Click the **Verify** button (✓) to compile
3. Wait for compilation to complete
4. Click the **Upload** button (→)
5. If upload fails:
   - Hold the **BOOT** button on the T-CAN485
   - Click Upload again
   - Release BOOT when "Connecting..." appears
6. Wait for "Done uploading" message

### 9. Verify Installation

1. Open **Tools → Serial Monitor**
2. Set baud rate to **115200**
3. Press the **RST** button on the T-CAN485
4. You should see:
   ```
   ╔════════════════════════════════════════╗
   ║   VW MEB Battery Preheating v2.0      ║
   ║   LILYGO T-CAN485 Enhanced Edition    ║
   ╚════════════════════════════════════════╝
   ```

### 10. Access Web Interface (Enhanced Version Only)

Once connected to WiFi, you can access the dashboard:

**Option 1: Using mDNS (easiest)**
- Open browser to: `http://meb-preheat.local`

**Option 2: Using IP address**
- Check serial monitor for IP address
- Open browser to: `http://192.168.x.x` (your IP)

## Troubleshooting

### Upload Issues

**Problem: "Port not found"**
- Solution: Install CH9102 drivers, reconnect board

**Problem: "Timeout connecting to board"**
- Solution 1: Hold BOOT button during upload
- Solution 2: Try lower upload speed (115200)
- Solution 3: Use different USB cable/port

**Problem: "Compilation error"**
- Solution: Ensure ESP32 board support v3.0.1+ is installed
- Check that board is set to "ESP32 Dev Module"

### Serial Monitor Issues

**Problem: Garbage characters**
- Solution: Set baud rate to 115200

**Problem: No output**
- Solution: Press RST button after upload

### WiFi Issues (Enhanced Version)

**Problem: WiFi won't connect**
- Check SSID and password are correct
- Ensure 2.4GHz WiFi (5GHz not supported)
- Move closer to router

**Problem: Can't access web interface**
- Try IP address instead of mDNS
- Check firewall settings
- Ensure device and computer on same network

### CAN Communication Issues

**Problem: No CAN messages received**
- Verify CAN wiring (CAN-H, CAN-L)
- Check CAN speed (should be 500 kbps)
- Ensure vehicle is powered on
- Check termination resistor

## Next Steps

Once installation is complete, proceed to:
- [Hardware Connection Guide](HARDWARE_SETUP.md) - Connect to your vehicle
- [Usage Guide](USAGE.md) - Learn how to use the system
- [API Documentation](API.md) - For custom integrations

## Getting Help

If you encounter issues:
1. Check the [Troubleshooting](TROUBLESHOOTING.md) guide
2. Review [FAQ](FAQ.md)
3. Search [existing issues](https://github.com/yourusername/meb-preheat-tcan485/issues)
4. Create a new issue with:
   - Arduino IDE version
   - ESP32 board support version
   - T-CAN485 board version
   - Complete error message
   - Serial monitor output

## Safety Warning

⚠️ **Important**: Working with your vehicle's CAN bus carries risks. Only proceed if you:
- Understand automotive CAN bus systems
- Accept the risk of potential warranty void
- Are comfortable with the safety implications
- Have thoroughly read all documentation

This system uses the same messages as the built-in BMS, but modifications to vehicle systems should be done with extreme caution.
