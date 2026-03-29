# Installation Instructions for MixMix

## ⚠️ Important: Security Warning on First Launch

Since MixMix is not signed with an Apple Developer certificate, macOS Gatekeeper will prevent it from opening normally. **This is expected and safe!**

## 🔓 How to Open the App (First Time Only)

### Method 1: Right-Click Method (Recommended)

1. **Download** `mixmix-v1.0.0.zip` from the releases page
2. **Unzip** the file (double-click or use Archive Utility)
3. **Drag** `mixmix.app` to your `Applications` folder
4. **Right-click** (or Control-click) on `mixmix.app` in Applications
5. Select **"Open"** from the context menu
6. In the dialog that appears, click **"Open"** again
7. The app will launch! 🎉

After this first time, you can open it normally like any other app.

### Method 2: System Preferences Method

If you accidentally tried to open it normally and got blocked:

1. Open **System Preferences** → **Privacy & Security**
2. Scroll down to the **Security** section
3. You'll see a message about `mixmix.app` being blocked
4. Click **"Open Anyway"**
5. Confirm by clicking **"Open"**

### Method 3: Terminal Command (Advanced Users)

```bash
# Remove the quarantine attribute
xattr -d com.apple.quarantine /Applications/mixmix.app

# Then open normally
open /Applications/mixmix.app
```

## ✅ Verifying Installation

After opening, you should see:
- A **🎧 headphones icon** in your menu bar (top-right of screen)
- Click it to see the mixer panel

## 🔄 Updating

To update to a new version:
1. **Quit** the current app (click X in the menu bar panel)
2. **Delete** the old app from Applications
3. **Download** the new version
4. **Drag** the new version to Applications
5. **Open** using the same method as above

## ❓ Still Having Issues?

### The icon doesn't appear in the menu bar
- Check Activity Monitor - is `mixmix` running?
- Try quitting and reopening
- Make sure you have space in your menu bar (hide other icons if needed)

### Can't find the app after downloading
- Check your `Downloads` folder
- The app should be named `mixmix.app` after unzipping
- Make sure you unzipped the `.zip` file

### "App is damaged and can't be opened"
This happens if the download was corrupted. Try:
1. Delete the downloaded file
2. Download again
3. Use Method 3 (Terminal) to remove quarantine

## 🔒 Is This Safe?

**Yes!** The app is completely safe:
- ✅ Full source code available for inspection on GitHub
- ✅ No network access
- ✅ No data collection
- ✅ Only accesses audio devices (for volume control)
- ✅ Open source MIT license

The warning appears because:
- The app isn't notarized by Apple (requires $99/year developer account)
- macOS shows this warning for all unsigned apps
- This is normal for free, open-source software

## 💰 Want a Signed Version?

If enough people request it, I may get an Apple Developer certificate to provide:
- ✅ No security warnings
- ✅ Automatic updates
- ✅ Simpler installation

Let me know if you'd find this valuable!

---

**Need more help?** [Open an issue on GitHub](https://github.com/yourusername/mixmix/issues)
