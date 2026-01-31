# Contributing to MEB Preheat T-CAN485

Thank you for your interest in contributing! This project welcomes contributions from the community.

## 🤝 How to Contribute

### Reporting Bugs

1. **Check existing issues** first
2. **Create a new issue** with:
   - Clear, descriptive title
   - Arduino IDE version
   - ESP32 board support version
   - T-CAN485 board version
   - Complete error message
   - Serial monitor output
   - Steps to reproduce

### Suggesting Features

1. **Check existing issues/discussions**
2. **Create a feature request** with:
   - Clear use case
   - Expected behavior
   - Why it would be useful
   - Any implementation ideas

### Pull Requests

1. **Fork the repository**
2. **Create a feature branch**:
   ```bash
   git checkout -b feature/amazing-feature
   ```
3. **Make your changes**
4. **Test thoroughly**:
   - Upload to real hardware
   - Test both basic and enhanced versions
   - Verify no regressions
5. **Commit with clear messages**:
   ```bash
   git commit -m "Add amazing feature"
   ```
6. **Push to your fork**:
   ```bash
   git push origin feature/amazing-feature
   ```
7. **Open a Pull Request**

## 📝 Coding Standards

### Arduino Code
- **Indentation**: 4 spaces
- **Braces**: K&R style
- **Comments**: Explain why, not what
- **Functions**: Descriptive names, single responsibility
- **Constants**: UPPER_CASE with underscores
- **Variables**: camelCase

Example:
```cpp
// Good
const int CAN_SPEED_MODE = 23;
bool shouldActivateHeating = false;

void checkBatteryTemperature() {
    // Check if battery needs heating
    if (battery.temp < OPTIMAL_TEMP) {
        activateHeating();
    }
}

// Avoid
int x = 23;  // What is x?
if(temp<15){heat();}  // Hard to read
```

### Documentation
- **Markdown**: Use proper formatting
- **Comments**: Keep up-to-date with code changes
- **Examples**: Provide working examples
- **Links**: Keep links valid

## 🧪 Testing

Before submitting:

1. **Compile both versions**:
   - Basic version compiles without errors
   - Enhanced version compiles without errors

2. **Upload to hardware**:
   - Verify serial output
   - Test CAN communication (if possible)
   - Check WiFi connectivity (enhanced)
   - Test web dashboard (enhanced)

3. **Test new features**:
   - Happy path works
   - Error cases handled
   - Edge cases considered

## 📋 Areas for Contribution

### High Priority
- [ ] Additional vehicle testing (ID.3, Enyaq, etc.)
- [ ] Improved error handling
- [ ] Better fault detection
- [ ] Unit tests for core functions
- [ ] Hardware documentation with photos

### Medium Priority
- [ ] Mobile app for iOS/Android
- [ ] Home Assistant integration
- [ ] Additional language translations
- [ ] Temperature data logging
- [ ] Configurable heating thresholds

### Nice to Have
- [ ] Data visualization/charts
- [ ] Email/SMS notifications
- [ ] Voice control integration
- [ ] Battery degradation tracking
- [ ] Trip efficiency analysis

## 🎨 Design Guidelines

### Web Interface
- **Follow existing design system**
- **Dark theme optimized**
- **Mobile-first responsive**
- **Accessible (WCAG 2.1 AA)**
- **Fast & lightweight**

### User Experience
- **Intuitive controls**
- **Clear feedback**
- **Graceful error handling**
- **Helpful error messages**
- **Safety-first approach**

## 📚 Documentation

Good documentation is as important as good code:

- **Update README** if adding features
- **Add examples** for new functionality
- **Update CHANGELOG** with changes
- **Comment complex code** adequately
- **Keep API docs** current

## ⚠️ Safety Considerations

This project modifies vehicle behavior. Contributors must:

- **Prioritize safety** above all else
- **Test thoroughly** before recommending
- **Document risks** clearly
- **Add safeguards** for new features
- **Never override** vehicle safety systems

## 🔍 Code Review Process

Pull requests will be reviewed for:

1. **Functionality**: Does it work as intended?
2. **Safety**: Any potential risks?
3. **Code quality**: Readable, maintainable?
4. **Testing**: Adequately tested?
5. **Documentation**: Properly documented?
6. **Compatibility**: Works with existing code?

## 💬 Communication

- **Be respectful** and constructive
- **Be patient** - maintainers volunteer their time
- **Be clear** in communication
- **Be helpful** to other contributors
- **Be open** to feedback

## 📜 License

By contributing, you agree that your contributions will be licensed under the GNU General Public License v3.0.

## 🙏 Recognition

All contributors will be:
- Listed in CONTRIBUTORS.md
- Mentioned in release notes
- Credited in relevant documentation

## Questions?

- **General questions**: Open a Discussion
- **Bug reports**: Open an Issue
- **Feature ideas**: Open an Issue with "Feature Request" label
- **Security concerns**: Email directly (see README)

## Thank You!

Every contribution, no matter how small, helps make this project better for the entire EV community. Thank you for taking the time to contribute! 🚗⚡
