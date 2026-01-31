# Quick Start Guide

Get up and running in 10 minutes!

## 📦 What You Need

- ✅ LILYGO T-CAN485 board (~$12)
- ✅ USB-C cable
- ✅ Computer with Arduino IDE
- ✅ Access to your vehicle's CAN bus

## 🚀 5-Minute Setup

### Step 1: Install Arduino IDE (2 minutes)
1. Download from https://www.arduino.cc/en/software
2. Install and launch

### Step 2: Add ESP32 Support (2 minutes)
1. Go to **File → Preferences**
2. In "Additional Board Manager URLs", paste:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
3. Go to **Tools → Board → Boards Manager**
4. Search "ESP32" and install "esp32 by Espressif"

### Step 3: Upload Code (1 minute)
1. Open `meb_preheat_tcan485.ino` (basic) or `meb_preheat_tcan485_enhanced.ino` (WiFi)
2. For enhanced: Edit WiFi credentials at the top
3. Select **Tools → Board → ESP32 Dev Module**
4. Connect T-CAN485 via USB-C
5. Click Upload (→)

**Tip**: If upload fails, hold the BOOT button and try again.

## ⚡ Quick Test

### Without Vehicle Connection
1. Open **Tools → Serial Monitor** (115200 baud)
2. You should see:
   ```
   ╔════════════════════════════════════════╗
   ║   VW MEB Battery Preheating v2.0      ║
   ╚════════════════════════════════════════╝
   ```
3. The LED on GPIO4 should blink

### With WiFi (Enhanced Version)
1. Check Serial Monitor for IP address
2. Open browser to `http://meb-preheat.local`
3. You should see the dashboard

## 🔌 Connect to Vehicle

**⚠️ ONLY proceed if you understand automotive CAN systems!**

### Basic Connection
1. Locate gateway connector behind glove compartment
2. Connect:
   - CAN-H → Vehicle CAN-H (usually green wire)
   - CAN-L → Vehicle CAN-L (usually yellow wire)
   - GND → Vehicle GND (black wire)
3. Power via USB-C from vehicle USB port

### Full Wiring Details
See [INSTALLATION.md](INSTALLATION.md) for detailed wiring diagrams.

## ✅ Verify It Works

1. **Turn on vehicle** (ignition or ready mode)
2. **Check Serial Monitor**:
   ```
   Heating Status: OFF | Request: 0 | 0% (0%)
   Thermal Status: Optimal ✓
   Battery Temp: 15.5°C (min) / 18.2°C (max)
   ```
3. If you see temperature readings, it's working! 🎉

## 🎮 Use Manual Controls (Enhanced Only)

1. Open dashboard: `http://meb-preheat.local`
2. Click **FORCE ON** to test heating
3. Watch status change in real-time
4. Click **AUTO** to return to automatic mode

## 📊 What to Expect

### In Cold Weather (Battery < 15°C)
- System automatically activates heating
- LED shows TX activity
- Serial shows "HEATING ACTIVE"
- Dashboard shows heating status

### In Warm Weather (Battery > 15°C)
- System stays in standby
- No heating needed
- All monitoring still active

## 🆘 Troubleshooting

| Problem | Quick Fix |
|---------|-----------|
| Upload fails | Hold BOOT button during upload |
| No serial output | Set baud to 115200, press RST |
| No CAN messages | Check wiring, vehicle must be on |
| Dashboard won't load | Check WiFi credentials, try IP instead of .local |

## 📚 Next Steps

- **Read**: [README.md](README.md) for complete features
- **Learn**: [MANUAL_CONTROLS.md](docs/MANUAL_CONTROLS.md) for advanced usage
- **Customize**: Edit heating thresholds in code
- **Integrate**: Use REST API with home automation

## 💡 Pro Tips

1. **Test without vehicle first** - Verify upload works
2. **Monitor serial initially** - Watch for any errors
3. **Start with AUTO mode** - Let it run automatically first
4. **Use manual mode strategically** - Pre-heat before DC charging
5. **Keep USB accessible** - For easy power and updates

## 🎯 Real-World Usage

### Daily Commute
- Leave in AUTO mode
- System handles everything
- No interaction needed

### Road Trip with Fast Charging
- Switch to MANUAL ON 15 min before charger
- Battery pre-heated for optimal charging
- Maximum charging speed from start

### Short Errands
- Switch to MANUAL OFF
- Save energy on quick trips
- Return to AUTO for normal use

## 🔗 Resources

- **Questions?** Check [FAQ](docs/FAQ.md)
- **Issues?** See [Troubleshooting](docs/TROUBLESHOOTING.md)
- **Updates?** Watch GitHub for new releases
- **Community**: VW ID.4 Forum, Reddit r/electricvehicles

---

**Estimated Time**: Hardware setup (5 min) + Software setup (5 min) = **10 minutes total**

You're ready to go! 🚗⚡
