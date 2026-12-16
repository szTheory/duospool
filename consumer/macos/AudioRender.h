/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * AudioRender.h - the C-only boundary shared by the Objective-C host and the
 * real-time render leaf (plan 12-04-02; AUD-04, HOST-05; T-12-10, T-12-11).
 *
 * The producer validates and converts PCM outside the device callback. The
 * callback-side leaf copies ready frames or zero-fills missing output and does
 * no lock, wait, allocation, Objective-C message, file I/O or emulator call.
 */
#ifndef DS_AUDIO_RENDER_H
#define DS_AUDIO_RENDER_H

#include <CoreAudio/CoreAudioTypes.h>
#include <objc/objc.h>

#include <stdatomic.h>
#include <stdint.h>

#if defined(DS_HOST_PROOF)
#include <stddef.h>

enum {
    DSAudioProofProducerCapacity = 8192,
    DSAudioProofCallbackCapacity = 1024,
    DSAudioProofAccepted = 1,
    DSAudioProofRefused = 2,
    DSAudioProofRender = 1,
    DSAudioProofStale = 2,
    DSAudioProofEarlyReject = 3,
    DSAudioProofNoWritableBuffer = 4,
    DSAudioProofReasonNone = 0,
    DSAudioProofReasonNullArgument = 1,
    DSAudioProofReasonFrameLimit = 2,
    DSAudioProofReasonByteCount = 3,
    DSAudioProofReasonSequence = 4,
    DSAudioProofReasonMclkRange = 5,
    DSAudioProofReasonPcmGrid = 6,
    DSAudioProofReasonNullPCM = 7,
    DSAudioProofReasonStaleGeneration = 8,
    DSAudioProofReasonInvalidOutput = 9,
    DSAudioProofReasonNoWritable = 10,
    DSAudioProofReasonOversize = 11,
    DSAudioProofReasonInvalidList = 12
};

typedef struct DSAudioProofProducerPayload {
    uint64_t sequence;
    uint64_t generation;
    uint64_t sourceSequence;
    uint64_t firstPCMIndex;
    uint64_t startMclk;
    uint64_t endMclk;
    uint64_t produced;
    uint64_t sinkLoss;
    uint64_t accepted;
    uint64_t overflow;
    uint64_t storeBegin;
    uint64_t storeEnd;
    uint32_t kind;
    uint32_t reason;
    uint32_t hasCursorSnapshot;
    uint32_t readCursor;
    uint32_t writeBefore;
    uint32_t writeAfter;
} DSAudioProofProducerPayload;

typedef struct DSAudioProofProducerSlot {
    _Atomic uint32_t published;
    DSAudioProofProducerPayload value;
} DSAudioProofProducerSlot;

typedef struct DSAudioProofCallbackPayload {
    uint64_t sequence;
    uint64_t halTimestamp;
    uint64_t acquireBegin;
    uint64_t acquireEnd;
    uint32_t contextGeneration;
    uint32_t observedGeneration;
    uint32_t requested;
    uint32_t supplied;
    uint32_t validZeroFilled;
    uint32_t readBefore;
    uint32_t writeObserved;
    uint32_t readAfter;
    uint32_t kind;
    uint32_t reason;
    uint32_t hasCursorSnapshot;
    uint32_t halTimestampValid;
} DSAudioProofCallbackPayload;

typedef struct DSAudioProofCallbackSlot {
    _Atomic uint32_t published;
    DSAudioProofCallbackPayload value;
} DSAudioProofCallbackSlot;

typedef struct DSAudioProofTrace {
    _Atomic uint32_t producerReserved;
    _Atomic uint32_t callbackReserved;
    _Atomic uint32_t saturated;
    uint32_t producerCapacity;
    uint32_t callbackCapacity;
    DSAudioProofProducerSlot producers[DSAudioProofProducerCapacity];
    DSAudioProofCallbackSlot callbacks[DSAudioProofCallbackCapacity];
} DSAudioProofTrace;

BOOL DSAudioProofTraceInit(DSAudioProofTrace *trace, uint32_t producerCapacity, uint32_t callbackCapacity);
BOOL DSAudioProofTraceReady(const DSAudioProofTrace *trace);
#endif

enum {
    DSHostPCMFrames = 192,
    DSHostAudioRingFrames = 8192,
    DSHostAudioMaxRenderFrames = 65536,
    DSHostAudioMaxChannels = 32
};

/* Presentation policy, not a hardware claim: the documented core sample grid
 * is one 8-byte stereo frame every 192 master clocks of the 21,477,270 Hz
 * master clock. */
#define DSHostAudioHighPassCutoffHz 20.0
#define DSHostAudioSampleRateHz (21477270.0 / 192.0)

typedef struct DSAudioRing {
    float stereo[DSHostAudioRingFrames][2];
    _Atomic uint32_t readCursor;
    _Atomic uint32_t writeCursor;
    _Atomic uint32_t generation;
    _Atomic uint32_t inFlight;
    _Atomic uint64_t callbacks;
    _Atomic uint64_t consumedFrames;
    _Atomic uint64_t underflowFrames;
    _Atomic uint64_t overflowFrames;
    _Atomic uint64_t coreLostFrames;
    /* A callback that observed a stopped generation: it wrote silence and must
     * never publish into a live session (plan 12-05-01; T-12-12). */
    _Atomic uint64_t staleCallbacks;
    float highPassX1[2];
    float highPassY1[2];
    uint32_t quiesceTimedOut;
#if defined(DS_HOST_PROOF)
    DSAudioProofTrace *proofTrace;
#endif
} DSAudioRing;

typedef struct DSAudioRenderContext {
    DSAudioRing *ring;
    uint32_t generation;
} DSAudioRenderContext;

double DSAudioSampleRate(void);
BOOL DSAudioRingLockFree(const DSAudioRing *ring);
void DSAudioRingReset(DSAudioRing *ring, uint32_t generation);
/* Quiesce any in-flight leaf, then clear cursors and filter state. */
void DSAudioRingStop(DSAudioRing *ring);
/* Validate the PCM sink counters, then decode, high-pass and push. Returns 1
 * when the counters are valid (accepted may be smaller than count on ring
 * overflow) and 0 for a typed counter refusal, which writes nothing. */
int DSAudioPushPCM(DSAudioRing *ring, const uint8_t *bytes, uint64_t byteCount, uint32_t count, uint32_t lost,
                   uint64_t seq, uint64_t first, uint64_t startMclk, uint64_t endMclk, uint32_t *accepted);
/* The pure real-time leaf. No lock, wait, allocation, Objective-C message,
 * file I/O or emulator call. */
OSStatus DSAudioRender(void *context, BOOL *isSilence, UInt32 frameCount, AudioBufferList *outputData);
OSStatus DSAudioRenderObserved(void *context, BOOL *isSilence, UInt32 frameCount, AudioBufferList *outputData,
                               uint32_t halTimestampValid, uint64_t halTimestamp);

#endif
