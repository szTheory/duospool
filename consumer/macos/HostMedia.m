/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
#import "PlayerHost.h"

#include <limits.h>
#include <mach/mach_time.h>
#include <stdlib.h>
#include <string.h>

enum { DSVideoHeaderBytes = 64 };

#if defined(DS_HOST_PROOF)
int DSHostProofFailAudioStart = 0;
#endif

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

/* the 9-bit VCE colour GGGRRRBBB (green bits 8-6, red bits 5-3, blue bits 2-0), expanded by (v * 255 + 3) / 7 into RGBA */
static void ds_color_rgba(uint16_t color, uint8_t *out)
{
    uint32_t green = ((uint32_t)color >> 6u) & 7u;
    uint32_t red = ((uint32_t)color >> 3u) & 7u;
    uint32_t blue = (uint32_t)color & 7u;

    out[0] = (uint8_t)((red * 255u + 3u) / 7u);
    out[1] = (uint8_t)((green * 255u + 3u) / 7u);
    out[2] = (uint8_t)((blue * 255u + 3u) / 7u);
    out[3] = UINT8_MAX;
}

typedef struct DSVideoRecord {
    const uint8_t *bytes;
    uint32_t recordBytes;
    uint32_t frameNumber;
    uint16_t line;
    uint16_t frameLines;
    uint16_t lineMclk;
    uint8_t divider;
    uint16_t activeX;
    uint16_t activeW;
    uint16_t border;
    uint64_t origin;
    uint32_t rowWidth;
} DSVideoRecord;

typedef enum {
    DSVideoStepRefuse = -1,
    DSVideoStepSkip = 0,
    DSVideoStepStage = 1,
    DSVideoStepComplete = 2
} DSVideoStep;

/* Validate one whole DSVR v1 record from bytewise reads only. The caller has
 * already checked that at least the 64-byte header remains. */
static int ds_video_record_validate(const uint8_t *record, size_t remaining, DSVideoRecord *out)
{
    uint32_t recordBytes;
    size_t payloadBytes;
    uint16_t frameLines;
    uint16_t line;
    uint16_t lineMclk;
    uint8_t divider;
    uint16_t activeX;
    uint16_t activeW;
    uint32_t rowWidth;
    size_t x;

    if (record == NULL || remaining < (size_t)DSVideoHeaderBytes) {
        return 0;
    }
    recordBytes = (uint32_t)ds_u16(record + 16u);
    line = ds_u16(record + 12u);
    frameLines = ds_u16(record + 14u);
    lineMclk = ds_u16(record + 18u);
    divider = record[20];
    activeX = ds_u16(record + 22u);
    activeW = ds_u16(record + 24u);
    if (record[35] != 1u || ds_u64(record + 56u) != 0u) {
        return 0;
    }
    if (frameLines == 0u || frameLines > DSHostFrameMaxLines || line >= frameLines) {
        return 0;
    }
    if (lineMclk == 0u || divider == 0u || divider > 4u) {
        return 0;
    }
    rowWidth = (uint32_t)lineMclk / (uint32_t)divider;
    if (rowWidth == 0u || rowWidth > DSHostFrameMaxWidth) {
        return 0;
    }
    if ((uint32_t)activeX + (uint32_t)activeW > rowWidth || activeW > DSHostFrameMaxWidth) {
        return 0;
    }
    payloadBytes = (4u * (size_t)activeW + 7u) & ~(size_t)7u;
    if ((size_t)DSVideoHeaderBytes + payloadBytes != (size_t)recordBytes) {
        return 0;
    }
    if ((recordBytes & 7u) != 0u || (size_t)recordBytes > remaining) {
        return 0;
    }
    {
        const uint8_t *indices = record + DSVideoHeaderBytes;
        const uint8_t *colors = indices + (size_t)activeW * 2u;
        const uint8_t *padding = colors + (size_t)activeW * 2u;
        const uint8_t *end = record + recordBytes;

        for (x = 0u; x < (size_t)activeW; x++) {
            if (ds_u16(indices + x * 2u) > 0x1FFu || ds_u16(colors + x * 2u) > 0x1FFu) {
                return 0;
            }
        }
        for (; padding < end; padding++) {
            if (*padding != 0u) {
                return 0;
            }
        }
    }
    if (out != NULL) {
        out->bytes = record;
        out->recordBytes = recordBytes;
        out->frameNumber = ds_u32(record + 8u);
        out->line = line;
        out->frameLines = frameLines;
        out->lineMclk = lineMclk;
        out->divider = divider;
        out->activeX = activeX;
        out->activeW = activeW;
        out->border = ds_u16(record + 26u);
        out->origin = ds_u64(record);
        out->rowWidth = rowWidth;
    }
    return 1;
}

/* Advance one record through the ordered-coverage cursor. A lossy batch may
 * resynchronise only at a valid new line zero; a lossless discontinuity is a
 * typed refusal. */
static DSVideoStep ds_video_step(DSVideoCursor *cursor, const DSVideoRecord *rec, uint32_t lost)
{
    if (cursor->collecting == NO) {
        if (rec->line != 0u) {
            if (lost == 0u) {
                return DSVideoStepRefuse;
            }
            return DSVideoStepSkip;
        }
        cursor->collecting = YES;
        cursor->frameNumber = rec->frameNumber;
        cursor->frameLines = rec->frameLines;
        cursor->nextLine = 0u;
        cursor->originMclk = rec->origin;
        cursor->nextOriginMclk = rec->origin;
    } else if (rec->frameNumber != cursor->frameNumber || rec->frameLines != cursor->frameLines ||
               rec->line != cursor->nextLine || rec->origin != cursor->nextOriginMclk) {
        if (lost == 0u) {
            return DSVideoStepRefuse;
        }
        cursor->collecting = NO;
        if (rec->line != 0u) {
            return DSVideoStepSkip;
        }
        cursor->collecting = YES;
        cursor->frameNumber = rec->frameNumber;
        cursor->frameLines = rec->frameLines;
        cursor->nextLine = 0u;
        cursor->originMclk = rec->origin;
        cursor->nextOriginMclk = rec->origin;
    }
    if (rec->origin > UINT64_MAX - (uint64_t)rec->lineMclk) {
        return DSVideoStepRefuse;
    }
    cursor->nextOriginMclk = rec->origin + (uint64_t)rec->lineMclk;
    cursor->nextLine++;
    if (cursor->nextLine == cursor->frameLines) {
        cursor->collecting = NO;
        return DSVideoStepComplete;
    }
    return DSVideoStepStage;
}

static void ds_video_stage(DSFrameAssembler *assembler, const DSVideoRecord *rec)
{
    uint8_t *row = assembler->rgba + ((size_t)rec->line * (size_t)DSHostFrameMaxWidth * 4u);
    uint8_t borderRGBA[4];
    const uint8_t *indices = rec->bytes + DSVideoHeaderBytes;
    const uint8_t *colors = indices + (size_t)rec->activeW * 2u;
    size_t x;

    ds_color_rgba(rec->border, borderRGBA);
    for (x = 0u; x < (size_t)rec->rowWidth; x++) {
        memcpy(row + x * 4u, borderRGBA, sizeof(borderRGBA));
    }
    for (x = 0u; x < (size_t)rec->activeW; x++) {
        ds_color_rgba(ds_u16(colors + x * 2u), row + ((size_t)rec->activeX + x) * 4u);
    }
    assembler->rowWidths[rec->line] = (uint16_t)rec->rowWidth;
    if (rec->rowWidth > assembler->maxWidth) {
        assembler->maxWidth = (uint16_t)rec->rowWidth;
    }
}

static int ds_video_publish(DSFrameAssembler *assembler, DSFrameSnapshot *snapshot)
{
    size_t pixelBytes;
    uint8_t *pixels;
    uint16_t row;

    if (assembler->maxWidth == 0u || assembler->cursor.frameLines == 0u) {
        return -1;
    }
    pixelBytes = (size_t)assembler->maxWidth * (size_t)assembler->cursor.frameLines * 4u;
    if (snapshot->pixels != NULL) {
        free(snapshot->pixels);
        snapshot->pixels = NULL;
    }
    pixels = malloc(pixelBytes);
    if (pixels == NULL) {
        return -1;
    }
    for (row = 0u; row < assembler->cursor.frameLines; row++) {
        size_t x;

        memcpy(pixels + (size_t)row * (size_t)assembler->maxWidth * 4u,
               assembler->rgba + (size_t)row * (size_t)DSHostFrameMaxWidth * 4u,
               (size_t)assembler->maxWidth * 4u);
        for (x = assembler->rowWidths[row]; x < (size_t)assembler->maxWidth; x++) {
            uint8_t *pixel = pixels + ((size_t)row * (size_t)assembler->maxWidth + x) * 4u;

            pixel[0] = 0u;
            pixel[1] = 0u;
            pixel[2] = 0u;
            pixel[3] = UINT8_MAX;
        }
    }
    snapshot->pixels = pixels;
    snapshot->width = assembler->maxWidth;
    snapshot->height = assembler->cursor.frameLines;
    snapshot->frameNumber = assembler->cursor.frameNumber;
    snapshot->originMclk = assembler->cursor.originMclk;
    assembler->publishedFrames++;
    return 1;
}

BOOL DSFrameAssemblerInit(DSFrameAssembler *assembler, uint32_t capacity)
{
    if (assembler == NULL || capacity == 0u) {
        return NO;
    }
    memset(assembler, 0, sizeof(*assembler));
    assembler->capacity = capacity;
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
    memset(&assembler->cursor, 0, sizeof(assembler->cursor));
    assembler->maxWidth = 0u;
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

int DSFrameAssemblerAppend(DSFrameAssembler *assembler, const duospool_sink *video, DSFrameSnapshot *snapshot)
{
    DSVideoCursor simulation;
    uint64_t offset;
    uint32_t seen;
    const uint8_t *bytes;

    if (assembler == NULL || assembler->rgba == NULL || video == NULL || snapshot == NULL) {
        return -1;
    }
    memset(snapshot, 0, sizeof(*snapshot));
    if (video->kind != DUOSPOOL_SINK_VIDEO || video->first != 0u) {
        goto refuse;
    }
    if (video->bytes > (uint64_t)assembler->capacity || video->bytes > (uint64_t)video->capacity ||
        video->bytes > (uint64_t)SIZE_MAX) {
        goto refuse;
    }
    if (video->seq != (uint64_t)video->count + (uint64_t)video->lost) {
        goto refuse;
    }
    if ((video->count == 0u) != (video->bytes == 0u)) {
        goto refuse;
    }
    if (video->bytes != 0u && video->data == NULL) {
        goto refuse;
    }
    bytes = (const uint8_t *)video->data;

    /* Pass 1: every record is structurally valid before anything is staged. */
    offset = 0u;
    seen = 0u;
    while (offset < video->bytes) {
        DSVideoRecord rec;

        if (!ds_video_record_validate(bytes + (size_t)offset, (size_t)(video->bytes - offset), &rec)) {
            goto refuse;
        }
        offset += (uint64_t)rec.recordBytes;
        seen++;
        if (seen > video->count) {
            goto refuse;
        }
    }
    if (offset != video->bytes || seen != video->count) {
        goto refuse;
    }

    /* Pass 2: a dry run of the ordered-coverage cursor, so a bad batch can
     * never publish the complete frames that preceded its bad record. */
    simulation = assembler->cursor;
    offset = 0u;
    while (offset < video->bytes) {
        DSVideoRecord rec;
        DSVideoStep step;

        (void)ds_video_record_validate(bytes + (size_t)offset, (size_t)(video->bytes - offset), &rec);
        step = ds_video_step(&simulation, &rec, video->lost);
        if (step == DSVideoStepRefuse) {
            goto refuse;
        }
        if (step == DSVideoStepComplete) {
            memset(&simulation, 0, sizeof(simulation));
        }
        offset += (uint64_t)rec.recordBytes;
    }

    /* Pass 3: stage the accepted batch and publish only complete frames. */
    offset = 0u;
    while (offset < video->bytes) {
        DSVideoRecord rec;
        DSVideoStep step;

        (void)ds_video_record_validate(bytes + (size_t)offset, (size_t)(video->bytes - offset), &rec);
        step = ds_video_step(&assembler->cursor, &rec, video->lost);
        if (step == DSVideoStepRefuse) {
            goto refuse_staged;
        }
        if (step == DSVideoStepStage || step == DSVideoStepComplete) {
            ds_video_stage(assembler, &rec);
        }
        if (step == DSVideoStepComplete) {
            if (ds_video_publish(assembler, snapshot) < 0) {
                goto refuse_staged;
            }
            memset(&assembler->cursor, 0, sizeof(assembler->cursor));
            assembler->maxWidth = 0u;
            memset(assembler->rowWidths, 0, sizeof(assembler->rowWidths));
        }
        offset += (uint64_t)rec.recordBytes;
    }
    if (video->lost != 0u) {
        assembler->lostRecords += (uint64_t)video->lost;
        if (assembler->cursor.collecting != NO) {
            memset(&assembler->cursor, 0, sizeof(assembler->cursor));
            assembler->maxWidth = 0u;
            memset(assembler->rowWidths, 0, sizeof(assembler->rowWidths));
        }
    }
    return snapshot->pixels != NULL ? 1 : 0;

refuse:
    DSFrameAssemblerReset(assembler);
    memset(snapshot, 0, sizeof(*snapshot));
    return -1;

refuse_staged:
    DSFrameAssemblerReset(assembler);
    DSFrameSnapshotDestroy(snapshot);
    return -1;
}

#if defined(DS_HOST_PROOF)
enum { DSPaceAudioCapacity = 256 };
typedef struct {
    _Atomic unsigned int count;
    uint64_t hostTime[DSPaceAudioCapacity];
    _Atomic uint32_t requested[DSPaceAudioCapacity];
} DSPaceAudioLog;
#endif

@implementation DSAudioOutput {
    DSAudioRing *_ring;
    DSAudioRenderContext *_context;
    AVAudioEngine *_engine;
    AVAudioSourceNode *_source;
    OSStatus (^_renderBlock)(BOOL *, const AudioTimeStamp *, AVAudioFrameCount, AudioBufferList *);
    BOOL _started;
    uint32_t _generation;
#if defined(DS_HOST_PROOF)
    DSPaceAudioLog *_pacingAudioLog;
#endif
}

- (instancetype)init
{
    self = [super init];
    if (self != nil) {
        _ring = calloc(1u, sizeof(*_ring));
        _context = calloc(1u, sizeof(*_context));
        if (_ring == NULL || _context == NULL) {
            free(_ring);
            free(_context);
            _ring = NULL;
            _context = NULL;
            return nil;
        }
        atomic_init(&_ring->readCursor, 0u);
        atomic_init(&_ring->writeCursor, 0u);
        atomic_init(&_ring->generation, 0u);
        atomic_init(&_ring->inFlight, 0u);
        atomic_init(&_ring->callbacks, 0u);
        atomic_init(&_ring->consumedFrames, 0u);
        atomic_init(&_ring->underflowFrames, 0u);
        atomic_init(&_ring->overflowFrames, 0u);
        atomic_init(&_ring->coreLostFrames, 0u);
        atomic_init(&_ring->staleCallbacks, 0u);
        _context->ring = _ring;
        _context->generation = 0u;
        /* DS_AUDIO_RENDER_BLOCK_BEGIN */
        {
            DSAudioRenderContext *context = _context;

            _renderBlock = ^OSStatus(BOOL *isSilence, const AudioTimeStamp *timestamp, AVAudioFrameCount frameCount,
                                     AudioBufferList *outputData) {
                (void)timestamp;
                return DSAudioRender(context, isSilence, frameCount, outputData);
            };
        }
        /* DS_AUDIO_RENDER_BLOCK_END */
    }
    return self;
}

- (BOOL)start:(NSString * _Nullable * _Nullable)error
{
    AVAudioFormat *format;
    AVAudioSourceNode *source;
    AVAudioEngine *engine;
    DSAudioRing *ring = _ring;
    DSAudioRenderContext *context = _context;
    NSError *startError = nil;
    BOOL started;

    NSAssert(NSThread.isMainThread, @"Audio graph changes stay on the AppKit thread");
    if (_started) {
        return YES;
    }
    if (ring == NULL || context == NULL || _renderBlock == nil || !DSAudioRingLockFree(ring)) {
        if (error != NULL) {
            *error = @"Audio output could not start.";
        }
        return NO;
    }
    format = [[AVAudioFormat alloc] initWithCommonFormat:AVAudioPCMFormatFloat32 sampleRate:DSAudioSampleRate()
                                                 channels:2 interleaved:NO];
    if (format == nil) {
        if (error != NULL) {
            *error = @"Audio output could not start.";
        }
        return NO;
    }
    _generation++;
    if (_generation == 0u) {
        _generation = 1u;
    }
    context->generation = _generation;
    DSAudioRingReset(ring, _generation);
    AVAudioSourceNodeRenderBlock block = _renderBlock;
#if defined(DS_HOST_PROOF)
    DSPaceAudioLog *log = _pacingAudioLog;
    if (log != NULL) {
        /* DS_AUDIO_PACING_BLOCK_BEGIN */
        block = ^OSStatus(BOOL *isSilence, const AudioTimeStamp *timestamp, AVAudioFrameCount frameCount,
                          AudioBufferList *outputData) {
            atomic_fetch_add_explicit(&ring->inFlight, 1u, memory_order_acq_rel);
            unsigned int slot = atomic_fetch_add_explicit(&log->count, 1u, memory_order_relaxed);
            if (slot < DSPaceAudioCapacity) {
                if (timestamp != NULL && (timestamp->mFlags & kAudioTimeStampHostTimeValid) != 0u) {
                    log->hostTime[slot] = timestamp->mHostTime;
                }
                atomic_store_explicit(&log->requested[slot], frameCount, memory_order_release);
            }
            OSStatus status = DSAudioRender(context, isSilence, frameCount, outputData);
            atomic_fetch_sub_explicit(&ring->inFlight, 1u, memory_order_release);
            return status;
        };
        /* DS_AUDIO_PACING_BLOCK_END */
    }
#endif
    source = [[AVAudioSourceNode alloc] initWithFormat:format renderBlock:block];
    engine = [[AVAudioEngine alloc] init];
    [engine attachNode:source];
    [engine connect:source to:engine.mainMixerNode format:format];
    started = [engine startAndReturnError:&startError];
#if defined(DS_HOST_PROOF)
    if (DSHostProofFailAudioStart != 0) {
        started = NO;
    }
#endif
    if (!started) {
        [engine stop];
        [engine disconnectNodeOutput:source];
        [engine detachNode:source];
        _source = nil;
        _engine = nil;
        _started = NO;
        DSAudioRingStop(ring);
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
        DSAudioRingStop(_ring);
    }
}

- (BOOL)pushPCMBytes:(const uint8_t *)bytes byteCount:(uint64_t)byteCount frameCount:(uint32_t)count lost:(uint32_t)lost
                 seq:(uint64_t)seq first:(uint64_t)first startMclk:(uint64_t)startMclk endMclk:(uint64_t)endMclk
{
    uint32_t accepted = 0u;

    if (_ring == NULL) {
        return NO;
    }
    return DSAudioPushPCM(_ring, bytes, byteCount, count, lost, seq, first, startMclk, endMclk, &accepted) ? YES : NO;
}

- (uint64_t)callbackCount
{
    return _ring == NULL ? 0u : atomic_load_explicit(&_ring->callbacks, memory_order_relaxed);
}

- (uint64_t)consumedFrameCount
{
    return _ring == NULL ? 0u : atomic_load_explicit(&_ring->consumedFrames, memory_order_relaxed);
}

- (uint64_t)underflowFrameCount
{
    return _ring == NULL ? 0u : atomic_load_explicit(&_ring->underflowFrames, memory_order_relaxed);
}

- (uint64_t)overflowFrameCount
{
    return _ring == NULL ? 0u : atomic_load_explicit(&_ring->overflowFrames, memory_order_relaxed);
}

- (uint64_t)coreLostFrameCount
{
    return _ring == NULL ? 0u : atomic_load_explicit(&_ring->coreLostFrames, memory_order_relaxed);
}

- (uint64_t)staleCallbackCount
{
    return _ring == NULL ? 0u : atomic_load_explicit(&_ring->staleCallbacks, memory_order_relaxed);
}

- (uint64_t)inFlightCallbackCount
{
    return _ring == NULL ? 0u : (uint64_t)atomic_load_explicit(&_ring->inFlight, memory_order_relaxed);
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

#if defined(DS_HOST_PROOF)
- (BOOL)enablePacingAudioLog
{
    if (_started || _pacingAudioLog != NULL) return NO;
    _pacingAudioLog = calloc(1u, sizeof(*_pacingAudioLog));
    if (_pacingAudioLog == NULL) return NO;
    atomic_init(&_pacingAudioLog->count, 0u);
    if (!atomic_is_lock_free(&_pacingAudioLog->count) || !atomic_is_lock_free(&_pacingAudioLog->requested[0])) {
        free(_pacingAudioLog);
        _pacingAudioLog = NULL;
        return NO;
    }
    for (unsigned int i = 0u; i < DSPaceAudioCapacity; i++) {
        atomic_init(&_pacingAudioLog->requested[i], 0u);
    }
    return YES;
}

- (NSString *)pacingAudioLog
{
    DSPaceAudioLog *log = _pacingAudioLog;
    NSMutableString *text = [NSMutableString string];
    if (log == NULL || _started) return text;
    if ([self proofQuiesceTimedOut] || [self inFlightCallbackCount] != 0u) {
        return @"PACE_LIMIT endpoint=audio_render reason=callback_quiesce_failed\n";
    }
    unsigned int count = atomic_load_explicit(&log->count, memory_order_relaxed);
    [text appendFormat:@"PACE_AUDIO_RESULT samples=%u overflow=%u\n", count,
        count > DSPaceAudioCapacity ? 1u : 0u];
    mach_timebase_info_data_t scale;
    if (mach_timebase_info(&scale) != KERN_SUCCESS || scale.denom == 0u) return text;
    uint64_t origin = 0u;
    for (unsigned int i = 0u; i < count && i < DSPaceAudioCapacity; i++) {
        uint32_t frames = atomic_load_explicit(&log->requested[i], memory_order_acquire);
        if (frames == 0u) continue;
        uint64_t ticks = log->hostTime[i];
        if (origin == 0u) origin = ticks;
        double ns = ticks >= origin && origin != 0u
            ? (double)(ticks - origin) * scale.numer / scale.denom : -1.0;
        [text appendFormat:@"PACE_AUDIO %u %.0f %u\n", i + 1u, ns, frames];
    }
    return text;
}

- (OSStatus)proofRenderBlock:(BOOL *)isSilence frameCount:(AVAudioFrameCount)frameCount outputData:(AudioBufferList *)outputData
{
    if (_renderBlock == nil) {
        return noErr;
    }
    return _renderBlock(isSilence, NULL, frameCount, outputData);
}

- (BOOL)proofStarted
{
    return _started;
}

- (uint32_t)proofGeneration
{
    return _generation;
}

- (BOOL)proofQuiesceTimedOut
{
    return _ring != NULL && _ring->quiesceTimedOut != 0u;
}
#endif

- (void)dealloc
{
    if (NSThread.isMainThread) {
        [self stopAndClear];
    } else if (_ring != NULL) {
        DSAudioRingStop(_ring);
    }
#if defined(DS_HOST_PROOF)
    /* A timed-out diagnostic process is about to terminate. Keep its C
     * callback storage alive in case the last render has not returned. */
    if (_pacingAudioLog != NULL && [self inFlightCallbackCount] != 0u) return;
#endif
    free(_ring);
    free(_context);
#if defined(DS_HOST_PROOF)
    free(_pacingAudioLog);
#endif
}

@end
