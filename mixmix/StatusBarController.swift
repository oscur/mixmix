import SwiftUI
import AppKit

class StatusBarController: NSObject {
    private var statusBarItem: NSStatusItem
    private var popover: NSPopover
    private var audioDeviceManager: AudioDeviceManager

    init(audioDeviceManager: AudioDeviceManager) {
        print("🎧 StatusBarController init started")
        self.audioDeviceManager = audioDeviceManager
        self.statusBarItem = NSStatusBar.system.statusItem(withLength: NSStatusItem.variableLength)
        self.popover = NSPopover()
        
        super.init()
        
        print("📍 Status bar item created: \(statusBarItem)")
        
        setupStatusBarButton()
        setupPopover()
        
        print("✅ StatusBarController initialized successfully")
    }
    
    private func setupStatusBarButton() {
        print("🔧 Setting up status bar button...")
        guard let button = statusBarItem.button else {
            print("❌ ERROR: Failed to get status bar button")
            return
        }
        
        print("✅ Got status bar button")
        
        // Create headphones icon
        let config = NSImage.SymbolConfiguration(pointSize: 16, weight: .medium)
        let image = NSImage(systemSymbolName: "headphones", accessibilityDescription: "mixmix Audio Mixer")
        let largeImage = image?.withSymbolConfiguration(config)
        
        button.image = largeImage
        
        // Set up click action - DO NOT set menu if you want the action to work
        button.action = #selector(togglePopover(_:))
        button.target = self
        
        print("✅ Button configured with click action")
        print("🔍 Click the headphones icon to open mixer!")
    }
    
    private func setupPopover() {
        print("🎨 Setting up popover...")
        popover.contentSize = NSSize(width: 320, height: 200) // Will auto-resize based on content
        popover.behavior = .transient
        popover.animates = false // Disable animation
        
        // Don't create content view here - will create on demand
        print("✅ Popover configured (content will load on click)")
    }
    
    @objc func togglePopover(_ sender: AnyObject?) {
        print("🖱️ Button clicked!")
        
        if popover.isShown {
            print("📤 Hiding popover")
            hidePopover(sender)
        } else {
            print("📥 Showing popover - creating content...")
            
            // Use the full-featured ContentView with master mute button
            let contentView = ContentView()
                .environmentObject(audioDeviceManager)
            
            popover.contentViewController = NSHostingController(rootView: contentView)
            print("✅ Content view created")
            
            showPopover(sender)
        }
    }
    
    func showPopover(_ sender: AnyObject?) {
        print("🎯 showPopover called")
        guard let button = statusBarItem.button else {
            print("❌ ERROR: No button available to show popover")
            return
        }
        
        print("✅ Button found, showing popover...")
        popover.show(relativeTo: button.bounds, of: button, preferredEdge: .minY)
        NSApplication.shared.activate(ignoringOtherApps: true)
        print("✅ Popover should be visible now!")
    }
    
    func hidePopover(_ sender: AnyObject?) {
        popover.performClose(sender)
    }
    
    deinit {
        print("⚠️ StatusBarController is being deallocated!")
        NSStatusBar.system.removeStatusItem(statusBarItem)
    }
}
