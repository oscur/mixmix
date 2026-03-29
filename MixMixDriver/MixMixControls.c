#include "MixMixDriver.h"
#include <CoreFoundation/CoreFoundation.h>
#include <math.h>

// MARK: - dB / Scalar Conversion

static Float32 ScalarToDecibels(Float32 scalar) {
    if (scalar <= 0.0f) return -96.0f;
    Float32 dB = 20.0f * log10f(scalar);
    if (dB < -96.0f) dB = -96.0f;
    return dB;
}

static Float32 DecibelsToScalar(Float32 dB) {
    if (dB <= -96.0f) return 0.0f;
    return powf(10.0f, dB / 20.0f);
}

// MARK: - Controls Property Handling (objectIDs 4 = Volume, 5 = Mute)

Boolean MixMixControls_HasProperty(AudioObjectID objectID, pid_t clientPID,
                                    const AudioObjectPropertyAddress* address) {
    switch (address->mSelector) {
        case kAudioObjectPropertyBaseClass:
        case kAudioObjectPropertyClass:
        case kAudioObjectPropertyOwner:
        case kAudioObjectPropertyOwnedObjects:
        case kAudioControlPropertyScope:
        case kAudioControlPropertyElement:
            return true;

        // Volume-specific
        case kAudioLevelControlPropertyScalarValue:
        case kAudioLevelControlPropertyDecibelValue:
        case kAudioLevelControlPropertyDecibelRange:
        case kAudioLevelControlPropertyConvertScalarToDecibels:
        case kAudioLevelControlPropertyConvertDecibelsToScalar:
            return (objectID == kMixMixObjectID_VolumeControl);

        // Mute-specific
        case kAudioBooleanControlPropertyValue:
            return (objectID == kMixMixObjectID_MuteControl);

        default:
            return false;
    }
}

OSStatus MixMixControls_IsPropertySettable(AudioObjectID objectID, pid_t clientPID,
                                            const AudioObjectPropertyAddress* address,
                                            Boolean* outSettable) {
    switch (address->mSelector) {
        case kAudioObjectPropertyBaseClass:
        case kAudioObjectPropertyClass:
        case kAudioObjectPropertyOwner:
        case kAudioObjectPropertyOwnedObjects:
        case kAudioControlPropertyScope:
        case kAudioControlPropertyElement:
        case kAudioLevelControlPropertyDecibelRange:
        case kAudioLevelControlPropertyConvertScalarToDecibels:
        case kAudioLevelControlPropertyConvertDecibelsToScalar:
            *outSettable = false;
            return kAudioHardwareNoError;

        case kAudioLevelControlPropertyScalarValue:
        case kAudioLevelControlPropertyDecibelValue:
            *outSettable = (objectID == kMixMixObjectID_VolumeControl);
            return kAudioHardwareNoError;

        case kAudioBooleanControlPropertyValue:
            *outSettable = (objectID == kMixMixObjectID_MuteControl);
            return kAudioHardwareNoError;

        default:
            return kAudioHardwareUnknownPropertyError;
    }
}

OSStatus MixMixControls_GetPropertyDataSize(AudioObjectID objectID, pid_t clientPID,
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

        case kAudioObjectPropertyOwnedObjects:
            *outSize = 0; // controls own nothing
            return kAudioHardwareNoError;

        case kAudioControlPropertyScope:
        case kAudioControlPropertyElement:
            *outSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        case kAudioLevelControlPropertyScalarValue:
        case kAudioLevelControlPropertyDecibelValue:
        case kAudioLevelControlPropertyConvertScalarToDecibels:
        case kAudioLevelControlPropertyConvertDecibelsToScalar:
            *outSize = sizeof(Float32);
            return kAudioHardwareNoError;

        case kAudioLevelControlPropertyDecibelRange:
            *outSize = sizeof(AudioValueRange);
            return kAudioHardwareNoError;

        case kAudioBooleanControlPropertyValue:
            *outSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        default:
            *outSize = 0;
            return kAudioHardwareUnknownPropertyError;
    }
}

OSStatus MixMixControls_GetPropertyData(AudioObjectID objectID, pid_t clientPID,
                                         const AudioObjectPropertyAddress* address,
                                         UInt32 qualifierSize, const void* qualifier,
                                         UInt32 inDataSize, UInt32* outDataSize, void* outData) {
    switch (address->mSelector) {
        case kAudioObjectPropertyBaseClass:
            if (inDataSize < sizeof(AudioClassID)) return kAudioHardwareBadPropertySizeError;
            if (objectID == kMixMixObjectID_VolumeControl) {
                *((AudioClassID*)outData) = kAudioLevelControlClassID;
            } else {
                *((AudioClassID*)outData) = kAudioBooleanControlClassID;
            }
            *outDataSize = sizeof(AudioClassID);
            return kAudioHardwareNoError;

        case kAudioObjectPropertyClass:
            if (inDataSize < sizeof(AudioClassID)) return kAudioHardwareBadPropertySizeError;
            if (objectID == kMixMixObjectID_VolumeControl) {
                *((AudioClassID*)outData) = kAudioVolumeControlClassID;
            } else {
                *((AudioClassID*)outData) = kAudioMuteControlClassID;
            }
            *outDataSize = sizeof(AudioClassID);
            return kAudioHardwareNoError;

        case kAudioObjectPropertyOwner:
            if (inDataSize < sizeof(AudioObjectID)) return kAudioHardwareBadPropertySizeError;
            *((AudioObjectID*)outData) = kMixMixObjectID_Device;
            *outDataSize = sizeof(AudioObjectID);
            return kAudioHardwareNoError;

        case kAudioObjectPropertyOwnedObjects:
            *outDataSize = 0;
            return kAudioHardwareNoError;

        case kAudioControlPropertyScope:
            if (inDataSize < sizeof(UInt32)) return kAudioHardwareBadPropertySizeError;
            *((UInt32*)outData) = kAudioObjectPropertyScopeOutput;
            *outDataSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        case kAudioControlPropertyElement:
            if (inDataSize < sizeof(UInt32)) return kAudioHardwareBadPropertySizeError;
            *((UInt32*)outData) = kAudioObjectPropertyElementMain;
            *outDataSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        // Volume control properties
        case kAudioLevelControlPropertyScalarValue:
            if (objectID != kMixMixObjectID_VolumeControl) return kAudioHardwareUnknownPropertyError;
            if (inDataSize < sizeof(Float32)) return kAudioHardwareBadPropertySizeError;
            pthread_mutex_lock(&gMixMixDriver->mMutex);
            *((Float32*)outData) = gMixMixDriver->mVolumeScalar;
            pthread_mutex_unlock(&gMixMixDriver->mMutex);
            *outDataSize = sizeof(Float32);
            return kAudioHardwareNoError;

        case kAudioLevelControlPropertyDecibelValue:
            if (objectID != kMixMixObjectID_VolumeControl) return kAudioHardwareUnknownPropertyError;
            if (inDataSize < sizeof(Float32)) return kAudioHardwareBadPropertySizeError;
            pthread_mutex_lock(&gMixMixDriver->mMutex);
            *((Float32*)outData) = gMixMixDriver->mVolume_dB;
            pthread_mutex_unlock(&gMixMixDriver->mMutex);
            *outDataSize = sizeof(Float32);
            return kAudioHardwareNoError;

        case kAudioLevelControlPropertyDecibelRange: {
            if (inDataSize < sizeof(AudioValueRange)) return kAudioHardwareBadPropertySizeError;
            AudioValueRange* range = (AudioValueRange*)outData;
            range->mMinimum = -96.0;
            range->mMaximum = 0.0;
            *outDataSize = sizeof(AudioValueRange);
            return kAudioHardwareNoError;
        }

        case kAudioLevelControlPropertyConvertScalarToDecibels: {
            if (objectID != kMixMixObjectID_VolumeControl) return kAudioHardwareUnknownPropertyError;
            if (inDataSize < sizeof(Float32)) return kAudioHardwareBadPropertySizeError;
            // Input: scalar value in outData, output: dB value in outData (in-place)
            Float32 scalar = *((Float32*)outData);
            *((Float32*)outData) = ScalarToDecibels(scalar);
            *outDataSize = sizeof(Float32);
            return kAudioHardwareNoError;
        }

        case kAudioLevelControlPropertyConvertDecibelsToScalar: {
            if (objectID != kMixMixObjectID_VolumeControl) return kAudioHardwareUnknownPropertyError;
            if (inDataSize < sizeof(Float32)) return kAudioHardwareBadPropertySizeError;
            Float32 dB = *((Float32*)outData);
            *((Float32*)outData) = DecibelsToScalar(dB);
            *outDataSize = sizeof(Float32);
            return kAudioHardwareNoError;
        }

        // Mute control property
        case kAudioBooleanControlPropertyValue:
            if (objectID != kMixMixObjectID_MuteControl) return kAudioHardwareUnknownPropertyError;
            if (inDataSize < sizeof(UInt32)) return kAudioHardwareBadPropertySizeError;
            pthread_mutex_lock(&gMixMixDriver->mMutex);
            *((UInt32*)outData) = gMixMixDriver->mMute ? 1 : 0;
            pthread_mutex_unlock(&gMixMixDriver->mMutex);
            *outDataSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        default:
            *outDataSize = 0;
            return kAudioHardwareUnknownPropertyError;
    }
}

OSStatus MixMixControls_SetPropertyData(AudioObjectID objectID, pid_t clientPID,
                                         const AudioObjectPropertyAddress* address,
                                         UInt32 qualifierSize, const void* qualifier,
                                         UInt32 dataSize, const void* data) {
    switch (address->mSelector) {
        case kAudioLevelControlPropertyScalarValue: {
            if (objectID != kMixMixObjectID_VolumeControl) return kAudioHardwareUnknownPropertyError;
            if (dataSize < sizeof(Float32)) return kAudioHardwareBadPropertySizeError;

            Float32 newScalar = *((const Float32*)data);
            if (newScalar < 0.0f) newScalar = 0.0f;
            if (newScalar > 1.0f) newScalar = 1.0f;

            pthread_mutex_lock(&gMixMixDriver->mMutex);
            gMixMixDriver->mVolumeScalar = newScalar;
            gMixMixDriver->mVolume_dB = ScalarToDecibels(newScalar);
            pthread_mutex_unlock(&gMixMixDriver->mMutex);

            // Notify host of changes
            AudioObjectPropertyAddress changedAddresses[2] = {
                { kAudioLevelControlPropertyScalarValue,
                  kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain },
                { kAudioLevelControlPropertyDecibelValue,
                  kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain },
            };
            gMixMixDriver->mHost->PropertiesChanged(gMixMixDriver->mHost,
                kMixMixObjectID_VolumeControl, 2, changedAddresses);

            MixMixLog("Volume: scalar set to %f (%.1f dB)",
                      gMixMixDriver->mVolumeScalar, gMixMixDriver->mVolume_dB);
            return kAudioHardwareNoError;
        }

        case kAudioLevelControlPropertyDecibelValue: {
            if (objectID != kMixMixObjectID_VolumeControl) return kAudioHardwareUnknownPropertyError;
            if (dataSize < sizeof(Float32)) return kAudioHardwareBadPropertySizeError;

            Float32 newDB = *((const Float32*)data);
            if (newDB < -96.0f) newDB = -96.0f;
            if (newDB > 0.0f) newDB = 0.0f;

            pthread_mutex_lock(&gMixMixDriver->mMutex);
            gMixMixDriver->mVolume_dB = newDB;
            gMixMixDriver->mVolumeScalar = DecibelsToScalar(newDB);
            pthread_mutex_unlock(&gMixMixDriver->mMutex);

            AudioObjectPropertyAddress changedAddresses[2] = {
                { kAudioLevelControlPropertyScalarValue,
                  kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain },
                { kAudioLevelControlPropertyDecibelValue,
                  kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain },
            };
            gMixMixDriver->mHost->PropertiesChanged(gMixMixDriver->mHost,
                kMixMixObjectID_VolumeControl, 2, changedAddresses);

            MixMixLog("Volume: dB set to %.1f (scalar %f)",
                      gMixMixDriver->mVolume_dB, gMixMixDriver->mVolumeScalar);
            return kAudioHardwareNoError;
        }

        case kAudioBooleanControlPropertyValue: {
            if (objectID != kMixMixObjectID_MuteControl) return kAudioHardwareUnknownPropertyError;
            if (dataSize < sizeof(UInt32)) return kAudioHardwareBadPropertySizeError;

            UInt32 newMute = *((const UInt32*)data);

            pthread_mutex_lock(&gMixMixDriver->mMutex);
            gMixMixDriver->mMute = (newMute != 0);
            pthread_mutex_unlock(&gMixMixDriver->mMutex);

            AudioObjectPropertyAddress changedAddress = {
                kAudioBooleanControlPropertyValue,
                kAudioObjectPropertyScopeGlobal,
                kAudioObjectPropertyElementMain
            };
            gMixMixDriver->mHost->PropertiesChanged(gMixMixDriver->mHost,
                kMixMixObjectID_MuteControl, 1, &changedAddress);

            MixMixLog("Mute: set to %d", gMixMixDriver->mMute);
            return kAudioHardwareNoError;
        }

        default:
            return kAudioHardwareUnknownPropertyError;
    }
}
