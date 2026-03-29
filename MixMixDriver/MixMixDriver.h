#ifndef MixMixDriver_h
#define MixMixDriver_h

#include <CoreAudio/AudioServerPlugIn.h>
#include <pthread.h>
#include <os/log.h>
#include <mach/mach_time.h>

#pragma mark - Logging

#define MixMixLog(fmt, ...) os_log(OS_LOG_DEFAULT, "MixMixDriver: " fmt, ##__VA_ARGS__)

#pragma mark - Object IDs (statically assigned)

enum {
    kMixMixObjectID_PlugIn         = kAudioObjectPlugInObject,  // 1
    kMixMixObjectID_Device         = 2,
    kMixMixObjectID_OutputStream   = 3,
    kMixMixObjectID_VolumeControl  = 4,
    kMixMixObjectID_MuteControl    = 5,
};

#pragma mark - Audio Format Constants

#define kMixMixSampleRate_Default      48000.0
#define kMixMixChannelCount            2           // stereo
#define kMixMixBitsPerChannel          32          // Float32
#define kMixMixBufferFrameSize         512
#define kMixMixRingBufferFrameCount    (kMixMixBufferFrameSize * 16)  // 8192 frames

// Must be >= 10923 per Apple docs
#define kMixMixZeroTimestampPeriod     16384

#pragma mark - Device Identity

#define kMixMixDeviceUID               CFSTR("MixMixVirtualOutput")
#define kMixMixDeviceModelUID          CFSTR("MixMixModel")
#define kMixMixDeviceName              CFSTR("MixMix Virtual Output")
#define kMixMixDeviceManufacturer      CFSTR("oscur")
#define kMixMixBundleID                CFSTR("oscur.mixmix.driver")
#define kMixMixPlugInName              CFSTR("MixMix Audio Driver")

#pragma mark - Driver State

typedef struct {
    // COM / IUnknown layout: first field must be pointer-to-vtable
    AudioServerPlugInDriverInterface*   mVtablePtr;
    AudioServerPlugInDriverInterface    mInterface;
    UInt32                              mRefCount;

    // Host interface (provided by coreaudiod)
    AudioServerPlugInHostRef            mHost;

    // IO state
    Boolean                             mIOIsRunning;
    UInt32                              mIOClientCount;

    // Timestamp tracking
    Float64                             mSampleRate;
    UInt64                              mHostTicksPerFrame;
    UInt64                              mAnchorHostTime;
    Float64                             mAnchorSampleTime;
    UInt64                              mTimestampSeed;

    // Ring buffer
    Float32*                            mRingBuffer;
    UInt32                              mRingBufferFrameCount;
    UInt32                              mRingBufferWriteHead;

    // Volume / Mute
    Float32                             mVolume_dB;       // range [-96, 0]
    Float32                             mVolumeScalar;    // range [0.0, 1.0]
    Boolean                             mMute;

    // Buffer frame size (settable by host)
    UInt32                              mBufferFrameSize;

    // Synchronization (for property changes, NOT for IO path)
    pthread_mutex_t                     mMutex;

} MixMixDriverState;

// Global singleton
extern MixMixDriverState* gMixMixDriver;

#pragma mark - Factory Function (exported symbol)

void* MixMixDriverCreate(CFAllocatorRef allocator, CFUUIDRef requestedTypeUUID);

#pragma mark - PlugIn Object (MixMixPlugIn.c)

Boolean  MixMixPlugIn_HasProperty(AudioObjectID objectID, pid_t clientPID,
                                   const AudioObjectPropertyAddress* address);
OSStatus MixMixPlugIn_IsPropertySettable(AudioObjectID objectID, pid_t clientPID,
                                          const AudioObjectPropertyAddress* address,
                                          Boolean* outSettable);
OSStatus MixMixPlugIn_GetPropertyDataSize(AudioObjectID objectID, pid_t clientPID,
                                           const AudioObjectPropertyAddress* address,
                                           UInt32 qualifierSize, const void* qualifier,
                                           UInt32* outSize);
OSStatus MixMixPlugIn_GetPropertyData(AudioObjectID objectID, pid_t clientPID,
                                       const AudioObjectPropertyAddress* address,
                                       UInt32 qualifierSize, const void* qualifier,
                                       UInt32 inDataSize, UInt32* outDataSize, void* outData);
OSStatus MixMixPlugIn_SetPropertyData(AudioObjectID objectID, pid_t clientPID,
                                       const AudioObjectPropertyAddress* address,
                                       UInt32 qualifierSize, const void* qualifier,
                                       UInt32 dataSize, const void* data);

#pragma mark - Device Object (MixMixDevice.c)

Boolean  MixMixDevice_HasProperty(AudioObjectID objectID, pid_t clientPID,
                                   const AudioObjectPropertyAddress* address);
OSStatus MixMixDevice_IsPropertySettable(AudioObjectID objectID, pid_t clientPID,
                                          const AudioObjectPropertyAddress* address,
                                          Boolean* outSettable);
OSStatus MixMixDevice_GetPropertyDataSize(AudioObjectID objectID, pid_t clientPID,
                                           const AudioObjectPropertyAddress* address,
                                           UInt32 qualifierSize, const void* qualifier,
                                           UInt32* outSize);
OSStatus MixMixDevice_GetPropertyData(AudioObjectID objectID, pid_t clientPID,
                                       const AudioObjectPropertyAddress* address,
                                       UInt32 qualifierSize, const void* qualifier,
                                       UInt32 inDataSize, UInt32* outDataSize, void* outData);
OSStatus MixMixDevice_SetPropertyData(AudioObjectID objectID, pid_t clientPID,
                                       const AudioObjectPropertyAddress* address,
                                       UInt32 qualifierSize, const void* qualifier,
                                       UInt32 dataSize, const void* data);

#pragma mark - Stream Object (MixMixStream.c)

Boolean  MixMixStream_HasProperty(AudioObjectID objectID, pid_t clientPID,
                                   const AudioObjectPropertyAddress* address);
OSStatus MixMixStream_IsPropertySettable(AudioObjectID objectID, pid_t clientPID,
                                          const AudioObjectPropertyAddress* address,
                                          Boolean* outSettable);
OSStatus MixMixStream_GetPropertyDataSize(AudioObjectID objectID, pid_t clientPID,
                                           const AudioObjectPropertyAddress* address,
                                           UInt32 qualifierSize, const void* qualifier,
                                           UInt32* outSize);
OSStatus MixMixStream_GetPropertyData(AudioObjectID objectID, pid_t clientPID,
                                       const AudioObjectPropertyAddress* address,
                                       UInt32 qualifierSize, const void* qualifier,
                                       UInt32 inDataSize, UInt32* outDataSize, void* outData);
OSStatus MixMixStream_SetPropertyData(AudioObjectID objectID, pid_t clientPID,
                                       const AudioObjectPropertyAddress* address,
                                       UInt32 qualifierSize, const void* qualifier,
                                       UInt32 dataSize, const void* data);

#pragma mark - Controls (MixMixControls.c)

Boolean  MixMixControls_HasProperty(AudioObjectID objectID, pid_t clientPID,
                                     const AudioObjectPropertyAddress* address);
OSStatus MixMixControls_IsPropertySettable(AudioObjectID objectID, pid_t clientPID,
                                            const AudioObjectPropertyAddress* address,
                                            Boolean* outSettable);
OSStatus MixMixControls_GetPropertyDataSize(AudioObjectID objectID, pid_t clientPID,
                                             const AudioObjectPropertyAddress* address,
                                             UInt32 qualifierSize, const void* qualifier,
                                             UInt32* outSize);
OSStatus MixMixControls_GetPropertyData(AudioObjectID objectID, pid_t clientPID,
                                         const AudioObjectPropertyAddress* address,
                                         UInt32 qualifierSize, const void* qualifier,
                                         UInt32 inDataSize, UInt32* outDataSize, void* outData);
OSStatus MixMixControls_SetPropertyData(AudioObjectID objectID, pid_t clientPID,
                                         const AudioObjectPropertyAddress* address,
                                         UInt32 qualifierSize, const void* qualifier,
                                         UInt32 dataSize, const void* data);

#pragma mark - IO Operations (MixMixIO.c)

OSStatus MixMixIO_StartIO(UInt32 clientID);
OSStatus MixMixIO_StopIO(UInt32 clientID);
OSStatus MixMixIO_GetZeroTimeStamp(UInt32 clientID, Float64* outSampleTime,
                                    UInt64* outHostTime, UInt64* outSeed);
OSStatus MixMixIO_WillDoIOOperation(UInt32 clientID, UInt32 operationID,
                                     Boolean* outWillDo, Boolean* outWillDoInPlace);
OSStatus MixMixIO_DoIOOperation(AudioObjectID streamID, UInt32 clientID,
                                 UInt32 operationID, UInt32 ioBufferFrameSize,
                                 const AudioServerPlugInIOCycleInfo* cycleInfo,
                                 void* mainBuffer, void* secondaryBuffer);

#endif /* MixMixDriver_h */
