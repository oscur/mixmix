# 🎚️ MixMix

A sleek, lightweight macOS menu bar app for controlling audio device volumes and switching between audio inputs/outputs.

![MixMix Screenshot](screenshot.png)

## ✨ Features

- 🎧 **Quick Access**: Control all audio devices from your menu bar
- 🔊 **Volume Control**: Adjust volume for any audio device with smooth sliders
- 🔇 **Mute Toggle**: Quickly mute/unmute individual devices or the entire system
- 🎯 **Default Device**: Switch default audio input/output with one click (star icon)
- 🎨 **Modern UI**: Beautiful, translucent interface with smooth animations
- ⌨️ **Keyboard Support**: Volume changes via keyboard buttons are reflected in real-time
- 🎵 **AirPods Support**: Full volume control for Bluetooth devices
- ⚡ **Lightweight**: Minimal system resource usage
- ❌ **Easy Quit**: Quick exit button in the header (no dock icon cluttering your screen)

## 📋 Requirements

- macOS 12.0 (Monterey) or later
- Apple Silicon or Intel Mac

## 🚀 Installation

### Download & Install

1. **Download** the latest release: [mixmix-v1.0.0.zip](https://github.com/yourusername/mixmix/releases/latest)
2. **Unzip** the file
3. **Drag** `mixmix.app` to your Applications folder
4. **Open** the app (Right-click → Open if you see a warning)
5. Look for the 🎧 **headphones icon** in your menu bar!

### First Launch Warning

Since this app isn't signed with an Apple Developer certificate, macOS will show a security warning on first launch:

1. Right-click (or Control-click) on `mixmix.app`
2. Select **"Open"**
3. Click **"Open"** in the dialog that appears
4. The app will launch and you won't see this warning again

**Note**: This is safe! The source code is completely open for inspection.

## 🎯 Usage

### Basic Controls

- **Click the menu bar icon** to open the mixer panel
- **Drag sliders** to adjust volume for any device
- **Click the star icon** to set a device as default
- **Click mute button** (next to each device name) to toggle mute
- **Use keyboard volume buttons** - the UI updates automatically!

### Quick System Mute

Between the "MIXMIX" title and the quit button (X), you'll find a small **speaker icon**:
- 🔊 **Green/teal speaker** = System is unmuted
- 🔇 **Red speaker with slash** = System is muted
- Click it to instantly mute/unmute your default output device

### Quit the App

- Click the **X button** in the header, or
- Right-click the menu bar icon → Quit

## 🔒 Privacy & Permissions

MixMix requires permission to:
- **Control audio devices** (to adjust volume and switch devices)

MixMix does NOT:
- ❌ Record or access audio content
- ❌ Connect to the internet
- ❌ Collect any user data
- ❌ Track usage or analytics

## 🐛 Troubleshooting

### Volume slider is greyed out
- Some devices (like monitors with speakers) may not support volume control
- Make sure the device is set as the default audio output

### App doesn't appear in menu bar
- Check if the app is running in Activity Monitor
- Try quitting and reopening the app
- Make sure you have menu bar space (hide other icons if needed)

### AirPods volume not working
- Make sure AirPods are connected and set as default output
- Disconnect and reconnect AirPods
- Restart the app

## 🛠️ Building from Source

Want to build it yourself?

```bash
# Clone the repository
git clone https://github.com/yourusername/mixmix.git
cd mixmix

# Open in Xcode
open mixmix.xcodeproj

# Build and run (⌘R)
```

**Requirements:**
- Xcode 15.0 or later
- macOS 12.0 SDK or later

## 📝 License

MIT License - see [LICENSE](LICENSE) file for details

## 🙏 Acknowledgments

Built with:
- SwiftUI for the beautiful interface
- Core Audio for audio device management
- Love for clean, simple design ❤️

## 💬 Support

Found a bug? Have a feature request?

- **Open an issue**: [GitHub Issues](https://github.com/yourusername/mixmix/issues)
- **Contribute**: Pull requests are welcome!

## 🌟 Like this app?

If you find MixMix useful, consider:
- ⭐ **Starring this repo** on GitHub
- 🐛 **Reporting bugs** to help improve it
- 💡 **Suggesting features** you'd like to see
- 🔄 **Sharing** with others who might find it useful

---

**Made with ❤️ for macOS power users**
