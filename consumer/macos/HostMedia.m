/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
#import "PlayerHost.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

enum { DSVideoHeaderBytes = 64 };

static uint16_t ds_u16(const uint8_t *bytes)
{
    return (uint16_t)((uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8u));
}

static uint32_t ds_u32(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8u) | ((uint32_t)bytes[2] << 16u) | ((uint32_t)bytes[3] << 24u);
}

static uint64_t ds_u64(const uint8_t *bytes)
{
    return (uint64_t)ds_u32(bytes) | ((uint64_t)ds_u32(bytes + 4u) << 32u);
}

static void ds_color_rgba(uint16_t color, uint8_t *out)
{
    uint32_t red = ((uint32_t)color >> 6u) & 7u;
    uint32_t green = ((uint32_t)color >> 3u) & 7u;
    uint32_t blue = (uint32_t)color & 7u;

    out[0] = (uint8_t)((red * 255u + 3u) / 7u);
    out[1] = (uint8_t)((green * 255u + 3u) / 7u);
    out[2] = (uint8_t)((blue * 255u + 3u) / 7u);
    out[3] = UINT8_MAX;
}

BOOL DSFrameAssemblerInit(DSFrameAssembler *assembler)
{
    if (assembler == NULL) {
        return NO;
    }
    memset(assembler, 0, sizeof(*assembler));
    assembler->rgba = calloc((size_t)DSHostFrameMaxWidth * (size_t)DSHostFrameMaxLines, 4u);
    return assembler->rgba != NULL ? YES : NO;
}

void DSFrameAssemblerReset(DSFrameAssembler *assembler)
{
    if (assembler == NULL) {
        return;
    }
    if (assembler->rgba != NULL) {
        memset(assembler->rgba, 0, (size_t)DSHostFrameMaxWidth * (size_t)DSHostFrameMaxLines * 4u);
    }
    memset(assembler->rowWidths, 0, sizeof(assembler->rowWidths));
    assembler->frameNumber = 0u;
    assembler->originMclk = 0u;
    assembler->frameLines = 0u;
    assembler->nextLine = 0u;
    assembler->maxWidth = 0u;
    assembler->recordBytes = 0u;
    assembler->collecting = NO;
}

void DSFrameAssemblerDestroy(DSFrameAssembler *assembler)
{
    if (assembler == NULL) {
        return;
    }
    free(assembler->rgba);
    memset(assembler, 0, sizeof(*assembler));
}

void DSFrameSnapshotDestroy(DSFrameSnapshot *snapshot)
{
    if (snapshot == NULL) {
        return;
    }
    free(snapshot->pixels);
    memset(snapshot, 0, sizeof(*snapshot));
}

/* Decode only complete, ordered DSVR v1 frames. A malformed record discards the partial frame. */
int DSFrameAssemblerAppend(DSFrameAssembler *assembler, const uint8_t *bytes, size_t length, uint32_t count,
                           DSFrameSnapshot *snapshot)
{
    size_t offset = 0u;
    uint32_t seen = 0u;
    int published = 0;

    if (assembler == NULL || assembler->rgba == NULL || snapshot == NULL || (bytes == NULL && length != 0u)) {
        return -1;
    }
    memset(snapshot, 0, sizeof(*snapshot));
    if (length > (size_t)DSHostFrameAssemblerBytes) {
        DSFrameAssemblerReset(assembler);
        return -1;
    }
    while (offset < length) {
        const uint8_t *record;
        uint32_t frameNumber;
        uint16_t line;
        uint16_t frameLines;
        uint16_t recordBytes;
        uint16_t lineMclk;
        uint8_t divider;
        uint16_t activeX;
        uint16_t activeW;
        uint16_t border;
        uint32_t rowWidth;
        size_t payloadBytes;
        size_t expectedBytes;
        size_t x;

        if (length - offset < (size_t)DSVideoHeaderBytes) {
            DSFrameAssemblerReset(assembler);
            return -1;
        }
        record = bytes + offset;
        frameNumber = ds_u32(record + 8u);
        line = ds_u16(record + 12u);
        frameLines = ds_u16(record + 14u);
        recordBytes = ds_u16(record + 16u);
        lineMclk = ds_u16(record + 18u);
        divider = record[20];
        activeX = ds_u16(record + 22u);
        activeW = ds_u16(record + 24u);
        border = ds_u16(record + 26u);

        if (record[35] != 1u || ds_u64(record + 56u) != 0u || frameLines == 0u || frameLines > DSHostFrameMaxLines ||
            line >= frameLines || lineMclk == 0u || divider == 0u || divider > 4u || activeW > DSHostFrameMaxWidth) {
            DSFrameAssemblerReset(assembler);
            return -1;
        }
        rowWidth = (uint32_t)lineMclk / (uint32_t)divider;
        if (rowWidth > DSHostFrameMaxWidth || (uint32_t)activeX + (uint32_t)activeW > rowWidth) {
            DSFrameAssemblerReset(assembler);
            return -1;
        }
        payloadBytes = (4u * (size_t)activeW + 7u) & ~(size_t)7u;
        expectedBytes = (size_t)DSVideoHeaderBytes + payloadBytes;
        if ((size_t)recordBytes != expectedBytes || (recordBytes & 7u) != 0u || expectedBytes > length - offset) {
            DSFrameAssemblerReset(assembler);
            return -1;
        }
        offset += expectedBytes;
        seen++;

        if (line == 0u) {
            if (assembler->collecting != NO) {
                DSFrameAssemblerReset(assembler);
                return -1;
            }
            DSFrameAssemblerReset(assembler);
            assembler->collecting = YES;
            assembler->frameNumber = frameNumber;
            assembler->originMclk = ds_u64(record);
            assembler->frameLines = frameLines;
            assembler->nextLine = 0u;
            assembler->recordBytes = expectedBytes;
        }
        if (assembler->collecting == NO) {
            continue;
        }
        if (frameNumber != assembler->frameNumber || frameLines != assembler->frameLines || line != assembler->nextLine) {
            DSFrameAssemblerReset(assembler);
            return -1;
        }
        if (expectedBytes > (size_t)DSHostFrameAssemblerBytes - assembler->recordBytes) {
            DSFrameAssemblerReset(assembler);
            return -1;
        }

        assembler->rowWidths[line] = (uint16_t)rowWidth;
        if (rowWidth > assembler->maxWidth) {
            assembler->maxWidth = (uint16_t)rowWidth;
        }
        {
            uint8_t *row = assembler->rgba + ((size_t)line * (size_t)DSHostFrameMaxWidth * 4u);
            uint8_t borderRGBA[4];
            const uint8_t *indices = record + DSVideoHeaderBytes;
            const uint8_t *colors = indices + (size_t)activeW * 2u;

            ds_color_rgba(border, borderRGBA);
            for (x = 0u; x < (size_t)rowWidth; x++) {
                memcpy(row + x * 4u, borderRGBA, sizeof(borderRGBA));
            }
            for (x = 0u; x < (size_t)activeW; x++) {
                ds_color_rgba(ds_u16(colors + x * 2u), row + ((size_t)activeX + x) * 4u);
            }
        }
        assembler->nextLine++;
        if (assembler->nextLine == assembler->frameLines) {
            size_t pixelBytes;
            uint8_t *pixels;
            uint16_t row;

            pixelBytes = (size_t)assembler->maxWidth * (size_t)assembler->frameLines * 4u;
            pixels = malloc(pixelBytes);
            if (pixels == NULL) {
                DSFrameAssemblerReset(assembler);
                return -1;
            }
            for (row = 0u; row < assembler->frameLines; row++) {
                memcpy(pixels + (size_t)row * (size_t)assembler->maxWidth * 4u,
                       assembler->rgba + (size_t)row * (size_t)DSHostFrameMaxWidth * 4u,
                       (size_t)assembler->maxWidth * 4u);
                if (assembler->rowWidths[row] < assembler->maxWidth) {
                    memset(pixels + ((size_t)row * (size_t)assembler->maxWidth + assembler->rowWidths[row]) * 4u,
                           0, (size_t)(assembler->maxWidth - assembler->rowWidths[row]) * 4u);
                }
            }
            snapshot->pixels = pixels;
            snapshot->width = assembler->maxWidth;
            snapshot->height = assembler->frameLines;
            snapshot->frameNumber = assembler->frameNumber;
            snapshot->originMclk = assembler->originMclk;
            published = 1;
            assembler->collecting = NO;
            assembler->recordBytes = 0u;
        } else if (line != 0u) {
            assembler->recordBytes += expectedBytes;
        }
    }
    if (offset != length || seen != count) {
        DSFrameSnapshotDestroy(snapshot);
        DSFrameAssemblerReset(assembler);
        return -1;
    }
    return published;
}

static uint32_t ds_pcm_u32(const uint8_t *bytes)
{
    return ds_u32(bytes);
}

static float ds_pcm_float(uint32_t sample)
{
    float value = (float)sample / 6094848.0f;
    return value > 1.0f ? 1.0f : value;
}

static void ds_audio_push(DSAudioRing *ring, const uint8_t *bytes, uint32_t count)
{
    uint32_t writeCursor = atomic_load_explicit(&ring->writeCursor, memory_order_relaxed);
    uint32_t readCursor = atomic_load_explicit(&ring->readCursor, memory_order_acquire);
    uint32_t used = writeCursor - readCursor;
    uint32_t available = used < (uint32_t)DSHostAudioRingFrames ? (uint32_t)DSHostAudioRingFrames - used : 0u;
    uint32_t accepted = count < available ? count : available;
    uint32_t i;

    for (i = 0u; i < accepted; i++) {
        uint32_t slot = (writeCursor + i) % (uint32_t)DSHostAudioRingFrames;
        ring->stereo[slot][0] = ds_pcm_float(ds_pcm_u32(bytes + (size_t)i * 8u));
        ring->stereo[slot][1] = ds_pcm_float(ds_pcm_u32(bytes + (size_t)i * 8u + 4u));
    }
    atomic_store_explicit(&ring->writeCursor, writeCursor + accepted, memory_order_release);
    if (accepted < count) {
        atomic_fetch_add_explicit(&ring->overflowFrames, (uint64_t)(count - accepted), memory_order_relaxed);
    }
}

static OSStatus ds_audio_render(DSAudioRing *ring, BOOL *isSilence, AVAudioFrameCount frameCount, AudioBufferList *outputData)
{
    uint32_t readCursor;
    uint32_t writeCursor;
    uint32_t available;
    uint32_t supplied;
    uint32_t frame;
    UInt32 bufferIndex;

    atomic_fetch_add_explicit(&ring->callbacks, 1u, memory_order_relaxed);
    if (outputData == NULL || outputData->mNumberBuffers == 0u) {
        if (isSilence != NULL) {
            *isSilence = YES;
        }
        atomic_fetch_add_explicit(&ring->underflowFrames, frameCount, memory_order_relaxed);
        return noErr;
    }
    readCursor = atomic_load_explicit(&ring->readCursor, memory_order_relaxed);
    writeCursor = atomic_load_explicit(&ring->writeCursor, memory_order_acquire);
    available = writeCursor - readCursor;
    supplied = available < frameCount ? available : frameCount;
    if (isSilence != NULL) {
        *isSilence = supplied == 0u ? YES : NO;
    }
    for (bufferIndex = 0u; bufferIndex < outputData->mNumberBuffers; bufferIndex++) {
        AudioBuffer *buffer = &outputData->mBuffers[bufferIndex];
        uint32_t channels = buffer->mNumberChannels;
        float *samples = (float *)buffer->mData;

        if (samples == NULL || channels == 0u ||
            (size_t)buffer->mDataByteSize < (size_t)frameCount * sizeof(float) * (size_t)channels) {
            if (samples != NULL) {
                memset(samples, 0, buffer->mDataByteSize);
            }
            if (isSilence != NULL) {
                *isSilence = YES;
            }
            atomic_fetch_add_explicit(&ring->underflowFrames, frameCount, memory_order_relaxed);
            return noErr;
        }
        for (frame = 0u; frame < frameCount; frame++) {
            float left = 0.0f;
            float right = 0.0f;
            if (frame < supplied) {
                uint32_t slot = (readCursor + frame) % (uint32_t)DSHostAudioRingFrames;
                left = ring->stereo[slot][0];
                right = ring->stereo[slot][1];
            }
            if (outputData->mNumberBuffers == 1u && channels >= 2u) {
                samples[(size_t)frame * (size_t)channels] = left;
                samples[(size_t)frame * (size_t)channels + 1u] = right;
            } else {
                samples[frame] = bufferIndex == 0u ? left : right;
            }
        }
    }
    atomic_store_explicit(&ring->readCursor, readCursor + supplied, memory_order_release);
    if (supplied < frameCount) {
        atomic_fetch_add_explicit(&ring->underflowFrames, (uint64_t)(frameCount - supplied), memory_order_relaxed);
    }
    return noErr;
}

@implementation DSAudioOutput {
    DSAudioRing *_ring;
    AVAudioEngine *_engine;
    AVAudioSourceNode *_source;
    BOOL _started;
}

- (instancetype)init
{
    self = [super init];
    if (self != nil) {
        _ring = calloc(1u, sizeof(*_ring));
        if (_ring == NULL) {
            return nil;
        }
        atomic_init(&_ring->readCursor, 0u);
        atomic_init(&_ring->writeCursor, 0u);
        atomic_init(&_ring->callbacks, 0u);
        atomic_init(&_ring->underflowFrames, 0u);
        atomic_init(&_ring->overflowFrames, 0u);
    }
    return self;
}

- (BOOL)start:(NSString * _Nullable * _Nullable)error
{
    AVAudioFormat *format;
    AVAudioSourceNode *source;
    AVAudioEngine *engine;
    DSAudioRing *ring = _ring;

    NSAssert(NSThread.isMainThread, @"Audio graph changes stay on the AppKit thread");
    if (_started) {
        return YES;
    }
    format = [[AVAudioFormat alloc] initWithCommonFormat:AVAudioPCMFormatFloat32 sampleRate:(21477270.0 / 192.0)
                                                 channels:2 interleaved:NO];
    if (format == nil || ring == NULL) {
        if (error != NULL) {
            *error = @"Audio output could not start.";
        }
        return NO;
    }
    source = [[AVAudioSourceNode alloc] initWithFormat:format renderBlock:^OSStatus(BOOL *isSilence,
                                                                                    const AudioTimeStamp *timestamp,
                                                                                    AVAudioFrameCount frameCount,
                                                                                    AudioBufferList *outputData) {
        (void)timestamp;
        return ds_audio_render(ring, isSilence, frameCount, outputData);
    }];
    engine = [[AVAudioEngine alloc] init];
    [engine attachNode:source];
    [engine connect:source to:engine.mainMixerNode format:format];
    NSError *startError = nil;
    if (![engine startAndReturnError:&startError]) {
        [engine stop];
        [engine detachNode:source];
        if (error != NULL) {
            *error = @"Audio output could not start.";
        }
        return NO;
    }
    _source = source;
    _engine = engine;
    _started = YES;
    return YES;
}

- (void)stopAndClear
{
    uint32_t writeCursor;
    NSAssert(NSThread.isMainThread, @"Audio graph changes stay on the AppKit thread");
    if (_engine != nil) {
        [_engine stop];
        if (_source != nil) {
            [_engine disconnectNodeOutput:_source];
            [_engine detachNode:_source];
        }
    }
    _source = nil;
    _engine = nil;
    _started = NO;
    if (_ring != NULL) {
        writeCursor = atomic_load_explicit(&_ring->writeCursor, memory_order_acquire);
        atomic_store_explicit(&_ring->readCursor, writeCursor, memory_order_release);
    }
}

- (void)pushPCMBytes:(const uint8_t *)bytes frameCount:(uint32_t)count
{
    if (_ring == NULL || (bytes == NULL && count != 0u)) {
        return;
    }
    ds_audio_push(_ring, bytes, count);
}

- (uint64_t)callbackCount
{
    return _ring == NULL ? 0u : atomic_load_explicit(&_ring->callbacks, memory_order_relaxed);
}

- (uint64_t)underflowFrameCount
{
    return _ring == NULL ? 0u : atomic_load_explicit(&_ring->underflowFrames, memory_order_relaxed);
}

- (uint64_t)overflowFrameCount
{
    return _ring == NULL ? 0u : atomic_load_explicit(&_ring->overflowFrames, memory_order_relaxed);
}

- (uint32_t)queuedFrameCount
{
    uint32_t readCursor;
    uint32_t writeCursor;
    if (_ring == NULL) {
        return 0u;
    }
    readCursor = atomic_load_explicit(&_ring->readCursor, memory_order_acquire);
    writeCursor = atomic_load_explicit(&_ring->writeCursor, memory_order_acquire);
    return writeCursor - readCursor;
}

- (void)dealloc
{
    if (NSThread.isMainThread) {
        [self stopAndClear];
    }
    free(_ring);
}

@end
