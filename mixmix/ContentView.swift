import SwiftUI
import AppKit
import CoreAudio

// MARK: - Main View
struct ContentView: View {
    @EnvironmentObject var audioManager: AudioDeviceManager 
    
    let accentColor = Color(red: 0.0, green: 0.8, blue: 0.6) // Teal/Cyan
    
    // Anti-bounce state for Master Mute
    @State private var localSystemMuted: Bool = false
    @State private var lastSystemMuteTime: Date = .distantPast

    var body: some View {
        ZStack {
            // Translucent background
            LinearGradient(
                colors: [
                    Color(red: 0.05, green: 0.05, blue: 0.1).opacity(0.85),
                    Color(red: 0.1, green: 0.1, blue: 0.15).opacity(0.9)
                ],
                startPoint: .topLeading,
                endPoint: .bottomTrailing
            )
            .ignoresSafeArea()
            
            VStack(spacing: 0) {
                // Header
                HStack(spacing: 6) {
                    Image(systemName: "waveform")
                        .font(.system(size: 12, weight: .bold))
                        .foregroundStyle(
                            LinearGradient(
                                colors: [accentColor, accentColor.opacity(0.6)],
                                startPoint: .topLeading,
                                endPoint: .bottomTrailing
                            )
                        )
                    
                    Text("MIXMIX")
                        .font(.system(size: 13, weight: .black, design: .rounded))
                        .foregroundStyle(
                            LinearGradient(
                                colors: [.white, Color.white.opacity(0.8)],
                                startPoint: .leading,
                                endPoint: .trailing
                            )
                        )
                        .tracking(1.0)
                    
                    Spacer().frame(width: 4)
                    
                    // Master System Mute Button
                    let defaultOut = audioManager.outputDevices.first(where: { $0.id == audioManager.defaultOutputDeviceID })
                    let hardwareSystemMuted = (defaultOut?.isMuted == true) || ((defaultOut?.volume ?? 0.0) <= 0.001)
                    let isSystemMuted = Date().timeIntervalSince(lastSystemMuteTime) < 0.5 ? localSystemMuted : hardwareSystemMuted
                    
                    Button(action: {
                        guard let out = defaultOut else { return }
                        let newState = !isSystemMuted
                        
                        localSystemMuted = newState
                        lastSystemMuteTime = Date()
                        
                        if let idx = audioManager.outputDevices.firstIndex(where: { $0.id == out.id }) {
                            audioManager.outputDevices[idx].isMuted = newState
                            if !out.canSetMute && out.canSetVolume {
                                audioManager.outputDevices[idx].volume = newState ? 0.0 : 0.3
                            }
                        }
                        
                        Task {
                            if out.canSetMute { await audioManager.setIsMuted(for: out, to: newState) }
                            if !out.canSetMute && out.canSetVolume { await audioManager.setVolume(for: out, to: newState ? 0.0 : 0.3) }
                        }
                    }) {
                        Image(systemName: isSystemMuted ? "speaker.slash.fill" : "speaker.wave.3.fill")
                            .font(.system(size: 8, weight: .bold))
                            .foregroundColor(isSystemMuted ? .red : accentColor)
                            .frame(width: 18, height: 18)
                            .background(Color.white.opacity(0.1))
                            .clipShape(Circle())
                            .frame(width: 32, height: 32)
                            .contentShape(Rectangle()) 
                    }
                    .buttonStyle(.plain)
                    .help(isSystemMuted ? "Unmute System" : "Mute System")
                    .disabled(defaultOut == nil)
                    .animation(.easeInOut(duration: 0.15), value: isSystemMuted)
                    
                    Spacer()
                    
                    // Quit Button
                    Button(action: {
                        NSApplication.shared.terminate(nil)
                    }) {
                        Image(systemName: "xmark.circle.fill")
                            .font(.system(size: 12))
                            .foregroundColor(.white.opacity(0.4))
                            .frame(width: 28, height: 28)
                            .contentShape(Rectangle())
                    }
                    .buttonStyle(.plain)
                    .help("Quit")
                }
                .padding(.horizontal, 12)
                .padding(.top, 6)
                .padding(.bottom, 0)
                
                // Content Columns
                HStack(alignment: .top, spacing: 16) {
                    
                    if !audioManager.outputDevices.isEmpty {
                        DeviceSection(
                            title: "OUTPUT",
                            devices: audioManager.outputDevices,
                            accentColor: accentColor,
                            defaultDeviceID: audioManager.defaultOutputDeviceID,
                            isInput: false,
                            onSetDefault: { audioManager.setDefaultOutputDevice($0) }
                        )
                        .frame(maxWidth: .infinity)
                    }
                    
                    if !audioManager.outputDevices.isEmpty && !audioManager.inputDevices.isEmpty {
                        Rectangle()
                            .fill(Color.white.opacity(0.1))
                            .frame(width: 1)
                    }
                    
                    if !audioManager.inputDevices.isEmpty {
                        DeviceSection(
                            title: "INPUT",
                            devices: audioManager.inputDevices,
                            accentColor: Color(red: 1.0, green: 0.3, blue: 0.5),
                            defaultDeviceID: audioManager.defaultInputDeviceID,
                            isInput: true,
                            onSetDefault: { audioManager.setDefaultInputDevice($0) }
                        )
                        .frame(maxWidth: .infinity)
                    }
                    
                    if audioManager.outputDevices.isEmpty && audioManager.inputDevices.isEmpty {
                        VStack(spacing: 8) {
                            Image(systemName: "headphones")
                                .font(.system(size: 32))
                                .foregroundColor(.white.opacity(0.2))
                            
                            Text("No devices found")
                                .font(.system(size: 12, weight: .medium))
                                .foregroundColor(.white.opacity(0.4))
                        }
                        .frame(maxWidth: .infinity)
                        .padding(.vertical, 40)
                    }
                }
                .padding(.horizontal, 12)
                .padding(.bottom, 12)
                .padding(.top, 6)
            }
        }
        .frame(width: 580)
        .fixedSize(horizontal: false, vertical: true)
        .background(.ultraThinMaterial)
    }
}

// MARK: - Device Section
struct DeviceSection: View {
    let title: String
    let devices: [AudioDevice]
    let accentColor: Color
    let defaultDeviceID: AudioDeviceID
    let isInput: Bool
    let onSetDefault: (AudioDeviceID) -> Void
    
    var body: some View {
        VStack(alignment: .leading, spacing: 8) {
            HStack(spacing: 6) {
                Text(title)
                    .font(.system(size: 9, weight: .black, design: .rounded))
                    .foregroundColor(.white.opacity(0.5))
                    .tracking(1.2)
                
                Rectangle()
                    .fill(accentColor.opacity(0.3))
                    .frame(height: 1)
            }
            .padding(.bottom, 0)
            
            VStack(spacing: 6) {
                ForEach(devices) { device in
                    ModernDeviceRow(
                        device: device,
                        accentColor: accentColor,
                        isDefault: device.id == defaultDeviceID,
                        isInput: isInput,
                        onSetDefault: { onSetDefault(device.id) }
                    )
                }
            }
        }
    }
}

// MARK: - Modern Device Row
struct ModernDeviceRow: View {
    let device: AudioDevice
    let accentColor: Color
    let isDefault: Bool
    let isInput: Bool
    let onSetDefault: () -> Void
    
    @EnvironmentObject var audioManager: AudioDeviceManager
    @State private var isHovered = false
    
    @State private var isDragging = false
    @State private var sliderValue: Double = 0.0
    @State private var lastDragTime: Date = .distantPast
    @State private var updateTask: Task<Void, Never>?
    
    @State private var localIsMuted: Bool = false
    @State private var lastMuteTime: Date = .distantPast

    private var liveDevice: AudioDevice {
        let devices = isInput ? audioManager.inputDevices : audioManager.outputDevices
        return devices.first(where: { $0.id == device.id }) ?? device
    }

    private var displayVolume: Double {
        if isDragging { return sliderValue }
        if abs(liveDevice.volume - sliderValue) > 0.01 && Date().timeIntervalSince(lastDragTime) > 0.1 {
            return liveDevice.volume
        }
        return Date().timeIntervalSince(lastDragTime) < 0.3 ? sliderValue : liveDevice.volume
    }
    
    private var effectivelyMuted: Bool {
        let hardwareMuted = liveDevice.isMuted
        let isMuted = Date().timeIntervalSince(lastMuteTime) < 0.5 ? localIsMuted : hardwareMuted
        return isMuted || displayVolume <= 0.001
    }

    var body: some View {
        VStack(spacing: 6) {
            HStack(spacing: 10) {
                // Device Icon Toggle
                Button(action: toggleMute) {
                    ZStack {
                        if !effectivelyMuted {
                            Circle()
                                .fill(accentColor.opacity(0.2))
                                .frame(width: 28, height: 28)
                                .blur(radius: 6)
                        }
                        
                        Circle()
                            .fill(effectivelyMuted ? Color.red.opacity(0.15) : accentColor.opacity(0.15))
                            .frame(width: 28, height: 28)
                        
                        Image(systemName: liveDevice.iconName)
                            .font(.system(size: 12, weight: .semibold))
                            .foregroundColor(effectivelyMuted ? .red.opacity(0.8) : accentColor)
                    }
                    .contentShape(Circle())
                }
                .buttonStyle(.plain)
                .help(effectivelyMuted ? "Unmute" : "Mute")
                .disabled(!liveDevice.canSetMute && !liveDevice.canSetVolume)
                .opacity((!liveDevice.canSetMute && !liveDevice.canSetVolume) ? 0.4 : 1.0)
                
                // Device Name
                Button(action: onSetDefault) {
                    HStack(spacing: 4) {
                        Image(systemName: isDefault ? "star.fill" : "star")
                            .font(.system(size: 9))
                            .foregroundColor(isDefault ? .yellow : .white.opacity(0.3))
                            .frame(width: 14, height: 14)
                        
                        Text(liveDevice.name)
                            .font(.system(size: 11, weight: .semibold))
                            .foregroundColor(effectivelyMuted ? .white.opacity(0.4) : .white)
                            .lineLimit(1)
                    }
                    .contentShape(Rectangle())
                }
                .buttonStyle(.plain)
                .help(isDefault ? "Current Default Device" : "Set as Default")
                
                Spacer()
                
                // Volume Percentage
                Text("\(Int(displayVolume * 100))%")
                    .font(.system(size: 10, weight: .bold, design: .monospaced))
                    .foregroundColor(accentColor.opacity(effectivelyMuted ? 0.3 : 0.8))
                    .frame(minWidth: 35, alignment: .trailing)
            }
            .animation(.easeInOut(duration: 0.15), value: effectivelyMuted)
            
            // Custom Slider 
            GeometryReader { geometry in
                ZStack(alignment: .leading) {
                    Rectangle()
                        .fill(Color.white.opacity(0.001))
                        .frame(height: 24)
                        .offset(y: -7)
                    
                    RoundedRectangle(cornerRadius: 2)
                        .fill(Color.white.opacity(0.05))
                        .frame(height: 4)
                    
                    RoundedRectangle(cornerRadius: 2)
                        .fill(
                            LinearGradient(
                                colors: effectivelyMuted ? 
                                    [Color.white.opacity(0.1), Color.white.opacity(0.05)] :
                                    [accentColor, accentColor.opacity(0.6)],
                                startPoint: .leading,
                                endPoint: .trailing
                            )
                        )
                        .frame(width: geometry.size.width * CGFloat(displayVolume), height: 4)
                    
                    Circle()
                        .fill(effectivelyMuted ? Color.white.opacity(0.3) : accentColor)
                        .frame(width: 12, height: 12)
                        .shadow(color: effectivelyMuted ? .clear : accentColor.opacity(0.5), radius: 6)
                        .offset(x: max(0, min(geometry.size.width - 12, geometry.size.width * CGFloat(displayVolume) - 6)))
                        .offset(y: -4)
                }
                .drawingGroup()
                .contentShape(Rectangle())
                .highPriorityGesture(
                    DragGesture(minimumDistance: 0)
                        .onChanged { value in
                            guard liveDevice.canSetVolume else { return }
                            isDragging = true
                            lastDragTime = Date()
                            
                            let newValue = Double(max(0, min(1, value.location.x / geometry.size.width)))
                            sliderValue = newValue
                            commitVolumeUpdate(newValue: newValue, isDragging: true)
                        }
                        .onEnded { value in
                            guard liveDevice.canSetVolume else { return }
                            isDragging = false
                            lastDragTime = Date()
                            
                            let finalValue = Double(max(0, min(1, value.location.x / geometry.size.width)))
                            sliderValue = finalValue
                            commitVolumeUpdate(newValue: finalValue, isDragging: false)
                        }
                )
            }
            .frame(height: 10)
            .disabled(!liveDevice.canSetVolume)
            .opacity(!liveDevice.canSetVolume ? 0.4 : 1.0)
        }
        .padding(8)
        .background(
            RoundedRectangle(cornerRadius: 8)
                .fill(isDefault ? accentColor.opacity(0.1) : Color.white.opacity(isHovered ? 0.05 : 0.02))
                .overlay(
                    RoundedRectangle(cornerRadius: 8)
                        .stroke(
                            isDefault ? accentColor.opacity(0.5) : (effectivelyMuted ? Color.clear : accentColor.opacity(isHovered ? 0.3 : 0.1)),
                            lineWidth: isDefault ? 1.5 : 1
                        )
                )
        )
        .onHover { isHovered = $0 }
        .onAppear { sliderValue = liveDevice.volume }
        .onChange(of: liveDevice.volume) { _, newValue in
            if !isDragging && Date().timeIntervalSince(lastDragTime) > 0.1 {
                sliderValue = newValue
            }
        }
        .id(device.id)
    }
    
    // MARK: - Action Helpers
    
    private func updateOptimisticUI(volume: Double? = nil, isMuted: Bool? = nil) {
        if isInput {
            guard let idx = audioManager.inputDevices.firstIndex(where: { $0.id == liveDevice.id }) else { return }
            if let volume { audioManager.inputDevices[idx].volume = volume }
            if let isMuted { audioManager.inputDevices[idx].isMuted = isMuted }
        } else {
            guard let idx = audioManager.outputDevices.firstIndex(where: { $0.id == liveDevice.id }) else { return }
            if let volume { audioManager.outputDevices[idx].volume = volume }
            if let isMuted { audioManager.outputDevices[idx].isMuted = isMuted }
        }
    }
    
    private func toggleMute() {
        let newState = !effectivelyMuted
        let needsFallback = !liveDevice.canSetMute && liveDevice.canSetVolume
        let fallbackVol = newState ? 0.0 : 0.3
        
        localIsMuted = newState
        lastMuteTime = Date()
        
        updateOptimisticUI(volume: needsFallback ? fallbackVol : nil, isMuted: newState)
        
        if needsFallback {
            sliderValue = fallbackVol
            lastDragTime = Date()
        }
        
        let targetDevice = liveDevice
        Task {
            if targetDevice.canSetMute { await audioManager.setIsMuted(for: targetDevice, to: newState) }
            if needsFallback { await audioManager.setVolume(for: targetDevice, to: fallbackVol) }
        }
    }
    
    private func commitVolumeUpdate(newValue: Double, isDragging: Bool) {
        let shouldUnmute = liveDevice.isMuted && newValue > 0.001
        
        if shouldUnmute {
            localIsMuted = false
            lastMuteTime = Date()
        }
        
        updateOptimisticUI(volume: newValue, isMuted: shouldUnmute ? false : nil)
        
        updateTask?.cancel()
        
        let targetDevice = liveDevice
        updateTask = Task {
            if isDragging {
                if #available(macOS 13.0, *) {
                    try? await Task.sleep(for: .milliseconds(20))
                } else {
                    try? await Task.sleep(nanoseconds: 20_000_000)
                }
            }
            
            guard !Task.isCancelled else { return }
            
            if shouldUnmute { await audioManager.setIsMuted(for: targetDevice, to: false) }
            await audioManager.setVolume(for: targetDevice, to: newValue)
        }
    }
}

#Preview {
    ContentView()
        .environmentObject(AudioDeviceManager())
}

