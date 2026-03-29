#include "MixMixDriver.h"
#include <CoreFoundation/CoreFoundation.h>

// MARK: - PlugIn Object Property Handling (objectID = kAudioObjectPlugInObject)

Boolean MixMixPlugIn_HasProperty(AudioObjectID objectID, pid_t clientPID,
                                  const AudioObjectPropertyAddress* address) {
    switch (address->mSelector) {
        case kAudioObjectPropertyBaseClass:
        case kAudioObjectPropertyClass:
        case kAudioObjectPropertyOwner:
        case kAudioObjectPropertyName:
        case kAudioObjectPropertyManufacturer:
        case kAudioObjectPropertyOwnedObjects:
        case kAudioPlugInPropertyBundleID:
        case kAudioPlugInPropertyDeviceList:
        case kAudioPlugInPropertyTranslateUIDToDevice:
        case kAudioPlugInPropertyResourceBundle:
            return true;
        default:
            return false;
    }
}

OSStatus MixMixPlugIn_IsPropertySettable(AudioObjectID objectID, pid_t clientPID,
                                          const AudioObjectPropertyAddress* address,
                                          Boolean* outSettable) {
    switch (address->mSelector) {
        case kAudioObjectPropertyBaseClass:
        case kAudioObjectPropertyClass:
        case kAudioObjectPropertyOwner:
        case kAudioObjectPropertyName:
        case kAudioObjectPropertyManufacturer:
        case kAudioObjectPropertyOwnedObjects:
        case kAudioPlugInPropertyBundleID:
        case kAudioPlugInPropertyDeviceList:
        case kAudioPlugInPropertyTranslateUIDToDevice:
        case kAudioPlugInPropertyResourceBundle:
            *outSettable = false;
            return kAudioHardwareNoError;
        default:
            return kAudioHardwareUnknownPropertyError;
    }
}

OSStatus MixMixPlugIn_GetPropertyDataSize(AudioObjectID objectID, pid_t clientPID,
                                           const AudioObjectPropertyAddress* address,
                                           UInt32 qualifierSize, const void* qualifier,
                                           UInt32* outSize) {
    switch (address->mSelector) {
        case kAudioObjectPropertyBaseClass:
            *outSize = sizeof(AudioClassID);
            return kAudioHardwareNoError;

        case kAudioObjectPropertyClass:
            *outSize = sizeof(AudioClassID);
            return kAudioHardwareNoError;

        case kAudioObjectPropertyOwner:
            *outSize = sizeof(AudioObjectID);
            return kAudioHardwareNoError;

        case kAudioObjectPropertyName:
        case kAudioObjectPropertyManufacturer:
        case kAudioPlugInPropertyBundleID:
        case kAudioPlugInPropertyResourceBundle:
            *outSize = sizeof(CFStringRef);
            return kAudioHardwareNoError;

        case kAudioObjectPropertyOwnedObjects:
        case kAudioPlugInPropertyDeviceList:
            *outSize = sizeof(AudioObjectID); // one device
            return kAudioHardwareNoError;

        case kAudioPlugInPropertyTranslateUIDToDevice:
            *outSize = sizeof(AudioObjectID);
            return kAudioHardwareNoError;

        default:
            *outSize = 0;
            return kAudioHardwareUnknownPropertyError;
    }
}

OSStatus MixMixPlugIn_GetPropertyData(AudioObjectID objectID, pid_t clientPID,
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
            *((AudioClassID*)outData) = kAudioPlugInClassID;
            *outDataSize = sizeof(AudioClassID);
            return kAudioHardwareNoError;

        case kAudioObjectPropertyOwner:
            if (inDataSize < sizeof(AudioObjectID)) return kAudioHardwareBadPropertySizeError;
            *((AudioObjectID*)outData) = kAudioObjectPlugInObject;
            *outDataSize = sizeof(AudioObjectID);
            return kAudioHardwareNoError;

        case kAudioObjectPropertyName:
            if (inDataSize < sizeof(CFStringRef)) return kAudioHardwareBadPropertySizeError;
            *((CFStringRef*)outData) = kMixMixPlugInName;
            CFRetain(kMixMixPlugInName);
            *outDataSize = sizeof(CFStringRef);
            return kAudioHardwareNoError;

        case kAudioObjectPropertyManufacturer:
            if (inDataSize < sizeof(CFStringRef)) return kAudioHardwareBadPropertySizeError;
            *((CFStringRef*)outData) = kMixMixDeviceManufacturer;
            CFRetain(kMixMixDeviceManufacturer);
            *outDataSize = sizeof(CFStringRef);
            return kAudioHardwareNoError;

        case kAudioPlugInPropertyBundleID:
            if (inDataSize < sizeof(CFStringRef)) return kAudioHardwareBadPropertySizeError;
            *((CFStringRef*)outData) = kMixMixBundleID;
            CFRetain(kMixMixBundleID);
            *outDataSize = sizeof(CFStringRef);
            return kAudioHardwareNoError;

        case kAudioPlugInPropertyResourceBundle:
            if (inDataSize < sizeof(CFStringRef)) return kAudioHardwareBadPropertySizeError;
            *((CFStringRef*)outData) = CFSTR("");
            *outDataSize = sizeof(CFStringRef);
            return kAudioHardwareNoError;

        case kAudioObjectPropertyOwnedObjects:
        case kAudioPlugInPropertyDeviceList:
            if (inDataSize < sizeof(AudioObjectID)) return kAudioHardwareBadPropertySizeError;
            *((AudioObjectID*)outData) = kMixMixObjectID_Device;
            *outDataSize = sizeof(AudioObjectID);
            return kAudioHardwareNoError;

        case kAudioPlugInPropertyTranslateUIDToDevice: {
            if (inDataSize < sizeof(AudioObjectID)) return kAudioHardwareBadPropertySizeError;
            if (qualifierSize < sizeof(CFStringRef)) return kAudioHardwareBadPropertySizeError;

            CFStringRef uid = *((CFStringRef*)qualifier);
            AudioObjectID deviceID = kAudioObjectUnknown;
            if (uid != NULL && CFStringCompare(uid, kMixMixDeviceUID, 0) == kCFCompareEqualTo) {
                deviceID = kMixMixObjectID_Device;
            }
            *((AudioObjectID*)outData) = deviceID;
            *outDataSize = sizeof(AudioObjectID);
            return kAudioHardwareNoError;
        }

        default:
            *outDataSize = 0;
            return kAudioHardwareUnknownPropertyError;
    }
}

OSStatus MixMixPlugIn_SetPropertyData(AudioObjectID objectID, pid_t clientPID,
                                       const AudioObjectPropertyAddress* address,
                                       UInt32 qualifierSize, const void* qualifier,
                                       UInt32 dataSize, const void* data) {
    // No settable properties on the plug-in object
    return kAudioHardwareUnknownPropertyError;
}
