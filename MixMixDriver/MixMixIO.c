#include "MixMixDriver.h"
#include <mach/mach_time.h>
#include <string.h>

// MARK: - StartIO

OSStatus MixMixIO_StartIO(UInt32 clientID) {
    MixMixLog("StartIO: clientID=%u", clientID);

    // Atomically increment client count
    UInt32 previousCount = __sync_fetch_and_add(&gMixMixDriver->mIOClientCount, 1);

    if (previousCount == 0) {
        // First client: initialize timestamps
        mach_timebase_info_data_t timebase;
        mach_timebase_info(&timebase);

        Float64 hostTicksPerSecond =
            (Float64)timebase.denom / (Float64)timebase.numer * 1.0e9;
        gMixMixDriver->mHostTicksPerFrame =
            (UInt64)(hostTicksPerSecond / gMixMixDriver->mSampleRate);

        gMixMixDriver->mAnchorHostTime = mach_absolute_time();
        gMixMixDriver->mAnchorSampleTime = 0.0;
        gMixMixDriver->mTimestampSeed = 1;
        gMixMixDriver->mIOIsRunning = true;

        // Zero ring buffer
        if (gMixMixDriver->mRingBuffer != NULL) {
            memset(gMixMixDriver->mRingBuffer, 0,
                   gMixMixDriver->mRingBufferFrameCount * kMixMixChannelCount * sizeof(Float32));
        }
        gMixMixDriver->mRingBufferWriteHead = 0;

        MixMixLog("StartIO: IO started, sample rate = %f", gMixMixDriver->mSampleRate);
    }

    return kAudioHardwareNoError;
}

// MARK: - StopIO

OSStatus MixMixIO_StopIO(UInt32 clientID) {
    MixMixLog("StopIO: clientID=%u", clientID);

    UInt32 newCount = __sync_sub_and_fetch(&gMixMixDriver->mIOClientCount, 1);

    if (newCount == 0) {
        gMixMixDriver->mIOIsRunning = false;
        MixMixLog("StopIO: IO stopped (no more clients)");
    }

    return kAudioHardwareNoError;
}

// MARK: - GetZeroTimeStamp

OSStatus MixMixIO_GetZeroTimeStamp(UInt32 clientID, Float64* outSampleTime,
                                    UInt64* outHostTime, UInt64* outSeed) {
    UInt64 currentHostTime = mach_absolute_time();

    // Calculate how many complete zero-timestamp periods have elapsed
    Float64 hostTicksPerPeriod =
        (Float64)kMixMixZeroTimestampPeriod * (Float64)gMixMixDriver->mHostTicksPerFrame;
    UInt64 elapsedHostTicks = currentHostTime - gMixMixDriver->mAnchorHostTime;
    UInt64 periodCount = (UInt64)((Float64)elapsedHostTicks / hostTicksPerPeriod);

    *outSampleTime = gMixMixDriver->mAnchorSampleTime +
                     (Float64)(periodCount * kMixMixZeroTimestampPeriod);
    *outHostTime = gMixMixDriver->mAnchorHostTime +
                   (UInt64)(periodCount * hostTicksPerPeriod);
    *outSeed = gMixMixDriver->mTimestampSeed;

    return kAudioHardwareNoError;
}

// MARK: - WillDoIOOperation

OSStatus MixMixIO_WillDoIOOperation(UInt32 clientID, UInt32 operationID,
                                     Boolean* outWillDo, Boolean* outWillDoInPlace) {
    switch (operationID) {
        case kAudioServerPlugInIOOperationWriteMix:
            // We MUST handle WriteMix for output streams
            *outWillDo = true;
            *outWillDoInPlace = true;
            return kAudioHardwareNoError;

        default:
            *outWillDo = false;
            *outWillDoInPlace = true;
            return kAudioHardwareNoError;
    }
}

// MARK: - DoIOOperation

OSStatus MixMixIO_DoIOOperation(AudioObjectID streamID, UInt32 clientID,
                                 UInt32 operationID, UInt32 ioBufferFrameSize,
                                 const AudioServerPlugInIOCycleInfo* cycleInfo,
                                 void* mainBuffer, void* secondaryBuffer) {
    if (operationID != kAudioServerPlugInIOOperationWriteMix) {
        return kAudioHardwareNoError;
    }

    // mainBuffer contains interleaved Float32 stereo data
    Float32* src = (Float32*)mainBuffer;
    UInt32 totalSamples = ioBufferFrameSize * kMixMixChannelCount;

    // Apply volume/mute (simple scalar multiply is safe on RT thread)
    if (gMixMixDriver->mMute) {
        memset(mainBuffer, 0, totalSamples * sizeof(Float32));
    } else {
        Float32 vol = gMixMixDriver->mVolumeScalar;
        if (vol < 1.0f) {
            for (UInt32 i = 0; i < totalSamples; i++) {
                src[i] *= vol;
            }
        }
    }

    // Write into ring buffer for potential forwarding to real output
    if (gMixMixDriver->mRingBuffer != NULL) {
        UInt32 ringFrames = gMixMixDriver->mRingBufferFrameCount;
        UInt32 writeHead = gMixMixDriver->mRingBufferWriteHead;

        for (UInt32 frame = 0; frame < ioBufferFrameSize; frame++) {
            UInt32 ringIdx = ((writeHead + frame) % ringFrames) * kMixMixChannelCount;
            UInt32 srcIdx = frame * kMixMixChannelCount;
            gMixMixDriver->mRingBuffer[ringIdx]     = src[srcIdx];
            gMixMixDriver->mRingBuffer[ringIdx + 1] = src[srcIdx + 1];
        }

        // Memory barrier + advance write head
        __sync_synchronize();
        gMixMixDriver->mRingBufferWriteHead =
            (writeHead + ioBufferFrameSize) % ringFrames;
    }

    return kAudioHardwareNoError;
}
