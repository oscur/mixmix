#include "MixMixDriver.h"
#include <CoreFoundation/CoreFoundation.h>
#include <string.h>
#include <stdlib.h>

// MARK: - Global Singleton

MixMixDriverState* gMixMixDriver = NULL;

// MARK: - Forward Declarations

static HRESULT  MixMix_QueryInterface(void* inDriver, REFIID inUUID, LPVOID* outInterface);
static ULONG    MixMix_AddRef(void* inDriver);
static ULONG    MixMix_Release(void* inDriver);
static OSStatus MixMix_Initialize(AudioServerPlugInDriverRef inDriver,
                                   AudioServerPlugInHostRef inHost);
static OSStatus MixMix_CreateDevice(AudioServerPlugInDriverRef inDriver,
                                     CFDictionaryRef desc,
                                     const AudioServerPlugInClientInfo* clientInfo,
                                     AudioObjectID* outDeviceObjectID);
static OSStatus MixMix_DestroyDevice(AudioServerPlugInDriverRef inDriver,
                                      AudioObjectID deviceID);
static OSStatus MixMix_AddDeviceClient(AudioServerPlugInDriverRef inDriver,
                                        AudioObjectID deviceID,
                                        const AudioServerPlugInClientInfo* clientInfo);
static OSStatus MixMix_RemoveDeviceClient(AudioServerPlugInDriverRef inDriver,
                                           AudioObjectID deviceID,
                                           const AudioServerPlugInClientInfo* clientInfo);
static OSStatus MixMix_PerformDeviceConfigurationChange(AudioServerPlugInDriverRef inDriver,
                                                         AudioObjectID deviceID,
                                                         UInt64 action, void* info);
static OSStatus MixMix_AbortDeviceConfigurationChange(AudioServerPlugInDriverRef inDriver,
                                                       AudioObjectID deviceID,
                                                       UInt64 action, void* info);
static Boolean  MixMix_HasProperty(AudioServerPlugInDriverRef inDriver,
                                    AudioObjectID objectID, pid_t clientPID,
                                    const AudioObjectPropertyAddress* address);
static OSStatus MixMix_IsPropertySettable(AudioServerPlugInDriverRef inDriver,
                                           AudioObjectID objectID, pid_t clientPID,
                                           const AudioObjectPropertyAddress* address,
                                           Boolean* outSettable);
static OSStatus MixMix_GetPropertyDataSize(AudioServerPlugInDriverRef inDriver,
                                            AudioObjectID objectID, pid_t clientPID,
                                            const AudioObjectPropertyAddress* address,
                                            UInt32 qualifierSize, const void* qualifier,
                                            UInt32* outSize);
static OSStatus MixMix_GetPropertyData(AudioServerPlugInDriverRef inDriver,
                                        AudioObjectID objectID, pid_t clientPID,
                                        const AudioObjectPropertyAddress* address,
                                        UInt32 qualifierSize, const void* qualifier,
                                        UInt32 inDataSize, UInt32* outDataSize, void* outData);
static OSStatus MixMix_SetPropertyData(AudioServerPlugInDriverRef inDriver,
                                        AudioObjectID objectID, pid_t clientPID,
                                        const AudioObjectPropertyAddress* address,
                                        UInt32 qualifierSize, const void* qualifier,
                                        UInt32 dataSize, const void* data);
static OSStatus MixMix_StartIO(AudioServerPlugInDriverRef inDriver,
                                AudioObjectID deviceID, UInt32 clientID);
static OSStatus MixMix_StopIO(AudioServerPlugInDriverRef inDriver,
                               AudioObjectID deviceID, UInt32 clientID);
static OSStatus MixMix_GetZeroTimeStamp(AudioServerPlugInDriverRef inDriver,
                                         AudioObjectID deviceID, UInt32 clientID,
                                         Float64* outSampleTime, UInt64* outHostTime,
                                         UInt64* outSeed);
static OSStatus MixMix_WillDoIOOperation(AudioServerPlugInDriverRef inDriver,
                                          AudioObjectID deviceID, UInt32 clientID,
                                          UInt32 operationID, Boolean* outWillDo,
                                          Boolean* outWillDoInPlace);
static OSStatus MixMix_BeginIOOperation(AudioServerPlugInDriverRef inDriver,
                                         AudioObjectID deviceID, UInt32 clientID,
                                         UInt32 operationID, UInt32 ioBufferFrameSize,
                                         const AudioServerPlugInIOCycleInfo* cycleInfo);
static OSStatus MixMix_DoIOOperation(AudioServerPlugInDriverRef inDriver,
                                      AudioObjectID deviceID, AudioObjectID streamID,
                                      UInt32 clientID, UInt32 operationID,
                                      UInt32 ioBufferFrameSize,
                                      const AudioServerPlugInIOCycleInfo* cycleInfo,
                                      void* mainBuffer, void* secondaryBuffer);
static OSStatus MixMix_EndIOOperation(AudioServerPlugInDriverRef inDriver,
                                       AudioObjectID deviceID, UInt32 clientID,
                                       UInt32 operationID, UInt32 ioBufferFrameSize,
                                       const AudioServerPlugInIOCycleInfo* cycleInfo);

// MARK: - Interface Vtable

static AudioServerPlugInDriverInterface gDriverInterface = {
    NULL,  // _reserved
    MixMix_QueryInterface,
    MixMix_AddRef,
    MixMix_Release,
    MixMix_Initialize,
    MixMix_CreateDevice,
    MixMix_DestroyDevice,
    MixMix_AddDeviceClient,
    MixMix_RemoveDeviceClient,
    MixMix_PerformDeviceConfigurationChange,
    MixMix_AbortDeviceConfigurationChange,
    MixMix_HasProperty,
    MixMix_IsPropertySettable,
    MixMix_GetPropertyDataSize,
    MixMix_GetPropertyData,
    MixMix_SetPropertyData,
    MixMix_StartIO,
    MixMix_StopIO,
    MixMix_GetZeroTimeStamp,
    MixMix_WillDoIOOperation,
    MixMix_BeginIOOperation,
    MixMix_DoIOOperation,
    MixMix_EndIOOperation,
};

// MARK: - Factory Function

void* MixMixDriverCreate(CFAllocatorRef allocator, CFUUIDRef requestedTypeUUID) {
    // Verify the requested type is the AudioServerPlugIn type
    CFUUIDRef audioServerPlugInTypeUUID =
        CFUUIDCreateFromString(NULL, CFSTR("443ABAB8-E7B3-491A-B985-BEB9187030DB"));

    if (!CFEqual(requestedTypeUUID, audioServerPlugInTypeUUID)) {
        CFRelease(audioServerPlugInTypeUUID);
        return NULL;
    }
    CFRelease(audioServerPlugInTypeUUID);

    MixMixLog("Factory: creating driver instance");

    MixMixDriverState* driver = (MixMixDriverState*)calloc(1, sizeof(MixMixDriverState));
    if (driver == NULL) {
        return NULL;
    }

    // Set up the COM / IUnknown double-indirection
    driver->mInterface = gDriverInterface;
    driver->mVtablePtr = &driver->mInterface;
    driver->mRefCount = 1;

    // Defaults
    driver->mSampleRate = kMixMixSampleRate_Default;
    driver->mVolumeScalar = 1.0f;
    driver->mVolume_dB = 0.0f;
    driver->mMute = false;
    driver->mBufferFrameSize = kMixMixBufferFrameSize;
    driver->mRingBufferFrameCount = kMixMixRingBufferFrameCount;
    pthread_mutex_init(&driver->mMutex, NULL);

    gMixMixDriver = driver;

    // Return pointer-to-pointer (AudioServerPlugInDriverRef = AudioServerPlugInDriverInterface**)
    return &driver->mVtablePtr;
}

// MARK: - IUnknown Methods

static HRESULT MixMix_QueryInterface(void* inDriver, REFIID inUUID, LPVOID* outInterface) {
    // We only support the AudioServerPlugIn driver interface and IUnknown
    CFUUIDRef audioServerPlugInDriverInterfaceUUID =
        CFUUIDCreateFromString(NULL, CFSTR("EEEEE2F7-3E1E-4F83-9B4D-E9D161079589"));
    CFUUIDRef iUnknownUUID =
        CFUUIDCreateFromString(NULL, CFSTR("00000000-0000-0000-C000-000000000046"));
    CFUUIDRef requestedUUID = CFUUIDCreateFromUUIDBytes(kCFAllocatorDefault, inUUID);

    HRESULT result = E_NOINTERFACE;

    if (CFEqual(requestedUUID, iUnknownUUID) ||
        CFEqual(requestedUUID, audioServerPlugInDriverInterfaceUUID)) {
        MixMix_AddRef(inDriver);
        *outInterface = inDriver;
        result = S_OK;
    }

    CFRelease(audioServerPlugInDriverInterfaceUUID);
    CFRelease(iUnknownUUID);
    CFRelease(requestedUUID);

    return result;
}

static ULONG MixMix_AddRef(void* inDriver) {
    if (gMixMixDriver == NULL) return 0;
    return __sync_add_and_fetch(&gMixMixDriver->mRefCount, 1);
}

static ULONG MixMix_Release(void* inDriver) {
    if (gMixMixDriver == NULL) return 0;
    UInt32 newCount = __sync_sub_and_fetch(&gMixMixDriver->mRefCount, 1);
    if (newCount == 0) {
        MixMixLog("Release: refcount reached 0, cleaning up");
        if (gMixMixDriver->mRingBuffer != NULL) {
            free(gMixMixDriver->mRingBuffer);
        }
        pthread_mutex_destroy(&gMixMixDriver->mMutex);
        free(gMixMixDriver);
        gMixMixDriver = NULL;
    }
    return newCount;
}

// MARK: - Initialize

static OSStatus MixMix_Initialize(AudioServerPlugInDriverRef inDriver,
                                   AudioServerPlugInHostRef inHost) {
    MixMixLog("Initialize: driver starting up");

    gMixMixDriver->mHost = inHost;

    // Allocate ring buffer (done here, not on IO thread)
    UInt32 ringSize = gMixMixDriver->mRingBufferFrameCount * kMixMixChannelCount * sizeof(Float32);
    gMixMixDriver->mRingBuffer = (Float32*)calloc(1, ringSize);
    if (gMixMixDriver->mRingBuffer == NULL) {
        MixMixLog("Initialize: failed to allocate ring buffer");
        return kAudioHardwareUnspecifiedError;
    }

    return kAudioHardwareNoError;
}

// MARK: - Device Lifecycle (not used for static devices)

static OSStatus MixMix_CreateDevice(AudioServerPlugInDriverRef inDriver,
                                     CFDictionaryRef desc,
                                     const AudioServerPlugInClientInfo* clientInfo,
                                     AudioObjectID* outDeviceObjectID) {
    // Our device is statically created, not dynamically
    return kAudioHardwareUnsupportedOperationError;
}

static OSStatus MixMix_DestroyDevice(AudioServerPlugInDriverRef inDriver,
                                      AudioObjectID deviceID) {
    return kAudioHardwareUnsupportedOperationError;
}

static OSStatus MixMix_AddDeviceClient(AudioServerPlugInDriverRef inDriver,
                                        AudioObjectID deviceID,
                                        const AudioServerPlugInClientInfo* clientInfo) {
    MixMixLog("AddDeviceClient: PID=%d bundleID=%{public}@",
              clientInfo->mProcessID,
              clientInfo->mBundleID ? clientInfo->mBundleID : CFSTR("(null)"));
    return kAudioHardwareNoError;
}

static OSStatus MixMix_RemoveDeviceClient(AudioServerPlugInDriverRef inDriver,
                                           AudioObjectID deviceID,
                                           const AudioServerPlugInClientInfo* clientInfo) {
    MixMixLog("RemoveDeviceClient: PID=%d", clientInfo->mProcessID);
    return kAudioHardwareNoError;
}

static OSStatus MixMix_PerformDeviceConfigurationChange(AudioServerPlugInDriverRef inDriver,
                                                         AudioObjectID deviceID,
                                                         UInt64 action, void* info) {
    return kAudioHardwareNoError;
}

static OSStatus MixMix_AbortDeviceConfigurationChange(AudioServerPlugInDriverRef inDriver,
                                                       AudioObjectID deviceID,
                                                       UInt64 action, void* info) {
    return kAudioHardwareNoError;
}

// MARK: - Property Dispatch

static Boolean MixMix_HasProperty(AudioServerPlugInDriverRef inDriver,
                                   AudioObjectID objectID, pid_t clientPID,
                                   const AudioObjectPropertyAddress* address) {
    switch (objectID) {
        case kMixMixObjectID_PlugIn:
            return MixMixPlugIn_HasProperty(objectID, clientPID, address);
        case kMixMixObjectID_Device:
            return MixMixDevice_HasProperty(objectID, clientPID, address);
        case kMixMixObjectID_OutputStream:
            return MixMixStream_HasProperty(objectID, clientPID, address);
        case kMixMixObjectID_VolumeControl:
        case kMixMixObjectID_MuteControl:
            return MixMixControls_HasProperty(objectID, clientPID, address);
        default:
            return false;
    }
}

static OSStatus MixMix_IsPropertySettable(AudioServerPlugInDriverRef inDriver,
                                           AudioObjectID objectID, pid_t clientPID,
                                           const AudioObjectPropertyAddress* address,
                                           Boolean* outSettable) {
    switch (objectID) {
        case kMixMixObjectID_PlugIn:
            return MixMixPlugIn_IsPropertySettable(objectID, clientPID, address, outSettable);
        case kMixMixObjectID_Device:
            return MixMixDevice_IsPropertySettable(objectID, clientPID, address, outSettable);
        case kMixMixObjectID_OutputStream:
            return MixMixStream_IsPropertySettable(objectID, clientPID, address, outSettable);
        case kMixMixObjectID_VolumeControl:
        case kMixMixObjectID_MuteControl:
            return MixMixControls_IsPropertySettable(objectID, clientPID, address, outSettable);
        default:
            *outSettable = false;
            return kAudioHardwareUnknownPropertyError;
    }
}

static OSStatus MixMix_GetPropertyDataSize(AudioServerPlugInDriverRef inDriver,
                                            AudioObjectID objectID, pid_t clientPID,
                                            const AudioObjectPropertyAddress* address,
                                            UInt32 qualifierSize, const void* qualifier,
                                            UInt32* outSize) {
    switch (objectID) {
        case kMixMixObjectID_PlugIn:
            return MixMixPlugIn_GetPropertyDataSize(objectID, clientPID, address,
                                                     qualifierSize, qualifier, outSize);
        case kMixMixObjectID_Device:
            return MixMixDevice_GetPropertyDataSize(objectID, clientPID, address,
                                                     qualifierSize, qualifier, outSize);
        case kMixMixObjectID_OutputStream:
            return MixMixStream_GetPropertyDataSize(objectID, clientPID, address,
                                                     qualifierSize, qualifier, outSize);
        case kMixMixObjectID_VolumeControl:
        case kMixMixObjectID_MuteControl:
            return MixMixControls_GetPropertyDataSize(objectID, clientPID, address,
                                                       qualifierSize, qualifier, outSize);
        default:
            *outSize = 0;
            return kAudioHardwareUnknownPropertyError;
    }
}

static OSStatus MixMix_GetPropertyData(AudioServerPlugInDriverRef inDriver,
                                        AudioObjectID objectID, pid_t clientPID,
                                        const AudioObjectPropertyAddress* address,
                                        UInt32 qualifierSize, const void* qualifier,
                                        UInt32 inDataSize, UInt32* outDataSize, void* outData) {
    switch (objectID) {
        case kMixMixObjectID_PlugIn:
            return MixMixPlugIn_GetPropertyData(objectID, clientPID, address,
                                                 qualifierSize, qualifier,
                                                 inDataSize, outDataSize, outData);
        case kMixMixObjectID_Device:
            return MixMixDevice_GetPropertyData(objectID, clientPID, address,
                                                 qualifierSize, qualifier,
                                                 inDataSize, outDataSize, outData);
        case kMixMixObjectID_OutputStream:
            return MixMixStream_GetPropertyData(objectID, clientPID, address,
                                                 qualifierSize, qualifier,
                                                 inDataSize, outDataSize, outData);
        case kMixMixObjectID_VolumeControl:
        case kMixMixObjectID_MuteControl:
            return MixMixControls_GetPropertyData(objectID, clientPID, address,
                                                   qualifierSize, qualifier,
                                                   inDataSize, outDataSize, outData);
        default:
            *outDataSize = 0;
            return kAudioHardwareUnknownPropertyError;
    }
}

static OSStatus MixMix_SetPropertyData(AudioServerPlugInDriverRef inDriver,
                                        AudioObjectID objectID, pid_t clientPID,
                                        const AudioObjectPropertyAddress* address,
                                        UInt32 qualifierSize, const void* qualifier,
                                        UInt32 dataSize, const void* data) {
    switch (objectID) {
        case kMixMixObjectID_PlugIn:
            return MixMixPlugIn_SetPropertyData(objectID, clientPID, address,
                                                 qualifierSize, qualifier, dataSize, data);
        case kMixMixObjectID_Device:
            return MixMixDevice_SetPropertyData(objectID, clientPID, address,
                                                 qualifierSize, qualifier, dataSize, data);
        case kMixMixObjectID_OutputStream:
            return MixMixStream_SetPropertyData(objectID, clientPID, address,
                                                 qualifierSize, qualifier, dataSize, data);
        case kMixMixObjectID_VolumeControl:
        case kMixMixObjectID_MuteControl:
            return MixMixControls_SetPropertyData(objectID, clientPID, address,
                                                   qualifierSize, qualifier, dataSize, data);
        default:
            return kAudioHardwareUnknownPropertyError;
    }
}

// MARK: - IO Dispatch

static OSStatus MixMix_StartIO(AudioServerPlugInDriverRef inDriver,
                                AudioObjectID deviceID, UInt32 clientID) {
    return MixMixIO_StartIO(clientID);
}

static OSStatus MixMix_StopIO(AudioServerPlugInDriverRef inDriver,
                               AudioObjectID deviceID, UInt32 clientID) {
    return MixMixIO_StopIO(clientID);
}

static OSStatus MixMix_GetZeroTimeStamp(AudioServerPlugInDriverRef inDriver,
                                         AudioObjectID deviceID, UInt32 clientID,
                                         Float64* outSampleTime, UInt64* outHostTime,
                                         UInt64* outSeed) {
    return MixMixIO_GetZeroTimeStamp(clientID, outSampleTime, outHostTime, outSeed);
}

static OSStatus MixMix_WillDoIOOperation(AudioServerPlugInDriverRef inDriver,
                                          AudioObjectID deviceID, UInt32 clientID,
                                          UInt32 operationID, Boolean* outWillDo,
                                          Boolean* outWillDoInPlace) {
    return MixMixIO_WillDoIOOperation(clientID, operationID, outWillDo, outWillDoInPlace);
}

static OSStatus MixMix_BeginIOOperation(AudioServerPlugInDriverRef inDriver,
                                         AudioObjectID deviceID, UInt32 clientID,
                                         UInt32 operationID, UInt32 ioBufferFrameSize,
                                         const AudioServerPlugInIOCycleInfo* cycleInfo) {
    return kAudioHardwareNoError;
}

static OSStatus MixMix_DoIOOperation(AudioServerPlugInDriverRef inDriver,
                                      AudioObjectID deviceID, AudioObjectID streamID,
                                      UInt32 clientID, UInt32 operationID,
                                      UInt32 ioBufferFrameSize,
                                      const AudioServerPlugInIOCycleInfo* cycleInfo,
                                      void* mainBuffer, void* secondaryBuffer) {
    return MixMixIO_DoIOOperation(streamID, clientID, operationID, ioBufferFrameSize,
                                   cycleInfo, mainBuffer, secondaryBuffer);
}

static OSStatus MixMix_EndIOOperation(AudioServerPlugInDriverRef inDriver,
                                       AudioObjectID deviceID, UInt32 clientID,
                                       UInt32 operationID, UInt32 ioBufferFrameSize,
                                       const AudioServerPlugInIOCycleInfo* cycleInfo) {
    return kAudioHardwareNoError;
}
