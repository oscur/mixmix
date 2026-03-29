#!/bin/bash

# mixmix App Icon Generator
# Run this script to generate app icons with edgy headphones design

echo "🎨 Generating mixmix App Icon..."

# Create output directory on Desktop
OUTPUT_DIR="$HOME/Desktop/mixmix_icon"
mkdir -p "$OUTPUT_DIR"

# Use Swift to generate the icon
swift GenerateAppIcon.swift

echo ""
echo "✅ Done! Your icons are in: $OUTPUT_DIR"
echo ""
echo "To use these icons in Xcode:"
echo "1. Open your Xcode project"
echo "2. Select the project in the navigator"
echo "3. Go to the 'Assets' folder or create 'Assets.xcassets' if needed"
echo "4. Right-click in Assets and choose 'App Icons & Launch Images' > 'New macOS App Icon'"
echo "5. Drag the generated PNG files to match their sizes"
echo ""
echo "Alternatively, you can also:"
echo "- Use the 512x512@2x (1024x1024) image as a standalone .icns file"
echo "- Convert PNGs to .icns using: iconutil or third-party tools"
