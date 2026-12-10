/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * AudioRender.c - the producer-side PCM conversion and the real-time render
 * leaf (plan 12-04-02; AUD-04, HOST-05; T-12-10, T-12-11).
 *
 * The producer validates the public sink counters, decodes the documented
 * little-endian unsigned stereo samples, removes the DC component with a
 * bounded per-channel first-order high-pass and pushes into a fixed
 * 8192-frame power-of-two ring. The device callback calls only DSAudioRender,
 * which copies ready frames or zero-fills the missing portion. The callback
 * performs no lock, wait, allocation, Objective-C message, file I/O or
 * emulator call. All counters are reported from outside the callback.
 *
 * Evidence is E0 repeatability for the software path. A successful render
 * says nothing about speakers, pitch, an analog output or hardware timing.
 */
#include "AudioRender.h"

#include <math.h>
#include <stddef.h>
#include <string.h>
#include <unistd.h>

#define DS_AUDIO_RING_MASK ((uint32_t)(DSHostAudioRingFrames - 1))
#define DS_AUDIO_PCM_MCLK_PER_FRAME 192u
#define DS_AUDIO_PCM_FRAME_BYTES 8u
#define DS_AUDIO_PCM_MAX_AMPLITUDE 6094848.0f
#define DS_AUDIO_HIGHPASS_A ((float)(1.0 - (2.0 * 3.14159265358979323846 * DSHostAudioHighPassCutoffHz) / DSHostAudioSampleRateHz))

static uint32_t ds_audio_u32(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8u) | ((uint32_t)bytes[2] << 16u) | ((uint32_t)bytes[3] << 24u);
}

static uint64_t ds_audio_ceil_div(uint64_t value, uint64_t divisor)
{
    return value / divisor + (value % divisor != 0u ? 1u : 0u);
}

static float ds_audio_normalize(uint32_t sample)
{
    return (float)sample / DS_AUDIO_PCM_MAX_AMPLITUDE;
}

static float ds_audio_high_pass(DSAudioRing *ring, uint32_t channel, float x)
{
    float y = DS_AUDIO_HIGHPASS_A * (ring->highPassY1[channel] + x - ring->highPassX1[channel]);

    ring->highPassX1[channel] = x;
    if (!isfinite(y)) {
        y = 0.0f;
    }
    if (y > 1.0f) {
        y = 1.0f;
    }
    if (y < -1.0f) {
        y = -1.0f;
    }
    ring->highPassY1[channel] = y;
    return y;
}

double DSAudioSampleRate(void)
{
    return DSHostAudioSampleRateHz;
}

BOOL DSAudioRingLockFree(const DSAudioRing *ring)
{
    if (ring == NULL) {
        return NO;
    }
    return atomic_is_lock_free(&ring->readCursor) && atomic_is_lock_free(&ring->writeCursor) &&
                   atomic_is_lock_free(&ring->generation) && atomic_is_lock_free(&ring->inFlight) &&
                   atomic_is_lock_free(&ring->callbacks) && atomic_is_lock_free(&ring->consumedFrames) &&
                   atomic_is_lock_free(&ring->underflowFrames) && atomic_is_lock_free(&ring->overflowFrames) &&
                   atomic_is_lock_free(&ring->coreLostFrames)
               ? YES
               : NO;
}

void DSAudioRingReset(DSAudioRing *ring, uint32_t generation)
{
    if (ring == NULL) {
        return;
    }
    atomic_store_explicit(&ring->readCursor, 0u, memory_order_relaxed);
    atomic_store_explicit(&ring->writeCursor, 0u, memory_order_relaxed);
    atomic_store_explicit(&ring->inFlight, 0u, memory_order_relaxed);
    atomic_store_explicit(&ring->callbacks, 0u, memory_order_relaxed);
    atomic_store_explicit(&ring->consumedFrames, 0u, memory_order_relaxed);
    atomic_store_explicit(&ring->underflowFrames, 0u, memory_order_relaxed);
    atomic_store_explicit(&ring->overflowFrames, 0u, memory_order_relaxed);
    atomic_store_explicit(&ring->coreLostFrames, 0u, memory_order_relaxed);
    atomic_store_explicit(&ring->staleCallbacks, 0u, memory_order_relaxed);
    ring->highPassX1[0] = 0.0f;
    ring->highPassX1[1] = 0.0f;
    ring->highPassY1[0] = 0.0f;
    ring->highPassY1[1] = 0.0f;
    ring->quiesceTimedOut = 0u;
    atomic_store_explicit(&ring->generation, generation, memory_order_release);
}

void DSAudioRingStop(DSAudioRing *ring)
{
    uint32_t expected;
    uint32_t tick;

    if (ring == NULL) {
        return;
    }
    expected = atomic_load_explicit(&ring->generation, memory_order_acquire);
    atomic_store_explicit(&ring->generation, expected + 1u, memory_order_release);
    for (tick = 0u; tick < 1000u; tick++) {
        if (atomic_load_explicit(&ring->inFlight, memory_order_acquire) == 0u) {
            break;
        }
        usleep(1000u);
    }
    if (atomic_load_explicit(&ring->inFlight, memory_order_acquire) != 0u) {
        ring->quiesceTimedOut = 1u;
        return;
    }
    atomic_store_explicit(&ring->readCursor, 0u, memory_order_relaxed);
    atomic_store_explicit(&ring->writeCursor, 0u, memory_order_relaxed);
    ring->highPassX1[0] = 0.0f;
    ring->highPassX1[1] = 0.0f;
    ring->highPassY1[0] = 0.0f;
    ring->highPassY1[1] = 0.0f;
}

int DSAudioPushPCM(DSAudioRing *ring, const uint8_t *bytes, uint64_t byteCount, uint32_t count, uint32_t lost,
                   uint64_t seq, uint64_t first, uint64_t startMclk, uint64_t endMclk, uint32_t *accepted)
{
    uint64_t startFirst;
    uint64_t endFirst;
    uint32_t writeCursor;
    uint32_t readCursor;
    uint32_t used;
    uint32_t available;
    uint32_t take;
    uint32_t i;

    if (accepted == NULL) {
        return 0;
    }
    *accepted = 0u;
    if (ring == NULL || count > (uint32_t)DSHostPCMFrames) {
        return 0;
    }
    if (byteCount != (uint64_t)count * (uint64_t)DS_AUDIO_PCM_FRAME_BYTES) {
        return 0;
    }
    if (seq != (uint64_t)count + (uint64_t)lost) {
        return 0;
    }
    if (endMclk < startMclk) {
        return 0;
    }
    startFirst = ds_audio_ceil_div(startMclk, (uint64_t)DS_AUDIO_PCM_MCLK_PER_FRAME);
    endFirst = ds_audio_ceil_div(endMclk, (uint64_t)DS_AUDIO_PCM_MCLK_PER_FRAME);
    if (first != startFirst || seq != endFirst - startFirst) {
        return 0;
    }
    if (count != 0u && bytes == NULL) {
        return 0;
    }
    atomic_fetch_add_explicit(&ring->coreLostFrames, (uint64_t)lost, memory_order_relaxed);
    writeCursor = atomic_load_explicit(&ring->writeCursor, memory_order_relaxed);
    readCursor = atomic_load_explicit(&ring->readCursor, memory_order_acquire);
    used = writeCursor - readCursor;
    available = used < (uint32_t)DSHostAudioRingFrames ? (uint32_t)DSHostAudioRingFrames - used : 0u;
    take = count < available ? count : available;
    for (i = 0u; i < take; i++) {
        uint32_t slot = (writeCursor + i) & DS_AUDIO_RING_MASK;
        float left = ds_audio_normalize(ds_audio_u32(bytes + (size_t)i * (size_t)DS_AUDIO_PCM_FRAME_BYTES));
        float right = ds_audio_normalize(ds_audio_u32(bytes + (size_t)i * (size_t)DS_AUDIO_PCM_FRAME_BYTES + 4u));

        ring->stereo[slot][0] = ds_audio_high_pass(ring, 0u, left);
        ring->stereo[slot][1] = ds_audio_high_pass(ring, 1u, right);
    }
    atomic_store_explicit(&ring->writeCursor, writeCursor + take, memory_order_release);
    if (take < count) {
        atomic_fetch_add_explicit(&ring->overflowFrames, (uint64_t)(count - take), memory_order_relaxed);
    }
    *accepted = take;
    return 1;
}

/* DS_AUDIO_RENDER_LEAF_BEGIN */
static void ds_audio_silence(AudioBufferList *outputData)
{
    UInt32 bufferIndex;

    if (outputData == NULL) {
        return;
    }
    for (bufferIndex = 0u; bufferIndex < outputData->mNumberBuffers; bufferIndex++) {
        AudioBuffer *buffer = &outputData->mBuffers[bufferIndex];

        if (buffer->mData != NULL) {
            memset(buffer->mData, 0, buffer->mDataByteSize);
        }
    }
}

OSStatus DSAudioRender(void *context, BOOL *isSilence, UInt32 frameCount, AudioBufferList *outputData)
{
    DSAudioRenderContext *render = (DSAudioRenderContext *)context;
    DSAudioRing *ring;
    uint32_t readCursor;
    uint32_t writeCursor;
    uint32_t available;
    uint32_t supplied;
    uint32_t frame;
    UInt32 bufferIndex;
    UInt32 writableBuffers;

    if (isSilence != NULL) {
        *isSilence = YES;
    }
    if (render == NULL || render->ring == NULL) {
        ds_audio_silence(outputData);
        return noErr;
    }
    ring = render->ring;
    atomic_fetch_add_explicit(&ring->inFlight, 1u, memory_order_relaxed);
    if (atomic_load_explicit(&ring->generation, memory_order_acquire) != render->generation) {
        ds_audio_silence(outputData);
        atomic_fetch_add_explicit(&ring->staleCallbacks, 1u, memory_order_relaxed);
        atomic_fetch_sub_explicit(&ring->inFlight, 1u, memory_order_release);
        return noErr;
    }
    atomic_fetch_add_explicit(&ring->callbacks, 1u, memory_order_relaxed);
    if (outputData == NULL || outputData->mNumberBuffers == 0u || frameCount > (UInt32)DSHostAudioMaxRenderFrames) {
        ds_audio_silence(outputData);
        atomic_fetch_add_explicit(&ring->underflowFrames, (uint64_t)frameCount, memory_order_relaxed);
        atomic_fetch_sub_explicit(&ring->inFlight, 1u, memory_order_release);
        return noErr;
    }
    readCursor = atomic_load_explicit(&ring->readCursor, memory_order_relaxed);
    writeCursor = atomic_load_explicit(&ring->writeCursor, memory_order_acquire);
    available = writeCursor - readCursor;
    supplied = available < frameCount ? available : frameCount;
    writableBuffers = 0u;
    for (bufferIndex = 0u; bufferIndex < outputData->mNumberBuffers; bufferIndex++) {
        AudioBuffer *buffer = &outputData->mBuffers[bufferIndex];
        uint32_t channels = buffer->mNumberChannels;
        float *samples = (float *)buffer->mData;
        size_t needed;

        if (samples == NULL || channels == 0u || channels > (uint32_t)DSHostAudioMaxChannels ||
            (size_t)frameCount > SIZE_MAX / sizeof(float) / (size_t)channels) {
            if (samples != NULL) {
                memset(samples, 0, buffer->mDataByteSize);
            }
            continue;
        }
        needed = (size_t)frameCount * sizeof(float) * (size_t)channels;
        if ((size_t)buffer->mDataByteSize < needed) {
            memset(samples, 0, buffer->mDataByteSize);
            continue;
        }
        /* A non-interleaved buffer list assumes one channel per buffer. A buffer
         * that declares any other channel count cannot map onto the stereo ring,
         * so zero it and continue rather than write a presumed single sample. */
        if (outputData->mNumberBuffers != 1u && channels != 1u) {
            memset(samples, 0, buffer->mDataByteSize);
            continue;
        }
        writableBuffers++;
        for (frame = 0u; frame < frameCount; frame++) {
            float left = 0.0f;
            float right = 0.0f;

            if (frame < supplied) {
                uint32_t slot = (readCursor + frame) & DS_AUDIO_RING_MASK;

                left = ring->stereo[slot][0];
                right = ring->stereo[slot][1];
            }
            if (outputData->mNumberBuffers == 1u && channels >= 2u) {
                uint32_t channel;

                samples[(size_t)frame * (size_t)channels] = left;
                samples[(size_t)frame * (size_t)channels + 1u] = right;
                for (channel = 2u; channel < channels; channel++) {
                    samples[(size_t)frame * (size_t)channels + (size_t)channel] = 0.0f;
                }
            } else {
                samples[frame] = bufferIndex == 0u ? left : (bufferIndex == 1u ? right : 0.0f);
            }
        }
    }
    if (writableBuffers == 0u) {
        /* No buffer could accept this request. For example, every buffer of a
         * multi-buffer list was rejected by the channel guard. The frames were
         * zero-filled, not delivered, so count the whole run as an underflow and
         * consume nothing rather than advancing the read cursor. The real
         * two-buffer single-channel layout always has writable buffers. */
        atomic_fetch_add_explicit(&ring->underflowFrames, (uint64_t)frameCount, memory_order_relaxed);
        atomic_fetch_sub_explicit(&ring->inFlight, 1u, memory_order_release);
        return noErr;
    }
    atomic_store_explicit(&ring->readCursor, readCursor + supplied, memory_order_release);
    atomic_fetch_add_explicit(&ring->consumedFrames, (uint64_t)supplied, memory_order_relaxed);
    if (supplied < frameCount) {
        atomic_fetch_add_explicit(&ring->underflowFrames, (uint64_t)(frameCount - supplied), memory_order_relaxed);
    }
    if (supplied != 0u && isSilence != NULL) {
        *isSilence = NO;
    }
    atomic_fetch_sub_explicit(&ring->inFlight, 1u, memory_order_release);
    return noErr;
}
/* DS_AUDIO_RENDER_LEAF_END */
