#!/bin/bash

# MixMix Release Script
# This script helps you create a release build

set -e  # Exit on error

echo "🎚️  MixMix Release Builder"
echo "=========================="
echo ""

# Check if we're in the right directory
if [ ! -d "*.xcodeproj" ]; then
    echo "❌ Error: No Xcode project found in current directory"
    echo "Please run this script from your project root"
    exit 1
fi

# Get version number
read -p "Enter version number (e.g., 1.0.0): " VERSION

if [ -z "$VERSION" ]; then
    echo "❌ Error: Version number required"
    exit 1
fi

echo ""
echo "📦 Building MixMix v$VERSION..."
echo ""

# Create releases directory
mkdir -p releases

# Clean build
echo "🧹 Cleaning build folder..."
xcodebuild clean -scheme mixmix -configuration Release > /dev/null 2>&1

# Build release version
echo "🔨 Building release version..."
xcodebuild build -scheme mixmix -configuration Release > /dev/null 2>&1

# Find the built app
APP_PATH=$(find ~/Library/Developer/Xcode/DerivedData -name "mixmix.app" -path "*/Build/Products/Release/*" | head -n 1)

if [ -z "$APP_PATH" ]; then
    echo "❌ Error: Could not find built app"
    echo "Please build the app in Xcode first"
    exit 1
fi

echo "✅ Found app at: $APP_PATH"

# Create ZIP
echo "📦 Creating release ZIP..."
cd "$(dirname "$APP_PATH")"
ZIP_NAME="mixmix-v$VERSION.zip"
zip -r -q "$ZIP_NAME" mixmix.app

# Move to releases folder
mv "$ZIP_NAME" "$OLDPWD/releases/"

cd "$OLDPWD"

echo ""
echo "✅ Release created successfully!"
echo ""
echo "📁 Location: releases/$ZIP_NAME"
echo "📊 Size: $(du -h "releases/$ZIP_NAME" | cut -f1)"
echo ""
echo "Next steps:"
echo "1. Test the release: unzip releases/$ZIP_NAME and test the app"
echo "2. Create release notes (copy from CHANGELOG.md)"
echo "3. Go to GitHub → Releases → Create new release"
echo "4. Tag: v$VERSION"
echo "5. Title: MixMix v$VERSION"
echo "6. Upload: releases/$ZIP_NAME"
echo "7. Add release notes and publish!"
echo ""
echo "🎉 Done!"
