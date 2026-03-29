# 🚀 GitHub Release Guide - Step by Step

Follow these exact steps to publish MixMix v1.0.0 on GitHub.

## ✅ Pre-Release Checklist

Before starting, make sure you have:
- [ ] Xcode project builds without errors
- [ ] All code is committed to your local Git repository
- [ ] GitHub account created
- [ ] Git installed on your Mac

---

## 📋 Step-by-Step Instructions

### Step 1: Create the Release Build

#### In Xcode:
1. Open your MixMix project
2. Select **Product** → **Scheme** → **Edit Scheme**
3. Select **Run** from the left sidebar
4. Change **Build Configuration** to **Release**
5. Click **Close**
6. Select **Product** → **Clean Build Folder** (⇧⌘K)
7. Select **Product** → **Build** (⌘B)
8. Wait for build to complete

#### Export the App:
1. Select **Product** → **Show Build Folder in Finder**
2. Navigate to: **Products** → **Release**
3. You should see **mixmix.app**
4. Right-click on **mixmix.app** → **Show in Finder**
5. Copy **mixmix.app** to your Desktop

### Step 2: Create the Release ZIP

Open **Terminal** and run:

```bash
cd ~/Desktop
zip -r mixmix-v1.0.0.zip mixmix.app
```

You should now have `mixmix-v1.0.0.zip` on your Desktop.

### Step 3: Test the Release

Before publishing, test it:

```bash
# Create test folder
mkdir ~/Desktop/test-release
cd ~/Desktop/test-release

# Copy and unzip
cp ~/Desktop/mixmix-v1.0.0.zip .
unzip mixmix-v1.0.0.zip

# Test the app
open mixmix.app
```

Verify:
- [ ] App opens (you'll need to right-click → Open)
- [ ] Icon appears in menu bar
- [ ] All features work correctly
- [ ] No crashes

If everything works, **quit the app** and continue.

### Step 4: Create GitHub Repository

#### If you don't have a GitHub account:
1. Go to [github.com](https://github.com)
2. Click **Sign up**
3. Follow the steps to create your account

#### Create the repository:
1. Log in to GitHub
2. Click the **+** icon (top-right) → **New repository**
3. Enter details:
   - **Repository name**: `mixmix`
   - **Description**: "A sleek macOS menu bar app for audio device control"
   - **Public** (so others can download)
   - ✅ Check **Add a README file** (skip this, we have one)
   - **License**: MIT License
4. Click **Create repository**

### Step 5: Push Your Code to GitHub

#### Initialize Git (if not already done):

```bash
# Navigate to your project folder
cd /path/to/your/mixmix/project

# Initialize git (skip if already done)
git init

# Add all files
git add .

# Make first commit
git commit -m "Initial commit - MixMix v1.0.0"
```

#### Connect to GitHub:

Replace `YOUR_USERNAME` with your actual GitHub username:

```bash
# Add remote
git remote add origin https://github.com/YOUR_USERNAME/mixmix.git

# Push to GitHub
git branch -M main
git push -u origin main
```

You'll be prompted for your GitHub username and password (or personal access token).

### Step 6: Create GitHub Release

#### On GitHub website:

1. Go to your repository: `https://github.com/YOUR_USERNAME/mixmix`
2. Click **Releases** (right sidebar)
3. Click **Create a new release**

#### Fill in Release Details:

**Tag version:**
```
v1.0.0
```

**Release title:**
```
MixMix v1.0.0 - Initial Release
```

**Description** (copy this):

```markdown
## 🎚️ MixMix v1.0.0 - Initial Release

A sleek macOS menu bar app for controlling audio devices!

### ✨ Features

- 🎧 Quick access audio mixer in your menu bar
- 🔊 Volume control for all audio devices
- 🔇 Mute/unmute any device instantly
- 🎯 Switch default audio device with one click
- ⌨️ Real-time updates from keyboard volume buttons
- 🎵 Full AirPods & Bluetooth device support
- 🎨 Beautiful translucent interface
- ⚡ Lightweight and fast

### 📥 Installation

1. Download `mixmix-v1.0.0.zip` below
2. Unzip and drag to Applications
3. **Important**: Right-click → Open (first time only)
4. Look for the 🎧 icon in your menu bar!

See [INSTALLATION.md](https://github.com/YOUR_USERNAME/mixmix/blob/main/INSTALLATION.md) for detailed instructions.

### ⚠️ First Launch

Since this app isn't code-signed, you'll see a security warning:
- Right-click the app → Select "Open"
- Click "Open" in the dialog
- The app is safe! Full source code available for inspection

### 📋 Requirements

- macOS 12.0 (Monterey) or later
- Apple Silicon or Intel Mac

### 🐛 Known Issues

- Some devices may not support volume control
- Security warning on first launch (expected)

### 🙏 Feedback

Found a bug? Want a feature? [Open an issue!](https://github.com/YOUR_USERNAME/mixmix/issues)

---

**First release! 🎉** Thanks for trying MixMix!
```

#### Upload Release File:

4. Scroll down to **Attach binaries**
5. Drag and drop **mixmix-v1.0.0.zip** from your Desktop
6. Wait for upload to complete
7. Click **Publish release**

🎉 **You're done!**

---

## 📢 After Publishing

### Share Your Release

Your download link will be:
```
https://github.com/YOUR_USERNAME/mixmix/releases/download/v1.0.0/mixmix-v1.0.0.zip
```

Share it:
- On Twitter/X
- On Reddit (r/macapps)
- On Hacker News
- With friends!

### Update README

Don't forget to update the README.md download link to your actual GitHub URL.

### Monitor Issues

Check your GitHub repository regularly for:
- Bug reports
- Feature requests
- Questions

---

## 🔄 Future Releases

When you want to release v1.1.0:

1. Make your changes
2. Update `CHANGELOG.md`
3. Build new release version
4. Create new ZIP: `mixmix-v1.1.0.zip`
5. Create new GitHub release with tag `v1.1.0`
6. Upload new ZIP
7. Update download links

---

## 💡 Tips

### Getting More Users

1. **Add screenshots** to your README
   - Take screenshots of the app in action
   - Use ⌘⇧4 to capture specific areas
   - Add to README with: `![Screenshot](screenshot.png)`

2. **Create a demo GIF**
   - Use QuickTime to record screen
   - Convert to GIF with [ezgif.com](https://ezgif.com)
   - Adds visual appeal to your README

3. **Add a website** (optional)
   - Use GitHub Pages for free hosting
   - Create a simple landing page
   - Point a custom domain (optional)

### Making It Easier to Install

If you get 50+ users, consider:
- Getting Apple Developer account ($99/year)
- Code signing the app (removes warnings)
- Notarizing the app (even better)
- Adding automatic updates (Sparkle framework)

---

**Need help?** Feel free to ask! 🚀
