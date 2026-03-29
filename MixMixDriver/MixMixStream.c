#include "MixMixDriver.h"
#include <CoreFoundation/CoreFoundation.h>
#include <CoreAudio/CoreAudioTypes.h>

// MARK: - Helper: Build the stream format description

static AudioStreamBasicDescription MixMixStream_GetFormat(void) {
    AudioStreamBasicDescription format = {
        .mSampleRate        = gMixMixDriver->mSampleRate,
        .mFormatID          = kAudioFormatLinearPCM,
        .mFormatFlags       = kAudioFormatFlagIsFloat
                            | kAudioFormatFlagsNativeEndian
                            | kAudioFormatFlagIsPacked,
        .mBytesPerPacket    = kMixMixChannelCount * sizeof(Float32),
        .mFramesPerPacket   = 1,
        .mBytesPerFrame     = kMixMixChannelCount * sizeof(Float32),
        .mChannelsPerFrame  = kMixMixChannelCount,
        .mBitsPerChannel    = kMixMixBitsPerChannel,
        .mReserved          = 0
    };
    return format;
}

// MARK: - Output Stream Object Property Handling (objectID = kMixMixObjectID_OutputStream)

Boolean MixMixStream_HasProperty(AudioObjectID objectID, pid_t clientPID,
                                  const AudioObjectPropertyAddress* address) {
    switch (address->mSelector) {
        case kAudioObjectPropertyBaseClass:
        case kAudioObjectPropertyClass:
        case kAudioObjectPropertyOwner:
        case kAudioObjectPropertyName:
        case kAudioStreamPropertyIsActive:
        case kAudioStreamPropertyDirection:
        case kAudioStreamPropertyTerminalType:
        case kAudioStreamPropertyStartingChannel:
        case kAudioStreamPropertyLatency:
        case kAudioStreamPropertyVirtualFormat:
        case kAudioStreamPropertyPhysicalFormat:
        case kAudioStreamPropertyAvailableVirtualFormats:
        case kAudioStreamPropertyAvailablePhysicalFormats:
            return true;
        default:
            return false;
    }
}

OSStatus MixMixStream_IsPropertySettable(AudioObjectID objectID, pid_t clientPID,
                                          const AudioObjectPropertyAddress* address,
                                          Boolean* outSettable) {
    switch (address->mSelector) {
        case kAudioStreamPropertyVirtualFormat:
        case kAudioStreamPropertyPhysicalFormat:
            *outSettable = true;
            return kAudioHardwareNoError;

        case kAudioObjectPropertyBaseClass:
        case kAudioObjectPropertyClass:
        case kAudioObjectPropertyOwner:
        case kAudioObjectPropertyName:
        case kAudioStreamPropertyIsActive:
        case kAudioStreamPropertyDirection:
        case kAudioStreamPropertyTerminalType:
        case kAudioStreamPropertyStartingChannel:
        case kAudioStreamPropertyLatency:
        case kAudioStreamPropertyAvailableVirtualFormats:
        case kAudioStreamPropertyAvailablePhysicalFormats:
            *outSettable = false;
            return kAudioHardwareNoError;

        default:
            return kAudioHardwareUnknownPropertyError;
    }
}

OSStatus MixMixStream_GetPropertyDataSize(AudioObjectID objectID, pid_t clientPID,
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
            *outSize = sizeof(CFStringRef);
            return kAudioHardwareNoError;

        case kAudioStreamPropertyIsActive:
        case kAudioStreamPropertyDirection:
        case kAudioStreamPropertyTerminalType:
        case kAudioStreamPropertyStartingChannel:
        case kAudioStreamPropertyLatency:
            *outSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        case kAudioStreamPropertyVirtualFormat:
        case kAudioStreamPropertyPhysicalFormat:
            *outSize = sizeof(AudioStreamBasicDescription);
            return kAudioHardwareNoError;

        case kAudioStreamPropertyAvailableVirtualFormats:
        case kAudioStreamPropertyAvailablePhysicalFormats:
            // Two formats: 44100 Hz and 48000 Hz
            *outSize = 2 * sizeof(AudioStreamRangedDescription);
            return kAudioHardwareNoError;

        default:
            *outSize = 0;
            return kAudioHardwareUnknownPropertyError;
    }
}

OSStatus MixMixStream_GetPropertyData(AudioObjectID objectID, pid_t clientPID,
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
            *((AudioClassID*)outData) = kAudioStreamClassID;
            *outDataSize = sizeof(AudioClassID);
            return kAudioHardwareNoError;

        case kAudioObjectPropertyOwner:
            if (inDataSize < sizeof(AudioObjectID)) return kAudioHardwareBadPropertySizeError;
            *((AudioObjectID*)outData) = kMixMixObjectID_Device;
            *outDataSize = sizeof(AudioObjectID);
            return kAudioHardwareNoError;

        case kAudioObjectPropertyName:
            if (inDataSize < sizeof(CFStringRef)) return kAudioHardwareBadPropertySizeError;
            *((CFStringRef*)outData) = CFSTR("MixMix Output Stream");
            *outDataSize = sizeof(CFStringRef);
            return kAudioHardwareNoError;

        case kAudioStreamPropertyIsActive:
            if (inDataSize < sizeof(UInt32)) return kAudioHardwareBadPropertySizeError;
            *((UInt32*)outData) = 1;
            *outDataSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        case kAudioStreamPropertyDirection:
            if (inDataSize < sizeof(UInt32)) return kAudioHardwareBadPropertySizeError;
            *((UInt32*)outData) = 0; // 0 = output
            *outDataSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        case kAudioStreamPropertyTerminalType:
            if (inDataSize < sizeof(UInt32)) return kAudioHardwareBadPropertySizeError;
            *((UInt32*)outData) = kAudioStreamTerminalTypeSpeaker;
            *outDataSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        case kAudioStreamPropertyStartingChannel:
            if (inDataSize < sizeof(UInt32)) return kAudioHardwareBadPropertySizeError;
            *((UInt32*)outData) = 1;
            *outDataSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        case kAudioStreamPropertyLatency:
            if (inDataSize < sizeof(UInt32)) return kAudioHardwareBadPropertySizeError;
            *((UInt32*)outData) = 0;
            *outDataSize = sizeof(UInt32);
            return kAudioHardwareNoError;

        case kAudioStreamPropertyVirtualFormat:
        case kAudioStreamPropertyPhysicalFormat: {
            if (inDataSize < sizeof(AudioStreamBasicDescription))
                return kAudioHardwareBadPropertySizeError;
            AudioStreamBasicDescription format = MixMixStream_GetFormat();
            *((AudioStreamBasicDescription*)outData) = format;
            *outDataSize = sizeof(AudioStreamBasicDescription);
            return kAudioHardwareNoError;
        }

        case kAudioStreamPropertyAvailableVirtualFormats:
        case kAudioStreamPropertyAvailablePhysicalFormats: {
            UInt32 needed = 2 * sizeof(AudioStreamRangedDescription);
            if (inDataSize < needed) return kAudioHardwareBadPropertySizeError;

            AudioStreamRangedDescription* ranged = (AudioStreamRangedDescription*)outData;

            // 44100 Hz format
            AudioStreamBasicDescription fmt44 = MixMixStream_GetFormat();
            fmt44.mSampleRate = 44100.0;
            ranged[0].mFormat = fmt44;
            ranged[0].mSampleRateRange.mMinimum = 44100.0;
            ranged[0].mSampleRateRange.mMaximum = 44100.0;

            // 48000 Hz format
            AudioStreamBasicDescription fmt48 = MixMixStream_GetFormat();
            fmt48.mSampleRate = 48000.0;
            ranged[1].mFormat = fmt48;
            ranged[1].mSampleRateRange.mMinimum = 48000.0;
            ranged[1].mSampleRateRange.mMaximum = 48000.0;

            *outDataSize = needed;
            return kAudioHardwareNoError;
        }

        default:
            *outDataSize = 0;
            return kAudioHardwareUnknownPropertyError;
    }
}

OSStatus MixMixStream_SetPropertyData(AudioObjectID objectID, pid_t clientPID,
                                       const AudioObjectPropertyAddress* address,
                                       UInt32 qualifierSize, const void* qualifier,
                                       UInt32 dataSize, const void* data) {
    switch (address->mSelector) {
        case kAudioStreamPropertyVirtualFormat:
        case kAudioStreamPropertyPhysicalFormat: {
            if (dataSize < sizeof(AudioStreamBasicDescription))
                return kAudioHardwareBadPropertySizeError;

            const AudioStreamBasicDescription* newFormat = (const AudioStreamBasicDescription*)data;

            // Only accept our supported sample rates
            if (newFormat->mSampleRate != 44100.0 && newFormat->mSampleRate != 48000.0) {
                return kAudioDeviceUnsupportedFormatError;
            }

            pthread_mutex_lock(&gMixMixDriver->mMutex);
            gMixMixDriver->mSampleRate = newFormat->mSampleRate;
            pthread_mutex_unlock(&gMixMixDriver->mMutex);

            MixMixLog("Stream: format changed, sample rate = %f", newFormat->mSampleRate);
            return kAudioHardwareNoError;
        }

        default:
            return kAudioHardwareUnknownPropertyError;
    }
}
