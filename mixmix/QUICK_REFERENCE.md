# 🎯 Quick Reference Card

## 📦 Creating Release Build

```bash
# In Xcode
1. Product → Scheme → Edit Scheme → Release
2. Product → Clean Build Folder (⇧⌘K)
3. Product → Build (⌘B)
4. Product → Show Build Folder in Finder
5. Copy mixmix.app from Products/Release/ to Desktop

# In Terminal
cd ~/Desktop
zip -r mixmix-v1.0.0.zip mixmix.app
```

## 🚀 GitHub Release Commands

```bash
# First time setup
cd /path/to/your/project
git init
git add .
git commit -m "Initial commit"
git remote add origin https://github.com/YOUR_USERNAME/mixmix.git
git branch -M main
git push -u origin main

# Future updates
git add .
git commit -m "Your commit message"
git push
```

## 📝 Release Checklist

Before each release:
- [ ] All code committed to Git
- [ ] Version number updated in Xcode
- [ ] CHANGELOG.md updated
- [ ] Build successful in Release mode
- [ ] App tested and works correctly
- [ ] ZIP file created
- [ ] Release notes written
- [ ] Screenshots updated (if needed)

## 🔗 Important URLs

Replace YOUR_USERNAME with your GitHub username:

- **Repository**: `https://github.com/YOUR_USERNAME/mixmix`
- **Releases**: `https://github.com/YOUR_USERNAME/mixmix/releases`
- **Issues**: `https://github.com/YOUR_USERNAME/mixmix/issues`
- **Download**: `https://github.com/YOUR_USERNAME/mixmix/releases/download/v1.0.0/mixmix-v1.0.0.zip`

## ⚙️ Xcode Settings

For each release, verify:
- **Scheme**: Release (not Debug)
- **Bundle Identifier**: Unique identifier
- **Version**: Semantic versioning (1.0.0)
- **Build Number**: Increment each build
- **Deployment Target**: macOS 12.0

## 🐛 Common Issues & Fixes

| Problem | Solution |
|---------|----------|
| "Can't find built app" | Build in Xcode first, check DerivedData |
| "Permission denied" on script | Run: `chmod +x build_release.sh` |
| "App damaged" warning | User needs to right-click → Open |
| Git push fails | Use personal access token, not password |
| Zip file too large | Clean build folder, don't include debug info |

## 📊 Version Numbering

Follow semantic versioning: `MAJOR.MINOR.PATCH`

- **MAJOR** (1.0.0): Breaking changes, major redesign
- **MINOR** (1.1.0): New features, backwards compatible
- **PATCH** (1.0.1): Bug fixes only

Examples:
- v1.0.0 - Initial release
- v1.0.1 - Fix AirPods bug
- v1.1.0 - Add keyboard shortcuts
- v2.0.0 - Complete redesign

## 🎨 Marketing Tips

### Good README sections:
1. Hero image/screenshot
2. Feature list with emojis
3. Installation instructions
4. Usage examples
5. Troubleshooting
6. License

### Where to share:
- [ ] Reddit: r/macapps, r/SideProject
- [ ] Hacker News: Show HN
- [ ] Twitter/X with #macOS hashtag
- [ ] Product Hunt (after 100 users)
- [ ] Your personal network

### Screenshots to include:
- Menu bar icon
- Main mixer panel
- Volume sliders in action
- Device switching
- Settings/preferences

## 💰 Monetization Options

If your app gets popular:

1. **Keep it free** (best for growth)
   - Add "Buy me a coffee" link
   - Accept GitHub Sponsors
   
2. **Freemium model**
   - Basic features free
   - Pro features paid ($4.99)
   
3. **One-time purchase**
   - $4.99 - $9.99 via Gumroad
   - Provide license key

4. **Mac App Store**
   - $99/year dev account
   - 30% Apple commission
   - But way more exposure

## 📈 Success Metrics

Track:
- GitHub stars ⭐
- Downloads per release
- Open issues vs. closed
- Active forks
- Community engagement

Good milestones:
- 10 stars = People like it!
- 50 stars = Growing interest
- 100 stars = Successful project
- 500+ stars = Popular app!

---

**Keep this file handy for future releases!** 🚀
