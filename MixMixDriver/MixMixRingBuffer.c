#include "MixMixRingBuffer.h"
#include <string.h>

void MixMixRingBuffer_Init(MixMixRingBuffer* rb, float* storage,
                            uint32_t frameCapacity, uint32_t channels) {
    rb->buffer = storage;
    rb->frameCapacity = frameCapacity;
    rb->channelCount = channels;
    rb->writeHead = 0;
    memset(storage, 0, frameCapacity * channels * sizeof(float));
}

void MixMixRingBuffer_Write(MixMixRingBuffer* rb, const float* data, uint32_t frameCount) {
    uint32_t capacity = rb->frameCapacity;
    uint32_t channels = rb->channelCount;
    uint32_t wh = rb->writeHead;

    for (uint32_t f = 0; f < frameCount; f++) {
        uint32_t ringIdx = ((wh + f) % capacity) * channels;
        uint32_t srcIdx = f * channels;
        for (uint32_t c = 0; c < channels; c++) {
            rb->buffer[ringIdx + c] = data[srcIdx + c];
        }
    }

    __sync_synchronize();
    rb->writeHead = (wh + frameCount) % capacity;
}

uint32_t MixMixRingBuffer_Read(MixMixRingBuffer* rb, float* dest,
                                uint32_t frameCount, uint32_t* readHead) {
    uint32_t wh = rb->writeHead;
    __sync_synchronize();

    uint32_t rh = *readHead;
    uint32_t capacity = rb->frameCapacity;
    uint32_t channels = rb->channelCount;

    // Calculate available frames
    uint32_t available;
    if (wh >= rh) {
        available = wh - rh;
    } else {
        available = capacity - rh + wh;
    }

    if (available > frameCount) {
        available = frameCount;
    }

    for (uint32_t f = 0; f < available; f++) {
        uint32_t ringIdx = ((rh + f) % capacity) * channels;
        uint32_t dstIdx = f * channels;
        for (uint32_t c = 0; c < channels; c++) {
            dest[dstIdx + c] = rb->buffer[ringIdx + c];
        }
    }

    *readHead = (rh + available) % capacity;
    return available;
}
