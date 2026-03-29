#include "MixMixDriver.h"
#include <CoreFoundation/CoreFoundation.h>

// MARK: - Device Object Property Handling (objectID = kMixMixObjectID_Device)

Boolean MixMixDevice_HasProperty(AudioObjectID objectID, pid_t clientPID,
                                  const AudioObjectPropertyAddress* address) {
    switch (address->mSelector) {
        case kAudioObjectPropertyBaseClass:
        case kAudioObjectPropertyClass:
        case kAudioObjectPropertyOwner:
        case kAudioObjectPropertyName:
        case kAudioObjectPropertyManufacturer:
        case kAudioObjectPropertyOwnedObjects:
        case kAudioDevicePropertyDeviceUID:
        case kAudioDevicePropertyModelUID:
        case kAudioDevicePropertyTransportType:
        case kAudioDevicePropertyRelatedDevices:
        case kAudioDevicePropertyClockDomain:
        case kAudioDevicePropertyDeviceIsAlive:
        case kAudioDevicePropertyDeviceIsRunning:
        case kAudioDevicePropertyDeviceCanBeDefaultDevice:
        case kAudioDevicePropertyDeviceCanBeDefaultSystemDevice:
        case kAudioDevicePropertyLatency:
        case kAudioDevicePropertyStreams:
        case kAudioObjectPropertyControlList:
        case kAudioDevicePropertySafetyOffset:
        case kAudioDevicePropertyNominalSampleRate:
        case kAudioDevicePropertyAvailableNominalSampleRates:
        case kAudioDevicePropertyIsHidden:
        case kAudioDevicePropertyPreferredChannelsForStereo:
        case kAudioDevicePropertyZeroTimeStampPeriod:
            return true;
        default:
            return false;
    }
}

OSStatus MixMixDevice_IsPropertySettable(AudioObjectID objectID, pid_t clientPID,
                                          const AudioObjectPropertyAddress* address,
                                          Boolean* outSettable) {
    switch (address->mSelector) {
        case kAudioDevicePropertyNominalSampleRate:
            *outSettable = true;
            return kAudioHardwareNoError;

        case kAudioObjectPropertyBaseClass:
        case kAudioObjectPropertyClass:
        case kAudioObjectPropertyOwner:
        case kAudioObjectPropertyName:
        case kAudioObjectPropertyManufacturer:
        case kAudioObjectPropertyOwnedObjects:
        case kAudioDevicePropertyDeviceUID:
        case kAudioDevicePropertyModelUID:
        case kAudioDevicePropertyTransportType:
        case kAudioDevicePropertyRelatedDevices:
        case kAudioDevicePropertyClockDomain:
        case kAudioDevicePropertyDeviceIsAlive:
        case kAudioDevicePropertyDeviceIsRunning:
        case kAudioDevicePropertyDeviceCanBeDefaultDevice:
        case kAudioDevicePropertyDeviceCanBeDefaultSystemDevice:
        case kAudioDevicePropertyLatency:
        case kAudioDevicePropertyStreams:
        case kAudioObjectPropertyControlList:
        case kAudioDevicePropertySafetyOffset:
        case kAudioDevicePropertyAvailableNominalSampleRates:
        case kAudioDevicePropertyIsHidden:
        case kAudioDevicePropertyPreferredChannelsForStereo:
        case kAudioDevicePropertyZeroTimeStampPeriod:
            *outSettable = false;
            return kAudioHardwareNoError;

        default:
            return kAudioHardwareUnknownPropertyError;
    }
}

OSStatus MixMixDevice_GetPropertyDataSize(AudioObjectID objectID, pid_t clientPID,
                                           const AudioObjectPropertyAddress* address,
                                           UInt32 qualifierSize, const void* qualifier,
                                           UInt32* outSize) {
    switch (address->mSelector) {
        case kAudioObjectPropertyBaseClass:
        case kAudioObjectPropertyClass:
            *outSize = sizeof(AudioClassID);
            return kAudioHardwareNoError;

        case kAudioObjectPropertyOwner:
            *outSize = sizeof(AudioObjectID);
            return kAudioHardwareNoError;

        case kAudioObjectPropertyName:
        case kAudioObjectPropertyManufacturer:
        case kAudioDevicePropertyDeviceUID:
        case kAudioDevicePropertyModelUID:
            *outSize = sizeof(CFStringRef);
            return kAudioHardwareNoError;

        case kAudioObjectPropertyOwnedObjects:
            // stream + volume control + mute control = 3 objects
            *outSize = 3 * sizeof(AudioObjectID);
            return kAudioHardwareNoError;

        case kAudioDevicePropertyTransportType:
        case kAudioDevicePropertyClockDomain:
        case kAudioDevicePropertyDeviceIsAlive:
        case kAudioDevicePropertyDeviceIsRunning:
        case kAudioDevicePropertyDeviceCanBeDefaultDevice:
        case kAudioDevicePropertyDeviceCanBeDefaultSystemDevice:
        case kAudioDevicePropertyLatency:
        case kAudioDevicePropertySafetyOffset:
        case kAudioDevicePropertyIsHidden:
        case kAudioDevicePropertyZeroTimeStampPeriod:
            *outSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        case kAudioDevicePropertyStreams:
            *outSize = sizeof(AudioObjectID); // one output stream
            return kAudioHardwareNoError;

        case kAudioObjectPropertyControlList:
            *outSize = 2 * sizeof(AudioObjectID); // volume + mute
            return kAudioHardwareNoError;

        case kAudioDevicePropertyNominalSampleRate:
            *outSize = sizeof(Float64);
            return kAudioHardwareNoError;

        case kAudioDevicePropertyAvailableNominalSampleRates:
            *outSize = 2 * sizeof(AudioValueRange); // 44100 and 48000
            return kAudioHardwareNoError;

        case kAudioDevicePropertyRelatedDevices:
            *outSize = sizeof(AudioObjectID);
            return kAudioHardwareNoError;

        case kAudioDevicePropertyPreferredChannelsForStereo:
            *outSize = 2 * sizeof(UInt32);
            return kAudioHardwareNoError;

        default:
            *outSize = 0;
            return kAudioHardwareUnknownPropertyError;
    }
}

OSStatus MixMixDevice_GetPropertyData(AudioObjectID objectID, pid_t clientPID,
                                       const AudioObjectPropertyAddress* address,
                                       UInt32 qualifierSize, const void* qualifier,
                                       UInt32 inDataSize, UInt32* outDataSize, void* outData) {
    switch (address->mSelector) {
        case kAudioObjectPropertyBaseClass:
            if (inDataSize < sizeof(AudioClassID)) return kAudioHardwareBadPropertySizeError;
            *((AudioClassID*)outData) = kAudioObjectClassID;
            *outDataSize = sizeof(AudioClassID);
            return kAudioHardwareNoError;

        case kAudioObjectPropertyClass:
            if (inDataSize < sizeof(AudioClassID)) return kAudioHardwareBadPropertySizeError;
            *((AudioClassID*)outData) = kAudioDeviceClassID;
            *outDataSize = sizeof(AudioClassID);
            return kAudioHardwareNoError;

        case kAudioObjectPropertyOwner:
            if (inDataSize < sizeof(AudioObjectID)) return kAudioHardwareBadPropertySizeError;
            *((AudioObjectID*)outData) = kAudioObjectPlugInObject;
            *outDataSize = sizeof(AudioObjectID);
            return kAudioHardwareNoError;

        case kAudioObjectPropertyName:
            if (inDataSize < sizeof(CFStringRef)) return kAudioHardwareBadPropertySizeError;
            *((CFStringRef*)outData) = kMixMixDeviceName;
            CFRetain(kMixMixDeviceName);
            *outDataSize = sizeof(CFStringRef);
            return kAudioHardwareNoError;

        case kAudioObjectPropertyManufacturer:
            if (inDataSize < sizeof(CFStringRef)) return kAudioHardwareBadPropertySizeError;
            *((CFStringRef*)outData) = kMixMixDeviceManufacturer;
            CFRetain(kMixMixDeviceManufacturer);
            *outDataSize = sizeof(CFStringRef);
            return kAudioHardwareNoError;

        case kAudioDevicePropertyDeviceUID:
            if (inDataSize < sizeof(CFStringRef)) return kAudioHardwareBadPropertySizeError;
            *((CFStringRef*)outData) = kMixMixDeviceUID;
            CFRetain(kMixMixDeviceUID);
            *outDataSize = sizeof(CFStringRef);
            return kAudioHardwareNoError;

        case kAudioDevicePropertyModelUID:
            if (inDataSize < sizeof(CFStringRef)) return kAudioHardwareBadPropertySizeError;
            *((CFStringRef*)outData) = kMixMixDeviceModelUID;
            CFRetain(kMixMixDeviceModelUID);
            *outDataSize = sizeof(CFStringRef);
            return kAudioHardwareNoError;

        case kAudioDevicePropertyTransportType:
            if (inDataSize < sizeof(UInt32)) return kAudioHardwareBadPropertySizeError;
            *((UInt32*)outData) = kAudioDeviceTransportTypeVirtual;
            *outDataSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        case kAudioDevicePropertyRelatedDevices:
            if (inDataSize < sizeof(AudioObjectID)) return kAudioHardwareBadPropertySizeError;
            *((AudioObjectID*)outData) = kMixMixObjectID_Device;
            *outDataSize = sizeof(AudioObjectID);
            return kAudioHardwareNoError;

        case kAudioDevicePropertyClockDomain:
            if (inDataSize < sizeof(UInt32)) return kAudioHardwareBadPropertySizeError;
            *((UInt32*)outData) = 0;
            *outDataSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        case kAudioDevicePropertyDeviceIsAlive:
            if (inDataSize < sizeof(UInt32)) return kAudioHardwareBadPropertySizeError;
            *((UInt32*)outData) = 1;
            *outDataSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        case kAudioDevicePropertyDeviceIsRunning:
            if (inDataSize < sizeof(UInt32)) return kAudioHardwareBadPropertySizeError;
            *((UInt32*)outData) = gMixMixDriver->mIOIsRunning ? 1 : 0;
            *outDataSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        case kAudioDevicePropertyDeviceCanBeDefaultDevice:
            if (inDataSize < sizeof(UInt32)) return kAudioHardwareBadPropertySizeError;
            *((UInt32*)outData) = (address->mScope == kAudioObjectPropertyScopeOutput) ? 1 : 0;
            *outDataSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        case kAudioDevicePropertyDeviceCanBeDefaultSystemDevice:
            if (inDataSize < sizeof(UInt32)) return kAudioHardwareBadPropertySizeError;
            *((UInt32*)outData) = (address->mScope == kAudioObjectPropertyScopeOutput) ? 1 : 0;
            *outDataSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        case kAudioDevicePropertyLatency:
            if (inDataSize < sizeof(UInt32)) return kAudioHardwareBadPropertySizeError;
            *((UInt32*)outData) = 0; // virtual device has no hardware latency
            *outDataSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        case kAudioDevicePropertySafetyOffset:
            if (inDataSize < sizeof(UInt32)) return kAudioHardwareBadPropertySizeError;
            *((UInt32*)outData) = 0;
            *outDataSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        case kAudioDevicePropertyStreams:
            if (address->mScope == kAudioObjectPropertyScopeOutput ||
                address->mScope == kAudioObjectPropertyScopeGlobal) {
                if (inDataSize < sizeof(AudioObjectID)) return kAudioHardwareBadPropertySizeError;
                *((AudioObjectID*)outData) = kMixMixObjectID_OutputStream;
                *outDataSize = sizeof(AudioObjectID);
            } else {
                // No input streams
                *outDataSize = 0;
            }
            return kAudioHardwareNoError;

        case kAudioObjectPropertyOwnedObjects: {
            UInt32 needed = 3 * sizeof(AudioObjectID);
            if (inDataSize < needed) return kAudioHardwareBadPropertySizeError;
            AudioObjectID* ids = (AudioObjectID*)outData;
            ids[0] = kMixMixObjectID_OutputStream;
            ids[1] = kMixMixObjectID_VolumeControl;
            ids[2] = kMixMixObjectID_MuteControl;
            *outDataSize = needed;
            return kAudioHardwareNoError;
        }

        case kAudioObjectPropertyControlList: {
            UInt32 needed = 2 * sizeof(AudioObjectID);
            if (inDataSize < needed) return kAudioHardwareBadPropertySizeError;
            AudioObjectID* ids = (AudioObjectID*)outData;
            ids[0] = kMixMixObjectID_VolumeControl;
            ids[1] = kMixMixObjectID_MuteControl;
            *outDataSize = needed;
            return kAudioHardwareNoError;
        }

        case kAudioDevicePropertyNominalSampleRate:
            if (inDataSize < sizeof(Float64)) return kAudioHardwareBadPropertySizeError;
            pthread_mutex_lock(&gMixMixDriver->mMutex);
            *((Float64*)outData) = gMixMixDriver->mSampleRate;
            pthread_mutex_unlock(&gMixMixDriver->mMutex);
            *outDataSize = sizeof(Float64);
            return kAudioHardwareNoError;

        case kAudioDevicePropertyAvailableNominalSampleRates: {
            UInt32 needed = 2 * sizeof(AudioValueRange);
            if (inDataSize < needed) return kAudioHardwareBadPropertySizeError;
            AudioValueRange* ranges = (AudioValueRange*)outData;
            ranges[0].mMinimum = 44100.0;
            ranges[0].mMaximum = 44100.0;
            ranges[1].mMinimum = 48000.0;
            ranges[1].mMaximum = 48000.0;
            *outDataSize = needed;
            return kAudioHardwareNoError;
        }

        case kAudioDevicePropertyIsHidden:
            if (inDataSize < sizeof(UInt32)) return kAudioHardwareBadPropertySizeError;
            *((UInt32*)outData) = 0; // visible
            *outDataSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        case kAudioDevicePropertyPreferredChannelsForStereo: {
            if (inDataSize < 2 * sizeof(UInt32)) return kAudioHardwareBadPropertySizeError;
            UInt32* channels = (UInt32*)outData;
            channels[0] = 1;
            channels[1] = 2;
            *outDataSize = 2 * sizeof(UInt32);
            return kAudioHardwareNoError;
        }

        case kAudioDevicePropertyZeroTimeStampPeriod:
            if (inDataSize < sizeof(UInt32)) return kAudioHardwareBadPropertySizeError;
            *((UInt32*)outData) = kMixMixZeroTimestampPeriod;
            *outDataSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        default:
            *outDataSize = 0;
            return kAudioHardwareUnknownPropertyError;
    }
}

OSStatus MixMixDevice_SetPropertyData(AudioObjectID objectID, pid_t clientPID,
                                       const AudioObjectPropertyAddress* address,
                                       UInt32 qualifierSize, const void* qualifier,
                                       UInt32 dataSize, const void* data) {
    switch (address->mSelector) {
        case kAudioDevicePropertyNominalSampleRate: {
            if (dataSize < sizeof(Float64)) return kAudioHardwareBadPropertySizeError;
            Float64 newRate = *((const Float64*)data);

            // Only allow supported rates
            if (newRate != 44100.0 && newRate != 48000.0) {
                return kAudioDeviceUnsupportedFormatError;
            }

            pthread_mutex_lock(&gMixMixDriver->mMutex);
            gMixMixDriver->mSampleRate = newRate;
            pthread_mutex_unlock(&gMixMixDriver->mMutex);

            // Notify host that sample rate changed
            AudioObjectPropertyAddress changedAddress = {
                kAudioDevicePropertyNominalSampleRate,
                kAudioObjectPropertyScopeGlobal,
                kAudioObjectPropertyElementMain
            };
            gMixMixDriver->mHost->PropertiesChanged(gMixMixDriver->mHost,
                kMixMixObjectID_Device, 1, &changedAddress);

            MixMixLog("Device: sample rate changed to %f", newRate);
            return kAudioHardwareNoError;
        }

        default:
            return kAudioHardwareUnknownPropertyError;
    }
}
