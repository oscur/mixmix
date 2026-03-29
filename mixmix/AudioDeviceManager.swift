import Foundation
import CoreAudio
import Combine
import SwiftUI // Required for @Published

// Define the virtual main volume property selector (not available in all SDK versions)
private let kAudioHardwareServiceDeviceProperty_VirtualMainVolume = AudioObjectPropertySelector(0x766d7663) // 'vmvc'

// Represents an audio input or output device on the system.
struct AudioDevice: Identifiable {
    let id: AudioDeviceID // Core Audio's unique ID for the device
    let uid: String       // Core Audio's unique identifier string
    let name: String
    let isInput: Bool
    let isOutput: Bool
    var volume: Double
    var isMuted: Bool
    let iconName: String  // SF Symbols icon name
    let canSetVolume: Bool // Whether volume control is supported
    let canSetMute: Bool   // Whether mute control is supported
}

// Custom Equatable that properly handles floating point comparison
extension AudioDevice: Equatable {
    static func == (lhs: AudioDevice, rhs: AudioDevice) -> Bool {
        // Use a small epsilon for volume comparison to handle floating point precision
        let volumeEqual = abs(lhs.volume - rhs.volume) < 0.001
        return lhs.id == rhs.id &&
               volumeEqual &&
               lhs.isMuted == rhs.isMuted
    }
}

class AudioDeviceManager: NSObject, ObservableObject {
    @Published var inputDevices: [AudioDevice] = []
    @Published var outputDevices: [AudioDevice] = []
    @Published var defaultOutputDeviceID: AudioDeviceID = 0
    @Published var defaultInputDeviceID: AudioDeviceID = 0
    
    // Store registered property listeners to remove them later
    private var propertyListeners: [(AudioObjectID, AudioObjectPropertyAddress, AudioObjectPropertyListenerProc?, UnsafeMutableRawPointer?)] = []
    
    // Polling timer for devices that don't support property notifications
    private var pollingTimer: Timer?
    
    override init() {
        super.init()
        // Core Audio objects must be initialized on the main thread for consistent behavior
        DispatchQueue.main.async {
            self.updateDefaultDevices()
            self.setupSystemListeners()
            self.enumerateAudioDevices()
            self.startPolling()
        }
    }
    
    deinit {
        pollingTimer?.invalidate()
        removeListeners()
    }
    
    // MARK: - Core Audio Device Enumeration
    
    private func enumerateAudioDevices() {
        var devices: [AudioDevice] = []
        var deviceIDs: [AudioDeviceID] = []
        
        // Get list of all audio devices
        var dataSize = UInt32(0)
        var address = AudioObjectPropertyAddress(
            mSelector: kAudioHardwarePropertyDevices,
            mScope: kAudioObjectPropertyScopeGlobal,
            mElement: kAudioObjectPropertyElementMain
        )
        
        var osStatus = AudioObjectGetPropertyDataSize(AudioObjectID(kAudioObjectSystemObject), &address, 0, nil, &dataSize)
        guard osStatus == noErr else { return }
        
        let numDevices = Int(dataSize) / MemoryLayout<AudioDeviceID>.size
        deviceIDs = [AudioDeviceID](repeating: 0, count: numDevices)
        
        osStatus = AudioObjectGetPropertyData(AudioObjectID(kAudioObjectSystemObject), &address, 0, nil, &dataSize, &deviceIDs)
        guard osStatus == noErr else { return }
        
        // Remove listeners for devices that are no longer present
        removeDevicePropertyListeners(for: self.inputDevices.map { $0.id } + self.outputDevices.map { $0.id }, currentDeviceIDs: Set(deviceIDs))
        
        for deviceID in deviceIDs {
            if isDeviceAlive(deviceID: deviceID), let device = createAudioDevice(id: deviceID) {
                devices.append(device)
                addDevicePropertyListeners(for: deviceID)
            }
        }
        
        // Update published arrays on the main thread
        DispatchQueue.main.async {
            self.inputDevices = devices.filter { $0.isInput }.sorted { $0.name < $1.name }
            self.outputDevices = devices.filter { $0.isOutput }.sorted { $0.name < $1.name }
            self.updateDefaultDevices()
        }
    }
    
    private func isDeviceAlive(deviceID: AudioDeviceID) -> Bool {
        var address = AudioObjectPropertyAddress(
            mSelector: kAudioDevicePropertyDeviceIsAlive,
            mScope: kAudioObjectPropertyScopeGlobal,
            mElement: kAudioObjectPropertyElementMain
        )
        var isAlive: UInt32 = 0
        var dataSize = UInt32(MemoryLayout<UInt32>.size)
        let osStatus = AudioObjectGetPropertyData(deviceID, &address, 0, nil, &dataSize, &isAlive)
        return osStatus == noErr && isAlive == 1
    }
    
    private func createAudioDevice(id deviceID: AudioDeviceID) -> AudioDevice? {
        var name = "Unknown Device"
        var uid = ""
        var isInput = false
        var isOutput = false
        var volume: Double = 0.0
        var isMuted = false
        var canSetVolume = false
        var canSetMute = false
        
        // Get device name
        var nameAddress = AudioObjectPropertyAddress(
            mSelector: kAudioDevicePropertyDeviceNameCFString,
            mScope: kAudioObjectPropertyScopeGlobal,
            mElement: kAudioObjectPropertyElementMain
        )
        var nameSize = UInt32(MemoryLayout<CFString>.size)
        var cfName: Unmanaged<CFString>?
        if AudioObjectGetPropertyData(deviceID, &nameAddress, 0, nil, &nameSize, &cfName) == noErr,
           let actualName = cfName?.takeUnretainedValue() as String? {
            name = actualName
        }
        
        // Get device UID
        var uidAddress = AudioObjectPropertyAddress(
            mSelector: kAudioDevicePropertyDeviceUID,
            mScope: kAudioObjectPropertyScopeGlobal,
            mElement: kAudioObjectPropertyElementMain
        )
        var uidSize = UInt32(MemoryLayout<CFString>.size)
        var cfUid: Unmanaged<CFString>?
        if AudioObjectGetPropertyData(deviceID, &uidAddress, 0, nil, &uidSize, &cfUid) == noErr,
           let actualUid = cfUid?.takeUnretainedValue() as String? {
            uid = actualUid
        }
        
        // Check if it's an input device
        var inputStreamsAddress = AudioObjectPropertyAddress(
            mSelector: kAudioDevicePropertyStreams,
            mScope: kAudioObjectPropertyScopeInput,
            mElement: kAudioObjectPropertyElementMain
        )
        var inputStreamSize = UInt32(0)
        if AudioObjectGetPropertyDataSize(deviceID, &inputStreamsAddress, 0, nil, &inputStreamSize) == noErr && inputStreamSize > 0 {
            isInput = true
        }
        
        // Check if it's an output device
        var outputStreamsAddress = AudioObjectPropertyAddress(
            mSelector: kAudioDevicePropertyStreams,
            mScope: kAudioObjectPropertyScopeOutput,
            mElement: kAudioObjectPropertyElementMain
        )
        var outputStreamSize = UInt32(0)
        if AudioObjectGetPropertyDataSize(deviceID, &outputStreamsAddress, 0, nil, &outputStreamSize) == noErr && outputStreamSize > 0 {
            isOutput = true
        }
        
        guard isInput || isOutput else { return nil }
        
        // Determine the scope
        let scope = isInput ? kAudioObjectPropertyScopeInput : kAudioObjectPropertyScopeOutput
        
        // Check if this is a Bluetooth or system-controlled device
        let isBluetoothOrSystemDevice = name.lowercased().contains("airpods") ||
                                        name.lowercased().contains("bluetooth") ||
                                        uid.contains("BluetoothAudio")
        
        // Try multiple volume elements for broader compatibility
        let volumeElements: [AudioObjectPropertyElement] = [
            kAudioObjectPropertyElementMain,
            0  // Global/wildcard element
        ]
        
        for element in volumeElements {
            var volumeAddress = AudioObjectPropertyAddress(
                mSelector: kAudioDevicePropertyVolumeScalar,
                mScope: scope,
                mElement: element
            )
            
            // Check if volume property exists
            var dataSize: UInt32 = 0
            if AudioObjectGetPropertyDataSize(deviceID, &volumeAddress, 0, nil, &dataSize) == noErr {
                // Check if it's settable
                var canSetVolumeFlag = DarwinBoolean(false)
                if AudioObjectIsPropertySettable(deviceID, &volumeAddress, &canSetVolumeFlag) == noErr && canSetVolumeFlag.boolValue {
                    canSetVolume = true
                    volume = getVolume(for: deviceID, scope: scope, element: element)
                    break
                }
            }
        }
        
        // For Bluetooth/system devices, assume volume control is available even if Core Audio says otherwise
        // The volume will be controlled through the default device which macOS handles
        if isBluetoothOrSystemDevice && !canSetVolume {
            canSetVolume = true
            volume = getSystemVolume(for: deviceID)
        }
        
        // Check mute control support
        var muteAddress = AudioObjectPropertyAddress(
            mSelector: kAudioDevicePropertyMute,
            mScope: scope,
            mElement: kAudioObjectPropertyElementMain
        )
        var canSetMuteFlag = DarwinBoolean(false)
        if AudioObjectIsPropertySettable(deviceID, &muteAddress, &canSetMuteFlag) == noErr && canSetMuteFlag.boolValue {
            canSetMute = true
            isMuted = getMute(for: deviceID, scope: scope)
        }
        
        return AudioDevice(
            id: deviceID,
            uid: uid,
            name: name,
            isInput: isInput,
            isOutput: isOutput,
            volume: volume,
            isMuted: isMuted,
            iconName: isInput ? "mic.fill" : "speaker.wave.2.fill",
            canSetVolume: canSetVolume,
            canSetMute: canSetMute
        )
    }
    
    // MARK: - Core Audio Property Getters
    
    func getVolume(for deviceID: AudioDeviceID, scope: AudioObjectPropertyScope, element: AudioObjectPropertyElement = kAudioObjectPropertyElementMain) -> Double {
        var volumeAddress = AudioObjectPropertyAddress(
            mSelector: kAudioDevicePropertyVolumeScalar,
            mScope: scope,
            mElement: element
        )
        
        var volume: Float = 0.0
        var dataSize = UInt32(MemoryLayout<Float>.size)
        guard AudioObjectGetPropertyData(deviceID, &volumeAddress, 0, nil, &dataSize, &volume) == noErr else {
            return 0.0
        }
        
        return Double(volume)
    }
    
    // Get system-level volume (for Bluetooth devices and others that don't expose direct volume control)
    private func getSystemVolume(for deviceID: AudioDeviceID) -> Double {
        // If this is the default output device, get the system master volume
        if deviceID == getDefaultOutputDevice() {
            var address = AudioObjectPropertyAddress(
                mSelector: kAudioHardwareServiceDeviceProperty_VirtualMainVolume,
                mScope: kAudioObjectPropertyScopeOutput,
                mElement: kAudioObjectPropertyElementMain
            )
            
            var volume: Float32 = 0.0
            var dataSize = UInt32(MemoryLayout<Float32>.size)
            
            if AudioObjectGetPropertyData(deviceID, &address, 0, nil, &dataSize, &volume) == noErr {
                return Double(volume)
            }
        }
        
        return 0.5 // Default to 50% if we can't read it
    }
    
    func getMute(for deviceID: AudioDeviceID, scope: AudioObjectPropertyScope) -> Bool {
        var muteAddress = AudioObjectPropertyAddress(
            mSelector: kAudioDevicePropertyMute,
            mScope: scope,
            mElement: kAudioObjectPropertyElementMain
        )
        
        var canSetMute = DarwinBoolean(false)
        guard AudioObjectIsPropertySettable(deviceID, &muteAddress, &canSetMute) == noErr,
              canSetMute.boolValue else { return false }
        
        var isMuted: UInt32 = 0
        var dataSize = UInt32(MemoryLayout<UInt32>.size)
        guard AudioObjectGetPropertyData(deviceID, &muteAddress, 0, nil, &dataSize, &isMuted) == noErr else { return false }
        
        return isMuted == 1
    }
    
    // MARK: - Core Audio Property Setters
    
    func setVolume(for device: AudioDevice, to newVolume: Double) {
        guard device.canSetVolume else { return }
        
        let scope = device.isInput ? kAudioObjectPropertyScopeInput : kAudioObjectPropertyScopeOutput
        
        // Try standard volume control first
        let volumeElements: [AudioObjectPropertyElement] = [
            kAudioObjectPropertyElementMain,
            0
        ]
        
        var volumeSet = false
        for element in volumeElements {
            var volumeAddress = AudioObjectPropertyAddress(
                mSelector: kAudioDevicePropertyVolumeScalar,
                mScope: scope,
                mElement: element
            )
            
            var canSetVolume = DarwinBoolean(false)
            if AudioObjectIsPropertySettable(device.id, &volumeAddress, &canSetVolume) == noErr,
               canSetVolume.boolValue {
                var volume = Float(newVolume)
                if AudioObjectSetPropertyData(device.id, &volumeAddress, 0, nil, UInt32(MemoryLayout<Float>.size), &volume) == noErr {
                    volumeSet = true
                    break
                }
            }
        }
        
        // If standard method failed, try virtual main volume (for Bluetooth devices)
        if !volumeSet && device.id == getDefaultOutputDevice() {
            var address = AudioObjectPropertyAddress(
                mSelector: kAudioHardwareServiceDeviceProperty_VirtualMainVolume,
                mScope: kAudioObjectPropertyScopeOutput,
                mElement: kAudioObjectPropertyElementMain
            )
            
            var volume = Float32(newVolume)
            _ = AudioObjectSetPropertyData(device.id, &address, 0, nil, UInt32(MemoryLayout<Float32>.size), &volume)
        }
    }
    
    func setIsMuted(for device: AudioDevice, to isMuted: Bool) {
        guard device.canSetMute else { return }
        
        let scope = device.isInput ? kAudioObjectPropertyScopeInput : kAudioObjectPropertyScopeOutput
        var muteAddress = AudioObjectPropertyAddress(
            mSelector: kAudioDevicePropertyMute,
            mScope: scope,
            mElement: kAudioObjectPropertyElementMain
        )
        
        var canSetMute = DarwinBoolean(false)
        guard AudioObjectIsPropertySettable(device.id, &muteAddress, &canSetMute) == noErr,
              canSetMute.boolValue else { return }
        
        var muteState: UInt32 = isMuted ? 1 : 0
        _ = AudioObjectSetPropertyData(device.id, &muteAddress, 0, nil, UInt32(MemoryLayout<UInt32>.size), &muteState)
    }
    
    // MARK: - Default Device Management
    
    func getDefaultOutputDevice() -> AudioDeviceID {
        var deviceID: AudioDeviceID = 0
        var dataSize = UInt32(MemoryLayout<AudioDeviceID>.size)
        var address = AudioObjectPropertyAddress(
            mSelector: kAudioHardwarePropertyDefaultOutputDevice,
            mScope: kAudioObjectPropertyScopeGlobal,
            mElement: kAudioObjectPropertyElementMain
        )
        AudioObjectGetPropertyData(AudioObjectID(kAudioObjectSystemObject), &address, 0, nil, &dataSize, &deviceID)
        return deviceID
    }
    
    func getDefaultInputDevice() -> AudioDeviceID {
        var deviceID: AudioDeviceID = 0
        var dataSize = UInt32(MemoryLayout<AudioDeviceID>.size)
        var address = AudioObjectPropertyAddress(
            mSelector: kAudioHardwarePropertyDefaultInputDevice,
            mScope: kAudioObjectPropertyScopeGlobal,
            mElement: kAudioObjectPropertyElementMain
        )
        AudioObjectGetPropertyData(AudioObjectID(kAudioObjectSystemObject), &address, 0, nil, &dataSize, &deviceID)
        return deviceID
    }
    
    func setDefaultOutputDevice(_ deviceID: AudioDeviceID) {
        var address = AudioObjectPropertyAddress(
            mSelector: kAudioHardwarePropertyDefaultOutputDevice,
            mScope: kAudioObjectPropertyScopeGlobal,
            mElement: kAudioObjectPropertyElementMain
        )
        var id = deviceID
        guard AudioObjectSetPropertyData(AudioObjectID(kAudioObjectSystemObject), &address, 0, nil, UInt32(MemoryLayout<AudioDeviceID>.size), &id) == noErr else { return }
        
        DispatchQueue.main.async {
            self.defaultOutputDeviceID = deviceID
        }
    }
    
    func setDefaultInputDevice(_ deviceID: AudioDeviceID) {
        var address = AudioObjectPropertyAddress(
            mSelector: kAudioHardwarePropertyDefaultInputDevice,
            mScope: kAudioObjectPropertyScopeGlobal,
            mElement: kAudioObjectPropertyElementMain
        )
        var id = deviceID
        guard AudioObjectSetPropertyData(AudioObjectID(kAudioObjectSystemObject), &address, 0, nil, UInt32(MemoryLayout<AudioDeviceID>.size), &id) == noErr else { return }
        
        DispatchQueue.main.async {
            self.defaultInputDeviceID = deviceID
        }
    }
    
    private func updateDefaultDevices() {
        DispatchQueue.main.async {
            self.defaultOutputDeviceID = self.getDefaultOutputDevice()
            self.defaultInputDeviceID = self.getDefaultInputDevice()
        }
    }
    
    // MARK: - Core Audio Property Listeners
    
    private func setupSystemListeners() {
        let selfPointer = Unmanaged.passUnretained(self).toOpaque()
        
        // Listen for device list changes (add/remove devices)
        var devicesAddress = AudioObjectPropertyAddress(
            mSelector: kAudioHardwarePropertyDevices,
            mScope: kAudioObjectPropertyScopeGlobal,
            mElement: kAudioObjectPropertyElementMain // Fixed: Renamed from Master
        )
        
        if AudioObjectAddPropertyListener(AudioObjectID(kAudioObjectSystemObject), &devicesAddress, deviceListChangedCallback, selfPointer) == noErr {
            propertyListeners.append((AudioObjectID(kAudioObjectSystemObject), devicesAddress, deviceListChangedCallback, selfPointer))
        }
        
        // Listen for default output device changes
        var defaultOutputAddress = AudioObjectPropertyAddress(
            mSelector: kAudioHardwarePropertyDefaultOutputDevice,
            mScope: kAudioObjectPropertyScopeGlobal,
            mElement: kAudioObjectPropertyElementMain
        )
        
        if AudioObjectAddPropertyListener(AudioObjectID(kAudioObjectSystemObject), &defaultOutputAddress, defaultDeviceChangedCallback, selfPointer) == noErr {
            propertyListeners.append((AudioObjectID(kAudioObjectSystemObject), defaultOutputAddress, defaultDeviceChangedCallback, selfPointer))
        }
        
        // Listen for default input device changes
        var defaultInputAddress = AudioObjectPropertyAddress(
            mSelector: kAudioHardwarePropertyDefaultInputDevice,
            mScope: kAudioObjectPropertyScopeGlobal,
            mElement: kAudioObjectPropertyElementMain
        )
        
        if AudioObjectAddPropertyListener(AudioObjectID(kAudioObjectSystemObject), &defaultInputAddress, defaultDeviceChangedCallback, selfPointer) == noErr {
            propertyListeners.append((AudioObjectID(kAudioObjectSystemObject), defaultInputAddress, defaultDeviceChangedCallback, selfPointer))
        }
    }
    
    private func addDevicePropertyListeners(for deviceID: AudioDeviceID) {
        let selfPointer = Unmanaged.passUnretained(self).toOpaque()
        let relevantScopes: [AudioObjectPropertyScope] = [kAudioObjectPropertyScopeInput, kAudioObjectPropertyScopeOutput]
        let elements: [AudioObjectPropertyElement] = [kAudioObjectPropertyElementMain]
        
        for scope in relevantScopes {
            for element in elements {
                // Volume listener
                var volumeAddress = AudioObjectPropertyAddress(
                    mSelector: kAudioDevicePropertyVolumeScalar,
                    mScope: scope,
                    mElement: element
                )
                
                var dataSize: UInt32 = 0
                if AudioObjectGetPropertyDataSize(deviceID, &volumeAddress, 0, nil, &dataSize) == noErr {
                    let isRegistered = propertyListeners.contains { (objID, addr, _, _) in
                        objID == deviceID && addr.mSelector == volumeAddress.mSelector && 
                        addr.mScope == volumeAddress.mScope && addr.mElement == volumeAddress.mElement
                    }
                    if !isRegistered,
                       AudioObjectAddPropertyListener(deviceID, &volumeAddress, devicePropertyChangedCallback, selfPointer) == noErr {
                        propertyListeners.append((deviceID, volumeAddress, devicePropertyChangedCallback, selfPointer))
                    }
                }
                
                // Mute listener
                var muteAddress = AudioObjectPropertyAddress(
                    mSelector: kAudioDevicePropertyMute,
                    mScope: scope,
                    mElement: element
                )
                
                if AudioObjectGetPropertyDataSize(deviceID, &muteAddress, 0, nil, &dataSize) == noErr {
                    let isRegistered = propertyListeners.contains { (objID, addr, _, _) in
                        objID == deviceID && addr.mSelector == muteAddress.mSelector && 
                        addr.mScope == muteAddress.mScope && addr.mElement == muteAddress.mElement
                    }
                    if !isRegistered,
                       AudioObjectAddPropertyListener(deviceID, &muteAddress, devicePropertyChangedCallback, selfPointer) == noErr {
                        propertyListeners.append((deviceID, muteAddress, devicePropertyChangedCallback, selfPointer))
                    }
                }
            }
        }
    }
    
    private func removeListeners() {
        for (objectID, var address, callback, clientData) in propertyListeners {
            if let cb = callback {
                AudioObjectRemovePropertyListener(objectID, &address, cb, clientData)
            }
        }
        propertyListeners.removeAll()
    }
    
    private func removeDevicePropertyListeners(for oldDeviceIDs: [AudioDeviceID], currentDeviceIDs: Set<AudioDeviceID>) {
        var listenersToRemove: [(AudioObjectID, AudioObjectPropertyAddress, AudioObjectPropertyListenerProc?, UnsafeMutableRawPointer?)] = []
        var newPropertyListeners: [(AudioObjectID, AudioObjectPropertyAddress, AudioObjectPropertyListenerProc?, UnsafeMutableRawPointer?)] = []

        for listener in propertyListeners {
            let (objectID, _, callback, clientData) = listener
            // Check if the listener is for a device and if that device is still current
            if objectID != AudioObjectID(kAudioObjectSystemObject) && !currentDeviceIDs.contains(objectID) {
                listenersToRemove.append(listener)
            } else {
                newPropertyListeners.append(listener)
            }
        }
        
        for (objectID, var address, callback, clientData) in listenersToRemove {
            if let cb = callback {
                AudioObjectRemovePropertyListener(objectID, &address, cb, clientData)
            }
        }
        propertyListeners = newPropertyListeners
    }

    // MARK: - Polling for Volume Changes
    
    private func startPolling() {
        // Poll every 100ms for volume changes (catches keyboard buttons and system UI)
        pollingTimer = Timer.scheduledTimer(withTimeInterval: 0.1, repeats: true) { [weak self] _ in
            self?.pollDeviceStates()
        }
    }
    
    private func pollDeviceStates() {
        // Check output devices
        for (index, device) in outputDevices.enumerated() {
            let currentVolume: Double
            
            // For Bluetooth/system devices, try virtual main volume first
            if device.name.lowercased().contains("airpods") ||
               device.name.lowercased().contains("bluetooth") ||
               device.uid.contains("BluetoothAudio") {
                currentVolume = getSystemVolume(for: device.id)
            } else {
                currentVolume = getVolume(for: device.id, scope: kAudioObjectPropertyScopeOutput)
            }
            
            let currentMute = getMute(for: device.id, scope: kAudioObjectPropertyScopeOutput)
            
            if abs(currentVolume - device.volume) > 0.001 || currentMute != device.isMuted {
                var updatedDevice = device
                updatedDevice.volume = currentVolume
                updatedDevice.isMuted = currentMute
                
                DispatchQueue.main.async { [weak self] in
                    guard let self = self, index < self.outputDevices.count else { return }
                    self.outputDevices[index] = updatedDevice
                }
            }
        }
        
        // Check input devices
        for (index, device) in inputDevices.enumerated() {
            let currentVolume = getVolume(for: device.id, scope: kAudioObjectPropertyScopeInput)
            let currentMute = getMute(for: device.id, scope: kAudioObjectPropertyScopeInput)
            
            if abs(currentVolume - device.volume) > 0.001 || currentMute != device.isMuted {
                var updatedDevice = device
                updatedDevice.volume = currentVolume
                updatedDevice.isMuted = currentMute
                
                DispatchQueue.main.async { [weak self] in
                    guard let self = self, index < self.inputDevices.count else { return }
                    self.inputDevices[index] = updatedDevice
                }
            }
        }
    }

    // MARK: - Callbacks
    
    private let deviceListChangedCallback: AudioObjectPropertyListenerProc = { (
        objectID: AudioObjectID,
        inNumberAddresses: UInt32,
        inAddresses: UnsafePointer<AudioObjectPropertyAddress>,
        inClientData: UnsafeMutableRawPointer?
    ) -> OSStatus in
        guard let manager = inClientData.map({ Unmanaged<AudioDeviceManager>.fromOpaque($0).takeUnretainedValue() }) else {
            return kAudioHardwareBadObjectError
        }
        
        DispatchQueue.main.async {
            manager.enumerateAudioDevices()
        }
        return noErr
    }
    
    private let defaultDeviceChangedCallback: AudioObjectPropertyListenerProc = { (
        objectID: AudioObjectID,
        inNumberAddresses: UInt32,
        inAddresses: UnsafePointer<AudioObjectPropertyAddress>,
        inClientData: UnsafeMutableRawPointer?
    ) -> OSStatus in
        guard let manager = inClientData.map({ Unmanaged<AudioDeviceManager>.fromOpaque($0).takeUnretainedValue() }) else {
            return kAudioHardwareBadObjectError
        }
        
        DispatchQueue.main.async {
            manager.updateDefaultDevices()
        }
        return noErr
    }
    
    private let devicePropertyChangedCallback: AudioObjectPropertyListenerProc = { (
        objectID: AudioObjectID,
        inNumberAddresses: UInt32,
        inAddresses: UnsafePointer<AudioObjectPropertyAddress>,
        inClientData: UnsafeMutableRawPointer?
    ) -> OSStatus in
        guard let manager = inClientData.map({ Unmanaged<AudioDeviceManager>.fromOpaque($0).takeUnretainedValue() }) else {
            return kAudioHardwareBadObjectError
        }
        
        DispatchQueue.main.async {
            let selector = inAddresses.pointee.mSelector
            let scope = inAddresses.pointee.mScope
            
            // Check input devices
            if var device = manager.inputDevices.first(where: { $0.id == objectID }),
               let index = manager.inputDevices.firstIndex(where: { $0.id == objectID }) {
                switch selector {
                case kAudioDevicePropertyVolumeScalar:
                    device.volume = manager.getVolume(for: objectID, scope: scope)
                    manager.inputDevices[index] = device
                case kAudioDevicePropertyMute:
                    device.isMuted = manager.getMute(for: objectID, scope: scope)
                    manager.inputDevices[index] = device
                default:
                    break
                }
            }
            // Check output devices
            else if var device = manager.outputDevices.first(where: { $0.id == objectID }),
                    let index = manager.outputDevices.firstIndex(where: { $0.id == objectID }) {
                switch selector {
                case kAudioDevicePropertyVolumeScalar:
                    device.volume = manager.getVolume(for: objectID, scope: scope)
                    manager.outputDevices[index] = device
                case kAudioDevicePropertyMute:
                    device.isMuted = manager.getMute(for: objectID, scope: scope)
                    manager.outputDevices[index] = device
                default:
                    break
                }
            }
        }
        return noErr
    }
}

