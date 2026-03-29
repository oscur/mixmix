import SwiftUI
import AppKit // Import AppKit for NSApplication

@main
struct mixmixApp: App {
    @NSApplicationDelegateAdaptor(AppDelegate.self) var appDelegate

    var body: some Scene {
        Settings {
            SettingsView()
        }
    }
}

// Helper view for Settings
struct SettingsView: View {
    var body: some View {
        VStack(spacing: 20) {
            Text("mixmix App Settings")
                .font(.title2)
            
            Text("Menu bar audio mixer")
                .foregroundColor(.secondary)
            
            Spacer()
            
            Button("Quit mixmix") {
                NSApplication.shared.terminate(nil)
            }
        }
        .frame(width: 300, height: 200)
        .padding()
    }
}

// Custom AppDelegate to hold and manage the StatusBarController
class AppDelegate: NSObject, NSApplicationDelegate {
    var statusBarController: StatusBarController?
    var audioDeviceManager: AudioDeviceManager?
    
    func applicationDidFinishLaunching(_ notification: Notification) {
        print("🚀 Application did finish launching")
        
        // Set to .accessory to hide from dock - only show in menu bar
        NSApplication.shared.setActivationPolicy(.accessory)
        print("✅ Set activation policy to ACCESSORY (hidden from dock)")
        
        // Create the audio device manager immediately
        print("🎵 Creating audio device manager...")
        audioDeviceManager = AudioDeviceManager()
        
        guard let manager = audioDeviceManager else {
            print("❌ ERROR: Failed to create AudioDeviceManager")
            return
        }
        print("✅ AudioDeviceManager created")
        
        // Create status bar controller immediately  
        print("🎧 Creating status bar controller...")
        statusBarController = StatusBarController(audioDeviceManager: manager)
        
        if statusBarController != nil {
            print("✅ Status bar controller created - icon should appear now!")
        } else {
            print("❌ ERROR: Status bar controller is nil!")
        }
    }
    
    func applicationWillTerminate(_ notification: Notification) {
        print("👋 Application will terminate")
        statusBarController = nil
        audioDeviceManager = nil
    }
    
    func applicationShouldTerminateAfterLastWindowClosed(_ sender: NSApplication) -> Bool {
        // Don't quit when the settings window is closed - we're a menu bar app
        return false
    }
}

