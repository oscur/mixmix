import SwiftUI

struct AudioDeviceView: View {
    @EnvironmentObject var audioDeviceManager: AudioDeviceManager

    var body: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("Input Devices")
                .font(.headline)
            
            if audioDeviceManager.inputDevices.isEmpty {
                Text("No input devices found.")
                    .font(.subheadline)
                    .foregroundColor(.gray)
            } else {
                ForEach(audioDeviceManager.inputDevices) { device in
                    AudioDeviceRow(device: device, manager: audioDeviceManager)
                }
            }
            
            Divider()
            
            Text("Output Devices")
                .font(.headline)
            
            if audioDeviceManager.outputDevices.isEmpty {
                Text("No output devices found.")
                    .font(.subheadline)
                    .foregroundColor(.gray)
            } else {
                ForEach(audioDeviceManager.outputDevices) { device in
                    AudioDeviceRow(device: device, manager: audioDeviceManager)
                }
            }
            
            Spacer()
            
            Button("Quit") {
                NSApplication.shared.terminate(nil)
            }
            .frame(maxWidth: .infinity)
            .padding(.top, 10)
        }
        .padding()
        .frame(maxWidth: .infinity, maxHeight: .infinity)
    }
}

struct AudioDeviceRow: View {
    @State var device: AudioDevice // Use @State for local mutable copy if you modify it directly
    @ObservedObject var manager: AudioDeviceManager // Access the manager to call setters

    var body: some View {
        HStack {
            Image(systemName: device.iconName)
                .frame(width: 20)
            Text(device.name)
            Spacer()
            
            Slider(value: Binding(
                get: { self.device.volume },
                set: { newValue in
                    self.device.volume = newValue
                    manager.setVolume(for: device, to: newValue)
                }
            ), in: 0...1)
            .frame(width: 100)
            
            Toggle(isOn: Binding(
                get: { self.device.isMuted },
                set: { newValue in
                    self.device.isMuted = newValue
                    manager.setIsMuted(for: device, to: newValue)
                }
            )) {
                Image(systemName: device.isMuted ? "speaker.slash.fill" : "speaker.wave.2.fill")
                    .frame(width: 20)
            }
            .toggleStyle(.switch) // Use a switch style for the toggle
        }
        // When the AudioDeviceManager updates, this row will get a new `device` value
        // via the ForEach loop and redraw with the latest data.
        // It's crucial that `AudioDevice` is Equatable for ForEach to work efficiently.
    }
}

// You might want to remove the main window from your App entry point
// if you only want a menu bar app.
// You'll also need a main App struct similar to this:
/*
@main
struct YourAppName: App {
    // We'll manage the AudioDeviceManager here to ensure its lifecycle
    @StateObject private var audioDeviceManager = AudioDeviceManager()
    
    // Create an instance of the StatusBarController
    @NSApplicationDelegateAdaptor(AppDelegate.self) var appDelegate
    
    var body: some Scene {
        Settings { // Use Settings scene for macOS app settings
            EmptyView() // Your settings UI, if any
        }
    }
}
*/
// You will need a custom AppDelegate to hold the StatusBarController.
// You might also need to add NSAppTransportSecurity to Info.plist if you fetch data over HTTP.
// And Privacy - Microphone Usage Description if you access microphones.
