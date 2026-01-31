# Project Structure

```
meb-preheat-tcan485/
├── README.md                           # Main project documentation
├── QUICKSTART.md                       # 10-minute quick start guide
├── INSTALLATION.md                     # Detailed installation instructions
├── CHANGELOG.md                        # Version history
├── LICENSE                             # GPL-3.0 license
├── CONTRIBUTING.md                     # Contribution guidelines
├── .gitignore                          # Git ignore patterns
│
├── meb_preheat_tcan485.ino            # Basic version (standalone)
├── meb_preheat_tcan485_enhanced.ino   # Enhanced version (WiFi + controls)
│
├── docs/                               # Additional documentation
│   ├── MANUAL_CONTROLS.md             # Manual control feature guide
│   ├── API.md                         # REST API documentation (TODO)
│   ├── HARDWARE_SETUP.md              # Wiring diagrams (TODO)
│   ├── TROUBLESHOOTING.md             # Common issues (TODO)
│   └── FAQ.md                         # Frequently asked questions (TODO)
│
├── web/                                # Web interface files
│   ├── dashboard.html                 # Standalone HTML dashboard
│   ├── dashboard.jsx                  # React component version
│   └── dashboard_complete.html        # Full version with controls
│
└── examples/                           # Example integrations (TODO)
    ├── home-assistant/                # Home Assistant config
    ├── node-red/                      # Node-RED flows
    └── python/                        # Python API examples
```

## File Descriptions

### Root Files

**README.md**
- Project overview and features
- Hardware requirements
- Quick links to documentation
- Credits and license info

**QUICKSTART.md**
- 10-minute setup guide
- Minimal steps to get running
- Quick troubleshooting

**INSTALLATION.md**
- Comprehensive installation guide
- Arduino IDE setup
- Board configuration
- Driver installation

**CHANGELOG.md**
- Version history
- Feature additions
- Bug fixes
- Breaking changes

### Arduino Sketches

**meb_preheat_tcan485.ino**
- Basic standalone version
- No WiFi required
- Serial monitor output only
- ~12KB compiled size

**meb_preheat_tcan485_enhanced.ino**
- Full-featured version
- WiFi web interface
- Manual controls
- OTA updates
- REST API
- ~29KB compiled size

### Documentation (docs/)

**MANUAL_CONTROLS.md**
- How to use control modes
- API endpoints
- Integration examples
- Safety features

**API.md** (TODO)
- REST API reference
- Request/response formats
- Authentication (if added)
- Rate limiting

**HARDWARE_SETUP.md** (TODO)
- Detailed wiring diagrams
- Pin connections
- CAN bus termination
- Safety precautions

**TROUBLESHOOTING.md** (TODO)
- Common problems
- Solutions
- Diagnostic steps
- Error codes

**FAQ.md** (TODO)
- Frequently asked questions
- Community answers
- Tips and tricks

### Web Interface (web/)

**dashboard.html**
- Standalone HTML/CSS/JS
- No build step required
- Embeds in Arduino code
- Production-ready

**dashboard.jsx**
- React component
- For external apps
- Uses simulated data
- Customizable

**dashboard_complete.html**
- Full version with controls
- All features integrated
- Reference implementation

### Examples (examples/)

Planned integration examples:
- Home Assistant automation
- Node-RED flows
- Python scripts
- MQTT integration
- Voice control (Alexa/Google)

## File Sizes

| File | Size | Type |
|------|------|------|
| meb_preheat_tcan485.ino | ~12KB | Arduino |
| meb_preheat_tcan485_enhanced.ino | ~29KB | Arduino |
| dashboard.html | ~26KB | HTML |
| dashboard.jsx | ~15KB | React |
| README.md | ~9KB | Markdown |
| INSTALLATION.md | ~7KB | Markdown |

Total project size: ~150KB (documentation + code)

## Usage Recommendations

**For Beginners:**
1. Start with QUICKSTART.md
2. Upload basic version first
3. Test without vehicle
4. Read INSTALLATION.md for details

**For Advanced Users:**
1. Upload enhanced version
2. Configure WiFi
3. Access web dashboard
4. Explore API for integrations

**For Developers:**
1. Read CONTRIBUTING.md
2. Study code structure
3. Check examples/
4. Submit improvements

## Adding New Files

When adding files:
- Update this PROJECT_STRUCTURE.md
- Update CHANGELOG.md
- Add to .gitignore if needed
- Document in README.md if user-facing
