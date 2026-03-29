# Changelog

All notable changes to MixMix will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.0.0] - 2025-03-30

### ✨ Features
- 🎧 Menu bar app for quick audio device control
- 🔊 Volume sliders for all audio input/output devices
- 🔇 Mute/unmute toggle for each device
- 🎯 Set default audio device with one click
- ⌨️ Real-time volume updates from keyboard buttons
- 🎵 Full support for Bluetooth devices (AirPods, etc.)
- 🎨 Beautiful translucent UI with smooth animations
- 🌟 Star icon to mark default devices
- ⚡ Master system mute button in header
- 📊 Live volume percentage display
- 🎛️ Separate input and output device sections
- 💨 Lightweight and fast - minimal resource usage

### 🔧 Technical
- Built with SwiftUI for modern macOS
- Core Audio integration for device management
- Polling mechanism for devices without property notifications
- Optimized memory usage and performance
- Support for macOS 12.0 (Monterey) and later
- Universal binary (Apple Silicon + Intel)

### 🐛 Known Issues
- Some devices (like monitors with speakers) may not support volume control
- First launch requires right-click → Open due to lack of code signing

---

## Future Plans

### [1.1.0] - Planned
- [ ] Keyboard shortcuts for quick actions
- [ ] Remember last used device
- [ ] Customizable menu bar icon
- [ ] Volume presets
- [ ] Dark/light theme toggle

### [1.2.0] - Planned
- [ ] Per-app volume control
- [ ] Audio device profiles
- [ ] Launch at login option
- [ ] Notification sounds toggle

### Ideas for Future Versions
- Multi-output support
- EQ controls
- Audio routing matrix
- Sample rate switching
- Audio device renaming

---

**Want to see a feature?** [Open an issue on GitHub!](https://github.com/yourusername/mixmix/issues)
