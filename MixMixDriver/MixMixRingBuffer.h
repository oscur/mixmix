#ifndef MixMixRingBuffer_h
#define MixMixRingBuffer_h

#include <stdint.h>

typedef struct {
    float*              buffer;         // interleaved samples
    uint32_t            frameCapacity;  // total frames
    uint32_t            channelCount;
    volatile uint32_t   writeHead;      // frames written (wraps at frameCapacity)
} MixMixRingBuffer;

// Initialize with pre-allocated storage (no dynamic alloc in IO path)
void MixMixRingBuffer_Init(MixMixRingBuffer* rb, float* storage,
                            uint32_t frameCapacity, uint32_t channels);

// Write frames into ring buffer (called from IO thread -- no allocations)
void MixMixRingBuffer_Write(MixMixRingBuffer* rb, const float* data, uint32_t frameCount);

// Read frames from ring buffer (called from non-RT thread)
// Returns number of frames actually read.
// readHead is caller-maintained and updated on return.
uint32_t MixMixRingBuffer_Read(MixMixRingBuffer* rb, float* dest,
                                uint32_t frameCount, uint32_t* readHead);

#endif /* MixMixRingBuffer_h */
