# Changelog

All notable changes to this project will be documented in this file.

## [2.0.0] - 2026-01-31

### Added
- **Manual Control Feature**
  - AUTO mode: Automatic heating based on temperature
  - MANUAL ON: Force heating on
  - MANUAL OFF: Disable heating
  - 1-hour safety timeout for manual modes
  - Web interface control buttons
  - REST API endpoints (/control, /mode)

- **Enhanced Web Dashboard**
  - Modern dark theme with ambient effects
  - Real-time animated status indicators
  - Responsive design for mobile/desktop
  - Temperature displays with gradients
  - Statistics tracking (cycles, heating time)
  - Control panel with mode selection

- **WiFi Capabilities** (Enhanced Version)
  - Web-based monitoring interface
  - OTA (Over-The-Air) firmware updates
  - mDNS support (http://meb-preheat.local)
  - RESTful API for integrations

- **Documentation**
  - Comprehensive README with badges and tables
  - Detailed installation guide
  - Manual controls usage guide
  - API documentation
  - Safety guidelines

### Changed
- Ported from Zephyr RTOS to Arduino framework
- Switched from USB2CANFDv1 to LILYGO T-CAN485 hardware
- Improved serial console output with emojis and formatting
- Enhanced error handling and logging

### Technical Details
- ESP32 platform (240MHz)
- CAN-FD support via ESP32 TWAI driver
- 500 kbps CAN bus speed
- Extended CAN ID format (29-bit)
- UDS diagnostic protocol implementation

## [1.0.0] - Original Release

### Original Implementation (meb-preheat)
- Zephyr RTOS-based firmware
- USB2CANFDv1 hardware support
- Basic battery preheating functionality
- Serial output monitoring
- Automatic temperature-based activation

**Original Author**: Fredrik Gustafsson (@jagheterfredrik)
**Original Project**: https://github.com/jagheterfredrik/meb-preheat

---

## Version Naming

- **Major version** (X.0.0): Breaking changes or major new features
- **Minor version** (0.X.0): New features, backward compatible
- **Patch version** (0.0.X): Bug fixes, minor improvements

## Credits

This project is a port and enhancement of the original meb-preheat project.
Special thanks to Fredrik Gustafsson for the original implementation and
reverse engineering work.
