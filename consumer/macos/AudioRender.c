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

#if defined(DS_HOST_PROOF)
#include <mach/mach_time.h>
#endif

#define DS_AUDIO_RING_MASK ((uint32_t)(DSHostAudioRingFrames - 1))
#define DS_AUDIO_PCM_MCLK_PER_FRAME 192u
#define DS_AUDIO_PCM_FRAME_BYTES 8u
#define DS_AUDIO_PCM_MAX_AMPLITUDE 6094848.0f
#define DS_AUDIO_HIGHPASS_A ((float)(1.0 - (2.0 * 3.14159265358979323846 * DSHostAudioHighPassCutoffHz) / DSHostAudioSampleRateHz))

#if defined(DS_HOST_PROOF)
static uint32_t ds_audio_trace_reserve(_Atomic uint32_t *reserved, uint32_t capacity);

BOOL DSAudioProofTraceInit(DSAudioProofTrace *trace, uint32_t producerCapacity, uint32_t callbackCapacity)
{
    uint32_t i;

    if (trace == NULL || producerCapacity == 0u || producerCapacity > (uint32_t)DSAudioProofProducerCapacity ||
        callbackCapacity == 0u || callbackCapacity > (uint32_t)DSAudioProofCallbackCapacity) {
        return NO;
    }
    memset(trace, 0, sizeof(*trace));
    atomic_init(&trace->producerReserved, 0u);
    atomic_init(&trace->callbackReserved, 0u);
    atomic_init(&trace->saturated, 0u);
    trace->producerCapacity = producerCapacity;
    trace->callbackCapacity = callbackCapacity;
    if (!atomic_is_lock_free(&trace->producerReserved) || !atomic_is_lock_free(&trace->callbackReserved) ||
        !atomic_is_lock_free(&trace->saturated)) {
        return NO;
    }
    for (i = 0u; i < (uint32_t)DSAudioProofProducerCapacity; i++) {
        atomic_init(&trace->producers[i].published, 0u);
        if (i < producerCapacity && !atomic_is_lock_free(&trace->producers[i].published)) {
            return NO;
        }
    }
    for (i = 0u; i < (uint32_t)DSAudioProofCallbackCapacity; i++) {
        atomic_init(&trace->callbacks[i].published, 0u);
        if (i < callbackCapacity && !atomic_is_lock_free(&trace->callbacks[i].published)) {
            return NO;
        }
    }
    return YES;
}

BOOL DSAudioProofTraceReady(const DSAudioProofTrace *trace)
{
    uint32_t producerCount;
    uint32_t callbackCount;
    uint32_t i;

    if (trace == NULL || atomic_load_explicit(&trace->saturated, memory_order_acquire) != 0u) {
        return NO;
    }
    producerCount = atomic_load_explicit(&trace->producerReserved, memory_order_acquire);
    callbackCount = atomic_load_explicit(&trace->callbackReserved, memory_order_acquire);
    if (producerCount > trace->producerCapacity || callbackCount > trace->callbackCapacity) {
        return NO;
    }
    for (i = 0u; i < producerCount; i++) {
        if (atomic_load_explicit(&trace->producers[i].published, memory_order_acquire) != 1u) {
            return NO;
        }
    }
    for (i = 0u; i < callbackCount; i++) {
        if (atomic_load_explicit(&trace->callbacks[i].published, memory_order_acquire) != 1u) {
            return NO;
        }
    }
    return YES;
}

static void ds_audio_trace_push(DSAudioRing *ring, const DSAudioProofProducerPayload *value)
{
    DSAudioProofTrace *trace;
    uint32_t index;

    if (ring == NULL || ring->proofTrace == NULL || value == NULL) {
        return;
    }
    trace = ring->proofTrace;
    index = ds_audio_trace_reserve(&trace->producerReserved, trace->producerCapacity);
    if (index == UINT32_MAX) {
        atomic_store_explicit(&trace->saturated, 1u, memory_order_release);
        return;
    }
    trace->producers[index].value = *value;
    trace->producers[index].value.sequence = (uint64_t)index + 1u;
    atomic_store_explicit(&trace->producers[index].published, 1u, memory_order_release);
}

static void ds_audio_trace_push_refusal(DSAudioRing *ring, uint32_t reason, uint64_t seq, uint64_t first,
                                        uint64_t startMclk, uint64_t endMclk)
{
    DSAudioProofProducerPayload value = {0};

    value.kind = (uint32_t)DSAudioProofRefused;
    value.reason = reason;
    value.generation = ring == NULL ? 0u : (uint64_t)atomic_load_explicit(&ring->generation, memory_order_acquire);
    value.sourceSequence = seq;
    value.firstPCMIndex = first;
    value.startMclk = startMclk;
    value.endMclk = endMclk;
    ds_audio_trace_push(ring, &value);
}
#endif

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
    if (atomic_is_lock_free(&ring->readCursor) == 0 || atomic_is_lock_free(&ring->writeCursor) == 0 ||
        atomic_is_lock_free(&ring->generation) == 0 || atomic_is_lock_free(&ring->inFlight) == 0 ||
        atomic_is_lock_free(&ring->callbacks) == 0 || atomic_is_lock_free(&ring->consumedFrames) == 0 ||
        atomic_is_lock_free(&ring->underflowFrames) == 0 || atomic_is_lock_free(&ring->overflowFrames) == 0 ||
        atomic_is_lock_free(&ring->coreLostFrames) == 0 || atomic_is_lock_free(&ring->staleCallbacks) == 0) {
        return NO;
    }
#if defined(DS_HOST_PROOF)
    if (ring->proofTrace != NULL &&
        (!atomic_is_lock_free(&ring->proofTrace->producerReserved) ||
         !atomic_is_lock_free(&ring->proofTrace->callbackReserved) || !atomic_is_lock_free(&ring->proofTrace->saturated) ||
         !atomic_is_lock_free(&ring->proofTrace->producers[0].published) ||
         !atomic_is_lock_free(&ring->proofTrace->callbacks[0].published))) {
        return NO;
    }
#endif
    return YES;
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
#if defined(DS_HOST_PROOF)
    DSAudioProofTrace *proofTrace;
    uint64_t storeBegin = 0u;
    uint64_t storeEnd = 0u;
#endif

    if (accepted == NULL) {
#if defined(DS_HOST_PROOF)
        ds_audio_trace_push_refusal(ring, (uint32_t)DSAudioProofReasonNullArgument, seq, first, startMclk,
                                    endMclk);
#endif
        return 0;
    }
    *accepted = 0u;
    if (ring == NULL || count > (uint32_t)DSHostPCMFrames) {
#if defined(DS_HOST_PROOF)
        ds_audio_trace_push_refusal(ring, ring == NULL ? (uint32_t)DSAudioProofReasonNullArgument
                                                       : (uint32_t)DSAudioProofReasonFrameLimit,
                                    seq, first, startMclk, endMclk);
#endif
        return 0;
    }
    if (byteCount != (uint64_t)count * (uint64_t)DS_AUDIO_PCM_FRAME_BYTES) {
#if defined(DS_HOST_PROOF)
        ds_audio_trace_push_refusal(ring, (uint32_t)DSAudioProofReasonByteCount, seq, first, startMclk,
                                    endMclk);
#endif
        return 0;
    }
    if (seq != (uint64_t)count + (uint64_t)lost) {
#if defined(DS_HOST_PROOF)
        ds_audio_trace_push_refusal(ring, (uint32_t)DSAudioProofReasonSequence, seq, first, startMclk,
                                    endMclk);
#endif
        return 0;
    }
    if (endMclk < startMclk) {
#if defined(DS_HOST_PROOF)
        ds_audio_trace_push_refusal(ring, (uint32_t)DSAudioProofReasonMclkRange, seq, first, startMclk,
                                    endMclk);
#endif
        return 0;
    }
    startFirst = ds_audio_ceil_div(startMclk, (uint64_t)DS_AUDIO_PCM_MCLK_PER_FRAME);
    endFirst = ds_audio_ceil_div(endMclk, (uint64_t)DS_AUDIO_PCM_MCLK_PER_FRAME);
    if (first != startFirst || seq != endFirst - startFirst) {
#if defined(DS_HOST_PROOF)
        ds_audio_trace_push_refusal(ring, (uint32_t)DSAudioProofReasonPcmGrid, seq, first, startMclk,
                                    endMclk);
#endif
        return 0;
    }
    if (count != 0u && bytes == NULL) {
#if defined(DS_HOST_PROOF)
        ds_audio_trace_push_refusal(ring, (uint32_t)DSAudioProofReasonNullPCM, seq, first, startMclk,
                                    endMclk);
#endif
        return 0;
    }
#if defined(DS_HOST_PROOF)
    proofTrace = ring->proofTrace;
#endif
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
#if defined(DS_HOST_PROOF)
    if (proofTrace != NULL) storeBegin = mach_absolute_time();
#endif
    atomic_store_explicit(&ring->writeCursor, writeCursor + take, memory_order_release);
#if defined(DS_HOST_PROOF)
    if (proofTrace != NULL) storeEnd = mach_absolute_time();
#endif
    if (take < count) {
        atomic_fetch_add_explicit(&ring->overflowFrames, (uint64_t)(count - take), memory_order_relaxed);
    }
    *accepted = take;
#if defined(DS_HOST_PROOF)
    if (proofTrace != NULL) {
        DSAudioProofProducerPayload value = {0};
        value.generation = (uint64_t)atomic_load_explicit(&ring->generation, memory_order_acquire);
        value.sourceSequence = seq;
        value.firstPCMIndex = first;
        value.startMclk = startMclk;
        value.endMclk = endMclk;
        value.produced = (uint64_t)count + (uint64_t)lost;
        value.sinkLoss = (uint64_t)lost;
        value.accepted = (uint64_t)take;
        value.overflow = (uint64_t)(count - take);
        value.storeBegin = storeBegin;
        value.storeEnd = storeEnd;
        value.kind = (uint32_t)DSAudioProofAccepted;
        value.reason = (uint32_t)DSAudioProofReasonNone;
        value.readCursor = readCursor;
        value.writeBefore = writeCursor;
        value.writeAfter = writeCursor + take;
        value.hasCursorSnapshot = 1u;
        ds_audio_trace_push(ring, &value);
    }
#endif
    return 1;
}

/* DS_AUDIO_RENDER_LEAF_BEGIN */
#if defined(DS_HOST_PROOF)
static uint32_t ds_audio_trace_reserve(_Atomic uint32_t *reserved, uint32_t capacity)
{
    uint32_t current = atomic_load_explicit(reserved, memory_order_relaxed);
    uint32_t attempts = 0u;

    while (current < capacity && attempts < 8u) {
        if (atomic_compare_exchange_weak_explicit(reserved, &current, current + 1u, memory_order_relaxed,
                                                  memory_order_relaxed)) {
            return current;
        }
        attempts++;
    }
    return UINT32_MAX;
}
#endif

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

OSStatus DSAudioRenderObserved(void *context, BOOL *isSilence, UInt32 frameCount, AudioBufferList *outputData,
                               uint32_t halTimestampValid, uint64_t halTimestamp)
{
#if !defined(DS_HOST_PROOF)
    (void)halTimestampValid;
    (void)halTimestamp;
#endif
    DSAudioRenderContext *render = (DSAudioRenderContext *)context;
    DSAudioRing *ring;
    uint32_t readCursor;
    uint32_t writeCursor;
    uint32_t available;
    uint32_t supplied;
    uint32_t frame;
    UInt32 bufferIndex;
    UInt32 writableBuffers;
#if defined(DS_HOST_PROOF)
    DSAudioProofTrace *proofTrace;
    DSAudioProofCallbackSlot *proofSlot = NULL;
    DSAudioProofCallbackPayload proof = {0};
#endif

    if (isSilence != NULL) {
        *isSilence = YES;
    }
    if (render == NULL || render->ring == NULL) {
        ds_audio_silence(outputData);
        return noErr;
    }
    ring = render->ring;
    atomic_fetch_add_explicit(&ring->inFlight, 1u, memory_order_relaxed);
#if defined(DS_HOST_PROOF)
    proofTrace = ring->proofTrace;
    if (proofTrace != NULL) {
        uint32_t proofIndex = ds_audio_trace_reserve(&proofTrace->callbackReserved, proofTrace->callbackCapacity);

        if (proofIndex == UINT32_MAX) {
            atomic_store_explicit(&proofTrace->saturated, 1u, memory_order_release);
        } else {
            proofSlot = &proofTrace->callbacks[proofIndex];
            proof.sequence = (uint64_t)proofIndex + 1u;
            proof.contextGeneration = render->generation;
            proof.requested = frameCount;
            proof.halTimestampValid = halTimestampValid != 0u ? 1u : 0u;
            proof.halTimestamp = halTimestampValid != 0u ? halTimestamp : 0u;
        }
    }
#endif
    {
        uint32_t observedGeneration = atomic_load_explicit(&ring->generation, memory_order_acquire);
#if defined(DS_HOST_PROOF)
        if (proofSlot != NULL) proof.observedGeneration = observedGeneration;
#endif
        if (observedGeneration != render->generation) {
#if defined(DS_HOST_PROOF)
            if (proofSlot != NULL) {
                proof.kind = (uint32_t)DSAudioProofStale;
                proof.reason = (uint32_t)DSAudioProofReasonStaleGeneration;
                proofSlot->value = proof;
                atomic_store_explicit(&proofSlot->published, 1u, memory_order_release);
            }
#endif
            ds_audio_silence(outputData);
            atomic_fetch_add_explicit(&ring->staleCallbacks, 1u, memory_order_relaxed);
            atomic_fetch_sub_explicit(&ring->inFlight, 1u, memory_order_release);
            return noErr;
        }
    }
    atomic_fetch_add_explicit(&ring->callbacks, 1u, memory_order_relaxed);
    if (outputData == NULL || outputData->mNumberBuffers == 0u || frameCount > (UInt32)DSHostAudioMaxRenderFrames) {
#if defined(DS_HOST_PROOF)
        if (proofSlot != NULL) {
            proof.kind = (uint32_t)DSAudioProofEarlyReject;
            proof.reason = frameCount > (UInt32)DSHostAudioMaxRenderFrames
                               ? (uint32_t)DSAudioProofReasonOversize
                               : (uint32_t)DSAudioProofReasonInvalidList;
            proofSlot->value = proof;
            atomic_store_explicit(&proofSlot->published, 1u, memory_order_release);
        }
#endif
        ds_audio_silence(outputData);
        atomic_fetch_add_explicit(&ring->underflowFrames, (uint64_t)frameCount, memory_order_relaxed);
        atomic_fetch_sub_explicit(&ring->inFlight, 1u, memory_order_release);
        return noErr;
    }
#if defined(DS_HOST_PROOF)
    if (proofTrace != NULL) proof.acquireBegin = mach_absolute_time();
#endif
    readCursor = atomic_load_explicit(&ring->readCursor, memory_order_relaxed);
    writeCursor = atomic_load_explicit(&ring->writeCursor, memory_order_acquire);
#if defined(DS_HOST_PROOF)
    if (proofTrace != NULL) proof.acquireEnd = mach_absolute_time();
    if (proofSlot != NULL) {
        proof.readBefore = readCursor;
        proof.writeObserved = writeCursor;
        proof.hasCursorSnapshot = 1u;
    }
#endif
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
#if defined(DS_HOST_PROOF)
        if (proofSlot != NULL) {
            proof.kind = (uint32_t)DSAudioProofNoWritableBuffer;
            proof.reason = (uint32_t)DSAudioProofReasonNoWritable;
            proof.readAfter = readCursor;
            proofSlot->value = proof;
            atomic_store_explicit(&proofSlot->published, 1u, memory_order_release);
        }
#endif
        atomic_fetch_add_explicit(&ring->underflowFrames, (uint64_t)frameCount, memory_order_relaxed);
        atomic_fetch_sub_explicit(&ring->inFlight, 1u, memory_order_release);
        return noErr;
    }
    atomic_store_explicit(&ring->readCursor, readCursor + supplied, memory_order_release);
#if defined(DS_HOST_PROOF)
    if (proofSlot != NULL) {
        proof.kind = (uint32_t)DSAudioProofRender;
        proof.reason = (uint32_t)DSAudioProofReasonNone;
        proof.supplied = supplied;
        proof.validZeroFilled = frameCount - supplied;
        proof.readAfter = readCursor + supplied;
        proofSlot->value = proof;
        atomic_store_explicit(&proofSlot->published, 1u, memory_order_release);
    }
#endif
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

OSStatus DSAudioRender(void *context, BOOL *isSilence, UInt32 frameCount, AudioBufferList *outputData)
{
    return DSAudioRenderObserved(context, isSilence, frameCount, outputData, 0u, 0u);
}
/* DS_AUDIO_RENDER_LEAF_END */
