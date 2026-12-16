/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * MediaTests.m - the isolated native media oracle (plan 12-04; VIDEO-02,
 * AUD-04, EVID-03; T-12-09, T-12-10, T-12-11).
 *
 * The video cases construct literal DSVR v1 records with independently known
 * headers and colours, then prove that only a complete ordered frame is
 * published and that every named malformed or lossy batch is refused or
 * resynchronised without a partial image. The audio cases construct literal
 * PCM frames and exercise the production producer validation, the bounded
 * ring, the real render leaf and the source-node block.
 *
 * Evidence is E0 repeatability for the software path. It says nothing about
 * hardware video, speakers, pitch, an analog output or hardware timing.
 */
#import "PlayerHost.h"

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    DSMediaHeaderBytes = 64,
    DSMediaMaxWidth = 682,
    DSMediaMaxLines = 263,
    DSMediaRecordCapacity = 8192
};

static int g_failures;
static int g_cases;

static void ds_media_put_u16(uint8_t *out, uint16_t value)
{
    out[0] = (uint8_t)(value & 0xFFu);
    out[1] = (uint8_t)((value >> 8u) & 0xFFu);
}

static void ds_media_put_u32(uint8_t *out, uint32_t value)
{
    out[0] = (uint8_t)(value & 0xFFu);
    out[1] = (uint8_t)((value >> 8u) & 0xFFu);
    out[2] = (uint8_t)((value >> 16u) & 0xFFu);
    out[3] = (uint8_t)((value >> 24u) & 0xFFu);
}

static void ds_media_put_u64(uint8_t *out, uint64_t value)
{
    ds_media_put_u32(out, (uint32_t)(value & 0xFFFFFFFFu));
    ds_media_put_u32(out + 4, (uint32_t)((value >> 32u) & 0xFFFFFFFFu));
}

static void ds_media_case(const char *name)
{
    g_cases++;
    printf("NATIVE_MEDIA_CASE name=%s\n", name);
}

static void ds_media_assert(const char *caseName, const char *field, uint64_t actual, uint64_t expected)
{
    BOOL ok = actual == expected;

    printf("NATIVE_MEDIA_ASSERT case=%s field=%s %s actual=%llu expected=%llu\n", caseName, field, ok ? "ok" : "FAIL",
           (unsigned long long)actual, (unsigned long long)expected);
    if (!ok) {
        g_failures++;
    }
}

static void ds_media_assert_int(const char *caseName, const char *field, int actual, int expected)
{
    BOOL ok = actual == expected;

    printf("NATIVE_MEDIA_ASSERT case=%s field=%s %s actual=%d expected=%d\n", caseName, field, ok ? "ok" : "FAIL", actual,
           expected);
    if (!ok) {
        g_failures++;
    }
}

static size_t ds_media_record(uint8_t *out, uint32_t frame, uint16_t line, uint16_t frameLines, uint64_t origin,
                              uint16_t lineMclk, uint8_t divider, uint16_t activeX, uint16_t activeW, uint16_t border,
                              const uint16_t *indices, const uint16_t *colors, uint8_t version, uint64_t reserved,
                              int corruptPadding)
{
    size_t payload = (4u * (size_t)activeW + 7u) & ~(size_t)7u;
    size_t recordBytes = (size_t)DSMediaHeaderBytes + payload;
    size_t i;

    memset(out, 0, recordBytes);
    ds_media_put_u64(out + 0, origin);
    ds_media_put_u32(out + 8, frame);
    ds_media_put_u16(out + 12, line);
    ds_media_put_u16(out + 14, frameLines);
    ds_media_put_u16(out + 16, (uint16_t)recordBytes);
    ds_media_put_u16(out + 18, lineMclk);
    out[20] = divider;
    out[21] = 0u;
    ds_media_put_u16(out + 22, activeX);
    ds_media_put_u16(out + 24, activeW);
    ds_media_put_u16(out + 26, border);
    ds_media_put_u16(out + 28, 0xFFFFu);
    out[30] = 1u;
    out[31] = 0x01u;
    out[32] = 0u;
    out[33] = 0u;
    out[34] = 0u;
    out[35] = version;
    ds_media_put_u64(out + 56, reserved);
    for (i = 0u; i < (size_t)activeW; i++) {
        ds_media_put_u16(out + DSMediaHeaderBytes + i * 2u, indices[i]);
        ds_media_put_u16(out + DSMediaHeaderBytes + (size_t)activeW * 2u + i * 2u, colors[i]);
    }
    if (corruptPadding != 0 && payload > 4u * (size_t)activeW) {
        out[DSMediaHeaderBytes + 4u * (size_t)activeW] = 0x7Fu;
    }
    return recordBytes;
}

static void ds_media_sink(duospool_sink *sink, const uint8_t *data, size_t bytes, uint32_t count, uint32_t lost,
                          uint64_t seq, uint64_t first, uint32_t capacity)
{
    memset(sink, 0, sizeof(*sink));
    sink->struct_size = (uint32_t)sizeof(*sink);
    sink->kind = DUOSPOOL_SINK_VIDEO;
    sink->capacity = capacity;
    sink->data = (void *)data;
    sink->count = count;
    sink->lost = lost;
    sink->seq = seq;
    sink->bytes = (uint64_t)bytes;
    sink->first = first;
}

static BOOL ds_media_pixel(const DSFrameSnapshot *snapshot, uint16_t x, uint16_t y, uint8_t red, uint8_t green,
                           uint8_t blue, uint8_t alpha)
{
    const uint8_t *pixel;

    if (snapshot == NULL || snapshot->pixels == NULL || x >= snapshot->width || y >= snapshot->height) {
        return NO;
    }
    pixel = snapshot->pixels + ((size_t)y * (size_t)snapshot->width + (size_t)x) * 4u;
    return pixel[0] == red && pixel[1] == green && pixel[2] == blue && pixel[3] == alpha;
}

static void ds_media_video_cases(void)
{
    static const uint16_t blueGreenIndices[2] = {0u, 1u};
    static const uint16_t blueRedColors[2] = {0x0007u, 0x0038u};
    static const uint16_t redWhiteIndices[2] = {2u, 3u};
    static const uint16_t greenWhiteColors[2] = {0x01C0u, 0x01FFu};
    uint8_t record[DSMediaRecordCapacity];
    DSFrameAssembler assembler;
    DSFrameSnapshot snapshot;
    duospool_sink sink;
    size_t length;

    /* A complete frame crosses two sink calls and publishes once. */
    ds_media_case("video-complete");
    ds_media_assert("video-complete", "init", DSFrameAssemblerInit(&assembler, DSMediaRecordCapacity) ? 1u : 0u, 1u);
    length = ds_media_record(record, 7u, 0u, 2u, 1000u, 16u, 2u, 0u, 2u, 0x0000u, blueGreenIndices, blueRedColors,
                             1u, 0u, 0);
    ds_media_sink(&sink, record, length, 1u, 0u, 1u, 0u, DSMediaRecordCapacity);
    ds_media_assert_int("video-complete", "line0-accepted", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), 0);
    ds_media_assert("video-complete", "line0-not-published", snapshot.pixels != NULL ? 1u : 0u, 0u);
    length = ds_media_record(record, 7u, 1u, 2u, 1016u, 16u, 2u, 2u, 2u, 0x0000u, redWhiteIndices, greenWhiteColors, 1u,
                             0u, 0);
    ds_media_sink(&sink, record, length, 1u, 0u, 1u, 0u, DSMediaRecordCapacity);
    ds_media_assert_int("video-complete", "line1-published", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), 1);
    ds_media_assert("video-complete", "width", snapshot.width, 8u);
    ds_media_assert("video-complete", "height", snapshot.height, 2u);
    ds_media_assert("video-complete", "frame", snapshot.frameNumber, 7u);
    ds_media_assert("video-complete", "origin", snapshot.originMclk, 1000u);
    ds_media_assert("video-complete", "pixel-0-0-blue", ds_media_pixel(&snapshot, 0u, 0u, 0u, 0u, 255u, 255u) ? 1u : 0u,
                    1u);
    ds_media_assert("video-complete", "pixel-1-0-red", ds_media_pixel(&snapshot, 1u, 0u, 255u, 0u, 0u, 255u) ? 1u : 0u,
                    1u);
    ds_media_assert("video-complete", "pixel-2-0-border", ds_media_pixel(&snapshot, 2u, 0u, 0u, 0u, 0u, 255u) ? 1u : 0u,
                    1u);
    ds_media_assert("video-complete", "pixel-2-1-green", ds_media_pixel(&snapshot, 2u, 1u, 0u, 255u, 0u, 255u) ? 1u : 0u,
                    1u);
    ds_media_assert("video-complete", "pixel-3-1-white",
                    ds_media_pixel(&snapshot, 3u, 1u, 255u, 255u, 255u, 255u) ? 1u : 0u, 1u);
    ds_media_assert("video-complete", "pixel-4-1-border", ds_media_pixel(&snapshot, 4u, 1u, 0u, 0u, 0u, 255u) ? 1u : 0u,
                    1u);
    printf("NATIVE_MEDIA_CONTROL wrong-pixel %s\n",
           ds_media_pixel(&snapshot, 0u, 0u, 255u, 0u, 0u, 255u) ? "BROKEN" : "ok");
    if (ds_media_pixel(&snapshot, 0u, 0u, 255u, 0u, 0u, 255u)) {
        g_failures++;
    }
    ds_media_assert("video-complete", "published-count", assembler.publishedFrames, 1u);
    DSFrameSnapshotDestroy(&snapshot);
    DSFrameAssemblerDestroy(&assembler);

    /* Variable-width rows: a narrow first row is black beyond its extent. */
    ds_media_case("video-variable-width");
    ds_media_assert("video-variable-width", "init", DSFrameAssemblerInit(&assembler, DSMediaRecordCapacity) ? 1u : 0u,
                    1u);
    {
        uint16_t wideIndices[16];
        uint16_t wideColors[16];
        uint16_t i;

        for (i = 0u; i < 16u; i++) {
            wideIndices[i] = i;
            wideColors[i] = 0x01C0u;
        }
        length = ds_media_record(record, 9u, 0u, 2u, 2000u, 16u, 2u, 0u, 8u, 0x0000u, wideIndices, wideColors, 1u, 0u, 0);
        ds_media_sink(&sink, record, length, 1u, 0u, 1u, 0u, DSMediaRecordCapacity);
        ds_media_assert_int("video-variable-width", "narrow", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), 0);
        length = ds_media_record(record, 9u, 1u, 2u, 2016u, 32u, 2u, 0u, 16u, 0x0000u, wideIndices, wideColors, 1u, 0u,
                                 0);
        ds_media_sink(&sink, record, length, 1u, 0u, 1u, 0u, DSMediaRecordCapacity);
        ds_media_assert_int("video-variable-width", "wide", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), 1);
    }
    ds_media_assert("video-variable-width", "width", snapshot.width, 16u);
    ds_media_assert("video-variable-width", "height", snapshot.height, 2u);
    ds_media_assert("video-variable-width", "row0-green",
                    ds_media_pixel(&snapshot, 0u, 0u, 0u, 255u, 0u, 255u) ? 1u : 0u, 1u);
    ds_media_assert("video-variable-width", "row0-tail-black",
                    ds_media_pixel(&snapshot, 15u, 0u, 0u, 0u, 0u, 255u) ? 1u : 0u, 1u);
    ds_media_assert("video-variable-width", "row1-green",
                    ds_media_pixel(&snapshot, 15u, 1u, 0u, 255u, 0u, 255u) ? 1u : 0u, 1u);
    DSFrameSnapshotDestroy(&snapshot);
    DSFrameAssemblerDestroy(&assembler);

    /* Every named malformed or lossy batch refuses or resynchronises without a
     * partial publication. */
    ds_media_case("video-malformed");
    ds_media_assert("video-malformed", "init", DSFrameAssemblerInit(&assembler, 4096u) ? 1u : 0u, 1u);
    {
        static const uint16_t oneIndex[1] = {0u};
        static const uint16_t oneColor[1] = {0x0007u};

        length = ds_media_record(record, 1u, 0u, 2u, 100u, 16u, 2u, 0u, 2u, 0u, blueGreenIndices, blueRedColors, 1u, 0u,
                                 0);
        ds_media_sink(&sink, record, 32u, 1u, 0u, 1u, 0u, 4096u);
        ds_media_assert_int("video-malformed", "truncated-header", DSFrameAssemblerAppend(&assembler, &sink, &snapshot),
                            -1);
        ds_media_assert("video-malformed", "truncated-header-no-frame", snapshot.pixels != NULL ? 1u : 0u, 0u);
        ds_media_sink(&sink, record, 64u, 1u, 0u, 1u, 0u, 4096u);
        ds_media_assert_int("video-malformed", "truncated-payload", DSFrameAssemblerAppend(&assembler, &sink, &snapshot),
                            -1);
        ds_media_sink(&sink, record, length, 2u, 0u, 2u, 0u, 4096u);
        ds_media_assert_int("video-malformed", "invalid-count", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), -1);
        ds_media_sink(&sink, record, length, 1u, 0u, 2u, 0u, 4096u);
        ds_media_assert_int("video-malformed", "invalid-seq", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), -1);
        ds_media_sink(&sink, record, length, 1u, 0u, 1u, 1u, 4096u);
        ds_media_assert_int("video-malformed", "invalid-first", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), -1);
        ds_media_sink(&sink, record, length, 1u, 0u, 1u, 0u, 64u);
        ds_media_assert_int("video-malformed", "bytes-over-capacity",
                            DSFrameAssemblerAppend(&assembler, &sink, &snapshot), -1);
        ds_media_sink(&sink, record, length, 1u, 0u, 1u, 0u, 4096u);
        length = ds_media_record(record, 1u, 0u, 2u, 100u, 16u, 2u, 0u, 2u, 0u, blueGreenIndices, blueRedColors, 2u, 0u,
                                 0);
        ds_media_assert_int("video-malformed", "bad-version", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), -1);
        length = ds_media_record(record, 1u, 0u, 2u, 100u, 16u, 2u, 0u, 2u, 0u, blueGreenIndices, blueRedColors, 1u, 1u,
                                 0);
        ds_media_assert_int("video-malformed", "bad-reserved", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), -1);
        length = ds_media_record(record, 1u, 0u, 0u, 100u, 16u, 2u, 0u, 2u, 0u, blueGreenIndices, blueRedColors, 1u, 0u,
                                 0);
        ds_media_assert_int("video-malformed", "bad-frame-lines-zero",
                            DSFrameAssemblerAppend(&assembler, &sink, &snapshot), -1);
        length = ds_media_record(record, 1u, 0u, (uint16_t)(DSMediaMaxLines + 1u), 100u, 16u, 2u, 0u, 2u, 0u,
                                 blueGreenIndices, blueRedColors, 1u, 0u, 0);
        ds_media_assert_int("video-malformed", "bad-frame-lines-high",
                            DSFrameAssemblerAppend(&assembler, &sink, &snapshot), -1);
        length = ds_media_record(record, 1u, 2u, 2u, 100u, 16u, 2u, 0u, 2u, 0u, blueGreenIndices, blueRedColors, 1u, 0u,
                                 0);
        ds_media_assert_int("video-malformed", "bad-line", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), -1);
        length = ds_media_record(record, 1u, 0u, 2u, 100u, 16u, 0u, 0u, 2u, 0u, blueGreenIndices, blueRedColors, 1u, 0u,
                                 0);
        ds_media_assert_int("video-malformed", "bad-div-zero", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), -1);
        length = ds_media_record(record, 1u, 0u, 2u, 100u, 16u, 5u, 0u, 2u, 0u, blueGreenIndices, blueRedColors, 1u, 0u,
                                 0);
        ds_media_assert_int("video-malformed", "bad-div-high", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), -1);
        length = ds_media_record(record, 1u, 0u, 2u, 100u, 16u, 2u, 7u, 2u, 0u, blueGreenIndices, blueRedColors, 1u, 0u,
                                 0);
        ds_media_assert_int("video-malformed", "bad-window", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), -1);
        {
            static const uint16_t badIndex[1] = {0x200u};

            length = ds_media_record(record, 1u, 0u, 2u, 100u, 16u, 2u, 0u, 1u, 0u, badIndex, oneColor, 1u, 0u, 0);
            ds_media_assert_int("video-malformed", "bad-index", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), -1);
            length = ds_media_record(record, 1u, 0u, 2u, 100u, 16u, 2u, 0u, 1u, 0u, oneIndex, badIndex, 1u, 0u, 0);
            ds_media_assert_int("video-malformed", "bad-color", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), -1);
        }
        length = ds_media_record(record, 1u, 0u, 2u, 100u, 16u, 2u, 0u, 1u, 0u, oneIndex, oneColor, 1u, 0u, 1);
        ds_media_assert_int("video-malformed", "bad-padding", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), -1);
        printf("NATIVE_MEDIA_CONTROL malformed-refused ok\n");
    }
    DSFrameAssemblerDestroy(&assembler);

    /* Ordered coverage across calls: duplicates, skips and a bad origin are
     * refused without touching the previous complete frame. */
    ds_media_case("video-order");
    ds_media_assert("video-order", "init", DSFrameAssemblerInit(&assembler, DSMediaRecordCapacity) ? 1u : 0u, 1u);
    {
        uint16_t idx[2] = {0u, 1u};
        uint16_t col[2] = {0x0007u, 0x0038u};

        length = ds_media_record(record, 3u, 0u, 3u, 500u, 16u, 2u, 0u, 2u, 0u, idx, col, 1u, 0u, 0);
        ds_media_sink(&sink, record, length, 1u, 0u, 1u, 0u, DSMediaRecordCapacity);
        ds_media_assert_int("video-order", "start", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), 0);
        length = ds_media_record(record, 3u, 0u, 3u, 500u, 16u, 2u, 0u, 2u, 0u, idx, col, 1u, 0u, 0);
        ds_media_assert_int("video-order", "duplicate", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), -1);
        length = ds_media_record(record, 3u, 0u, 3u, 500u, 16u, 2u, 0u, 2u, 0u, idx, col, 1u, 0u, 0);
        ds_media_assert_int("video-order", "restart-after-refusal",
                            DSFrameAssemblerAppend(&assembler, &sink, &snapshot), 0);
        length = ds_media_record(record, 3u, 2u, 3u, 532u, 16u, 2u, 0u, 2u, 0u, idx, col, 1u, 0u, 0);
        ds_media_assert_int("video-order", "skip", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), -1);
        length = ds_media_record(record, 3u, 0u, 3u, 500u, 16u, 2u, 0u, 2u, 0u, idx, col, 1u, 0u, 0);
        ds_media_assert_int("video-order", "restart", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), 0);
        length = ds_media_record(record, 3u, 1u, 3u, 517u, 16u, 2u, 0u, 2u, 0u, idx, col, 1u, 0u, 0);
        ds_media_assert_int("video-order", "bad-origin", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), -1);
    }
    DSFrameAssemblerDestroy(&assembler);

    /* A lossy batch drops the affected staged frame, accounts the loss and
     * resynchronises only at a valid new line zero. */
    ds_media_case("video-loss");
    ds_media_assert("video-loss", "init", DSFrameAssemblerInit(&assembler, DSMediaRecordCapacity) ? 1u : 0u, 1u);
    {
        uint16_t idx[2] = {0u, 1u};
        uint16_t col[2] = {0x0007u, 0x0038u};

        length = ds_media_record(record, 4u, 0u, 2u, 700u, 16u, 2u, 0u, 2u, 0u, idx, col, 1u, 0u, 0);
        ds_media_sink(&sink, record, length, 1u, 1u, 2u, 0u, DSMediaRecordCapacity);
        ds_media_assert_int("video-loss", "lossy-partial", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), 0);
        ds_media_assert("video-loss", "no-partial-frame", snapshot.pixels != NULL ? 1u : 0u, 0u);
        ds_media_assert("video-loss", "lost-records", assembler.lostRecords, 1u);
        ds_media_assert("video-loss", "resynced", assembler.cursor.collecting ? 0u : 1u, 1u);
        length = ds_media_record(record, 5u, 0u, 2u, 800u, 16u, 2u, 0u, 2u, 0u, idx, col, 1u, 0u, 0);
        ds_media_sink(&sink, record, length, 1u, 0u, 1u, 0u, DSMediaRecordCapacity);
        ds_media_assert_int("video-loss", "new-line0", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), 0);
        length = ds_media_record(record, 5u, 1u, 2u, 816u, 16u, 2u, 0u, 2u, 0u, idx, col, 1u, 0u, 0);
        ds_media_sink(&sink, record, length, 1u, 0u, 1u, 0u, DSMediaRecordCapacity);
        ds_media_assert_int("video-loss", "new-complete", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), 1);
        ds_media_assert("video-loss", "frame-number", snapshot.frameNumber, 5u);
    }
    DSFrameSnapshotDestroy(&snapshot);
    DSFrameAssemblerDestroy(&assembler);

    /* Reset clears staging; a fresh frame publishes with its own sequence. */
    ds_media_case("video-reset");
    ds_media_assert("video-reset", "init", DSFrameAssemblerInit(&assembler, DSMediaRecordCapacity) ? 1u : 0u, 1u);
    {
        uint16_t idx[2] = {0u, 1u};
        uint16_t col[2] = {0x0007u, 0x0038u};

        length = ds_media_record(record, 6u, 0u, 2u, 900u, 16u, 2u, 0u, 2u, 0u, idx, col, 1u, 0u, 0);
        ds_media_sink(&sink, record, length, 1u, 0u, 1u, 0u, DSMediaRecordCapacity);
        ds_media_assert_int("video-reset", "partial", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), 0);
        DSFrameAssemblerReset(&assembler);
        ds_media_assert("video-reset", "staging-cleared", assembler.cursor.collecting ? 1u : 0u, 0u);
        length = ds_media_record(record, 8u, 0u, 2u, 1200u, 16u, 2u, 0u, 2u, 0u, idx, col, 1u, 0u, 0);
        ds_media_sink(&sink, record, length, 1u, 0u, 1u, 0u, DSMediaRecordCapacity);
        ds_media_assert_int("video-reset", "fresh-line0", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), 0);
        length = ds_media_record(record, 8u, 1u, 2u, 1216u, 16u, 2u, 0u, 2u, 0u, idx, col, 1u, 0u, 0);
        ds_media_sink(&sink, record, length, 1u, 0u, 1u, 0u, DSMediaRecordCapacity);
        ds_media_assert_int("video-reset", "fresh-complete", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), 1);
        ds_media_assert("video-reset", "fresh-frame", snapshot.frameNumber, 8u);
    }
    DSFrameSnapshotDestroy(&snapshot);
    DSFrameAssemblerDestroy(&assembler);

    /* Canaries around the exact record bytes stay intact for valid and
     * malformed batches. */
    ds_media_case("video-canary");
    ds_media_assert("video-canary", "init", DSFrameAssemblerInit(&assembler, DSMediaRecordCapacity) ? 1u : 0u, 1u);
    {
        uint8_t *guarded;
        uint16_t idx[2] = {0u, 1u};
        uint16_t col[2] = {0x0007u, 0x0038u};
        size_t i;
        int intact = 1;

        length = ds_media_record(record, 9u, 0u, 1u, 1400u, 16u, 2u, 0u, 2u, 0u, idx, col, 1u, 0u, 0);
        guarded = malloc(length + 128u);
        memset(guarded, 0xA5, length + 128u);
        memcpy(guarded + 64u, record, length);
        ds_media_sink(&sink, guarded + 64u, length, 1u, 0u, 1u, 0u, DSMediaRecordCapacity);
        ds_media_assert_int("video-canary", "valid", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), 1);
        for (i = 0u; i < 64u; i++) {
            if (guarded[i] != 0xA5u) {
                intact = 0;
            }
        }
        for (i = 64u + length; i < length + 128u; i++) {
            if (guarded[i] != 0xA5u) {
                intact = 0;
            }
        }
        ds_media_assert("video-canary", "valid-guards", intact ? 1u : 0u, 1u);
        DSFrameSnapshotDestroy(&snapshot);
        memset(guarded, 0xA5, length + 128u);
        memcpy(guarded + 64u, record, length);
        guarded[64u + 35u] = 2u;
        intact = 1;
        ds_media_sink(&sink, guarded + 64u, length, 1u, 0u, 1u, 0u, DSMediaRecordCapacity);
        ds_media_assert_int("video-canary", "malformed", DSFrameAssemblerAppend(&assembler, &sink, &snapshot), -1);
        for (i = 0u; i < 64u; i++) {
            if (guarded[i] != 0xA5u) {
                intact = 0;
            }
        }
        for (i = 64u + length; i < length + 128u; i++) {
            if (guarded[i] != 0xA5u) {
                intact = 0;
            }
        }
        ds_media_assert("video-canary", "malformed-guards", intact ? 1u : 0u, 1u);
        free(guarded);
    }
    DSFrameAssemblerDestroy(&assembler);
}

static void ds_media_pcm(uint8_t *out, uint32_t left, uint32_t right)
{
    ds_media_put_u32(out, left);
    ds_media_put_u32(out + 4, right);
}

typedef struct DSBufferList2 {
    UInt32 mNumberBuffers;
    AudioBuffer mBuffers[2];
} DSBufferList2;

typedef struct DSBufferList1 {
    UInt32 mNumberBuffers;
    AudioBuffer mBuffers[1];
} DSBufferList1;

static void ds_media_planar(DSBufferList2 *list, float *left, float *right, UInt32 frames)
{
    memset(list, 0, sizeof(*list));
    list->mNumberBuffers = 2u;
    list->mBuffers[0].mNumberChannels = 1u;
    list->mBuffers[0].mDataByteSize = frames * (UInt32)sizeof(float);
    list->mBuffers[0].mData = left;
    list->mBuffers[1].mNumberChannels = 1u;
    list->mBuffers[1].mDataByteSize = frames * (UInt32)sizeof(float);
    list->mBuffers[1].mData = right;
}

static DSAudioRing *ds_media_ring(void)
{
    DSAudioRing *ring = calloc(1u, sizeof(*ring));

    if (ring != NULL) {
        DSAudioRingReset(ring, 1u);
    }
    return ring;
}

static void ds_media_audio_diagnosis_cases(void)
{
    uint8_t pcm[16u];
    DSAudioRing *ring = ds_media_ring();
    DSAudioProofTrace *trace = calloc(1u, sizeof(*trace));
    DSAudioRenderContext context;
    float left[8] = {0.0f};
    float right[8] = {0.0f};
    DSBufferList2 list;
    uint32_t accepted = 0u;
    int valid;

    ds_media_case("audio-diagnosis");
    ds_media_assert("audio-diagnosis", "storage", ring != NULL && trace != NULL ? 1u : 0u, 1u);
    if (ring == NULL || trace == NULL) {
        free(ring);
        free(trace);
        return;
    }
    ds_media_assert("audio-diagnosis", "trace-init", DSAudioProofTraceInit(trace, 4u, 4u) ? 1u : 0u, 1u);
    ring->proofTrace = trace;
    ds_media_assert("audio-diagnosis", "callback-atomics-lock-free", DSAudioRingLockFree(ring) ? 1u : 0u, 1u);
    context.ring = ring;
    context.generation = 1u;

    /* A rejected sink batch is typed separately and changes no production totals. */
    valid = DSAudioPushPCM(ring, pcm, 15u, 2u, 0u, 2u, 0u, 0u, 384u, &accepted);
    ds_media_assert_int("audio-diagnosis", "validation-refusal", valid, 0);
    ds_media_assert("audio-diagnosis", "validation-refusal-kind", trace->producers[0].value.kind,
                    (uint64_t)DSAudioProofRefused);
    ds_media_assert("audio-diagnosis", "validation-refusal-reason", trace->producers[0].value.reason,
                    (uint64_t)DSAudioProofReasonByteCount);
    ds_media_assert("audio-diagnosis", "validation-refusal-no-cursor", trace->producers[0].value.hasCursorSnapshot, 0u);
    ds_media_assert("audio-diagnosis", "validation-refusal-no-overflow",
                    atomic_load_explicit(&ring->overflowFrames, memory_order_acquire), 0u);
    ds_media_assert("audio-diagnosis", "validation-refusal-readout", DSAudioProofTraceReady(trace) ? 1u : 0u, 1u);

    /* Healthy push/render: accepted and supplied frame counts match. */
    DSAudioRingReset(ring, 1u);
    (void)DSAudioProofTraceInit(trace, 4u, 4u);
    ds_media_pcm(pcm, 6094848u, 0u);
    ds_media_pcm(pcm + 8u, 0u, 6094848u);
    valid = DSAudioPushPCM(ring, pcm, sizeof(pcm), 2u, 0u, 2u, 0u, 0u, 384u, &accepted);
    ds_media_planar(&list, left, right, 2u);
    (void)DSAudioRender(&context, NULL, 2u, (AudioBufferList *)&list);
    ds_media_assert_int("audio-diagnosis", "healthy-push", valid, 1);
    ds_media_assert("audio-diagnosis", "healthy-accepted", accepted, 2u);
    ds_media_assert("audio-diagnosis", "healthy-records-ready", DSAudioProofTraceReady(trace) ? 1u : 0u, 1u);
    ds_media_assert("audio-diagnosis", "healthy-produced", trace->producers[0].value.produced, 2u);
    ds_media_assert("audio-diagnosis", "healthy-published-accepted", trace->producers[0].value.accepted, 2u);
    ds_media_assert("audio-diagnosis", "healthy-write-after", trace->producers[0].value.writeAfter, 2u);
    ds_media_assert("audio-diagnosis", "healthy-supplied", trace->callbacks[0].value.supplied, 2u);
    ds_media_assert("audio-diagnosis", "healthy-zero-fill", trace->callbacks[0].value.validZeroFilled, 0u);
    ds_media_assert("audio-diagnosis", "healthy-post-read", trace->callbacks[0].value.readAfter, 2u);

    /* Deterministically render before a later enqueue: no clock sleep or engine. */
    DSAudioRingReset(ring, 2u);
    context.generation = 2u;
    (void)DSAudioProofTraceInit(trace, 4u, 4u);
    ds_media_planar(&list, left, right, 4u);
    (void)DSAudioRender(&context, NULL, 4u, (AudioBufferList *)&list);
    valid = DSAudioPushPCM(ring, pcm, sizeof(pcm), 2u, 0u, 2u, 0u, 0u, 384u, &accepted);
    ds_media_assert_int("audio-diagnosis", "delayed-push", valid, 1);
    ds_media_assert("audio-diagnosis", "delayed-short-zero-fill", trace->callbacks[0].value.validZeroFilled, 4u);
    ds_media_assert("audio-diagnosis", "delayed-callback-before-enqueue",
                    trace->callbacks[0].value.acquireEnd <= trace->producers[0].value.storeBegin ? 1u : 0u, 1u);
    ds_media_assert("audio-diagnosis", "delayed-records-ready", DSAudioProofTraceReady(trace) ? 1u : 0u, 1u);

    /* Available PCM remains supplied; only the increased request is zero-filled. */
    DSAudioRingReset(ring, 3u);
    context.generation = 3u;
    (void)DSAudioProofTraceInit(trace, 4u, 4u);
    valid = DSAudioPushPCM(ring, pcm, sizeof(pcm), 2u, 0u, 2u, 0u, 0u, 384u, &accepted);
    ds_media_planar(&list, left, right, 4u);
    (void)DSAudioRender(&context, NULL, 4u, (AudioBufferList *)&list);
    ds_media_assert_int("audio-diagnosis", "demand-push", valid, 1);
    ds_media_assert("audio-diagnosis", "demand-requested", trace->callbacks[0].value.requested, 4u);
    ds_media_assert("audio-diagnosis", "demand-supplied", trace->callbacks[0].value.supplied, 2u);
    ds_media_assert("audio-diagnosis", "demand-zero-fill", trace->callbacks[0].value.validZeroFilled, 2u);
    ds_media_assert("audio-diagnosis", "demand-records-ready", DSAudioProofTraceReady(trace) ? 1u : 0u, 1u);

    /* Early invalid-list and oversize rejections do not claim cursor snapshots. */
    DSAudioRingReset(ring, 4u);
    context.generation = 4u;
    (void)DSAudioProofTraceInit(trace, 4u, 4u);
    (void)DSAudioRender(&context, NULL, 4u, NULL);
    (void)DSAudioRender(&context, NULL, (UInt32)DSHostAudioMaxRenderFrames + 1u, NULL);
    ds_media_assert("audio-diagnosis", "early-invalid-kind", trace->callbacks[0].value.kind,
                    (uint64_t)DSAudioProofEarlyReject);
    ds_media_assert("audio-diagnosis", "early-invalid-reason", trace->callbacks[0].value.reason,
                    (uint64_t)DSAudioProofReasonInvalidList);
    ds_media_assert("audio-diagnosis", "early-invalid-no-snapshot", trace->callbacks[0].value.hasCursorSnapshot, 0u);
    ds_media_assert("audio-diagnosis", "early-oversize-reason", trace->callbacks[1].value.reason,
                    (uint64_t)DSAudioProofReasonOversize);
    ds_media_assert("audio-diagnosis", "early-records-ready", DSAudioProofTraceReady(trace) ? 1u : 0u, 1u);

    /* Buffer rejection occurs after the acquire snapshot and consumes nothing. */
    DSAudioRingReset(ring, 5u);
    context.generation = 5u;
    (void)DSAudioProofTraceInit(trace, 4u, 4u);
    valid = DSAudioPushPCM(ring, pcm, sizeof(pcm), 2u, 0u, 2u, 0u, 0u, 384u, &accepted);
    ds_media_planar(&list, left, right, 4u);
    list.mBuffers[0].mNumberChannels = 2u;
    list.mBuffers[1].mNumberChannels = 2u;
    list.mBuffers[0].mDataByteSize = 8u * (UInt32)sizeof(float);
    list.mBuffers[1].mDataByteSize = 8u * (UInt32)sizeof(float);
    (void)DSAudioRender(&context, NULL, 4u, (AudioBufferList *)&list);
    ds_media_assert_int("audio-diagnosis", "unwritable-push", valid, 1);
    ds_media_assert("audio-diagnosis", "unwritable-kind", trace->callbacks[0].value.kind,
                    (uint64_t)DSAudioProofNoWritableBuffer);
    ds_media_assert("audio-diagnosis", "unwritable-has-snapshot", trace->callbacks[0].value.hasCursorSnapshot, 1u);
    ds_media_assert("audio-diagnosis", "unwritable-zero-not-valid", trace->callbacks[0].value.validZeroFilled, 0u);
    ds_media_assert("audio-diagnosis", "unwritable-post-read", trace->callbacks[0].value.readAfter, 0u);
    ds_media_assert("audio-diagnosis", "unwritable-no-consume", atomic_load_explicit(&ring->consumedFrames, memory_order_acquire), 0u);

    /* Stale generation is recorded before buffer validation and without a snapshot. */
    DSAudioRingReset(ring, 6u);
    context.generation = 5u;
    (void)DSAudioProofTraceInit(trace, 4u, 4u);
    (void)DSAudioRender(&context, NULL, 7u, NULL);
    ds_media_assert("audio-diagnosis", "stale-kind", trace->callbacks[0].value.kind, (uint64_t)DSAudioProofStale);
    ds_media_assert("audio-diagnosis", "stale-context-generation", trace->callbacks[0].value.contextGeneration, 5u);
    ds_media_assert("audio-diagnosis", "stale-observed-generation", trace->callbacks[0].value.observedGeneration, 6u);
    ds_media_assert("audio-diagnosis", "stale-no-snapshot", trace->callbacks[0].value.hasCursorSnapshot, 0u);

    /* Even a zero-frame request reserves and publishes a callback record. */
    DSAudioRingReset(ring, 7u);
    context.generation = 7u;
    (void)DSAudioProofTraceInit(trace, 4u, 4u);
    ds_media_planar(&list, left, right, 0u);
    (void)DSAudioRenderObserved(&context, NULL, 0u, (AudioBufferList *)&list, 1u, UINT64_C(123456));
    ds_media_assert("audio-diagnosis", "zero-request-published",
                    atomic_load_explicit(&trace->callbacks[0].published, memory_order_acquire), 1u);
    ds_media_assert("audio-diagnosis", "zero-request-explicit", trace->callbacks[0].value.requested, 0u);
    ds_media_assert("audio-diagnosis", "zero-request-valid-has-timestamp", trace->callbacks[0].value.halTimestampValid, 1u);
    ds_media_assert("audio-diagnosis", "zero-request-raw-hal-time", trace->callbacks[0].value.halTimestamp, UINT64_C(123456));
    ds_media_assert("audio-diagnosis", "zero-request-records-ready", DSAudioProofTraceReady(trace) ? 1u : 0u, 1u);

    /* Sink loss and ring overflow remain separate accounting fields. */
    DSAudioRingReset(ring, 8u);
    (void)DSAudioProofTraceInit(trace, 4u, 4u);
    valid = DSAudioPushPCM(ring, pcm, sizeof(pcm), 2u, 2u, 4u, 0u, 0u, 768u, &accepted);
    ds_media_assert_int("audio-diagnosis", "sink-loss-push", valid, 1);
    ds_media_assert("audio-diagnosis", "sink-loss-produced", trace->producers[0].value.produced, 4u);
    ds_media_assert("audio-diagnosis", "sink-loss-count", trace->producers[0].value.sinkLoss, 2u);
    ds_media_assert("audio-diagnosis", "sink-loss-overflow", trace->producers[0].value.overflow, 0u);
    atomic_store_explicit(&ring->readCursor, 2u, memory_order_relaxed);
    atomic_store_explicit(&ring->writeCursor, 2u + (uint32_t)DSHostAudioRingFrames, memory_order_relaxed);
    valid = DSAudioPushPCM(ring, pcm, 8u, 1u, 0u, 1u, 4u, 768u, 960u, &accepted);
    ds_media_assert_int("audio-diagnosis", "overflow-push", valid, 1);
    ds_media_assert("audio-diagnosis", "overflow-record-count", trace->producers[1].value.overflow, 1u);
    ds_media_assert("audio-diagnosis", "legacy-sink-loss-counter", atomic_load_explicit(&ring->coreLostFrames, memory_order_acquire), 2u);
    ds_media_assert("audio-diagnosis", "legacy-overflow-counter", atomic_load_explicit(&ring->overflowFrames, memory_order_acquire), 1u);

    /* Unsigned cursor arithmetic crosses UINT32_MAX with the same FIFO data. */
    DSAudioRingReset(ring, 9u);
    context.generation = 9u;
    (void)DSAudioProofTraceInit(trace, 4u, 4u);
    atomic_store_explicit(&ring->readCursor, UINT32_MAX - 1u, memory_order_relaxed);
    atomic_store_explicit(&ring->writeCursor, UINT32_MAX - 1u, memory_order_relaxed);
    valid = DSAudioPushPCM(ring, pcm, sizeof(pcm), 2u, 0u, 2u, 0u, 0u, 384u, &accepted);
    ds_media_planar(&list, left, right, 2u);
    (void)DSAudioRender(&context, NULL, 2u, (AudioBufferList *)&list);
    ds_media_assert_int("audio-diagnosis", "wrap-push", valid, 1);
    ds_media_assert("audio-diagnosis", "wrap-write-before", trace->producers[0].value.writeBefore, UINT32_MAX - 1u);
    ds_media_assert("audio-diagnosis", "wrap-write-after", trace->producers[0].value.writeAfter, 0u);
    ds_media_assert("audio-diagnosis", "wrap-read-after", trace->callbacks[0].value.readAfter, 0u);
    ds_media_assert("audio-diagnosis", "wrap-supplied", trace->callbacks[0].value.supplied, 2u);
    ds_media_assert("audio-diagnosis", "wrap-records-ready", DSAudioProofTraceReady(trace) ? 1u : 0u, 1u);

    /* A full trace refuses publication conservatively but never changes the ring. */
    DSAudioRingReset(ring, 10u);
    (void)DSAudioProofTraceInit(trace, 1u, 1u);
    valid = DSAudioPushPCM(ring, pcm, 8u, 1u, 0u, 1u, 0u, 0u, 192u, &accepted);
    valid += DSAudioPushPCM(ring, pcm + 8u, 8u, 1u, 0u, 1u, 1u, 192u, 384u, &accepted);
    ds_media_assert_int("audio-diagnosis", "saturation-pushes-valid", valid, 2);
    ds_media_assert("audio-diagnosis", "saturation-flag", atomic_load_explicit(&trace->saturated, memory_order_acquire), 1u);
    ds_media_assert("audio-diagnosis", "saturation-readout-refused", DSAudioProofTraceReady(trace) ? 0u : 1u, 1u);
    ds_media_assert("audio-diagnosis", "saturation-ring-write", atomic_load_explicit(&ring->writeCursor, memory_order_acquire), 2u);

    /* Quiesced readout refuses a missing release publication independently of count. */
    DSAudioRingReset(ring, 11u);
    (void)DSAudioProofTraceInit(trace, 1u, 1u);
    (void)DSAudioPushPCM(ring, pcm, 8u, 1u, 0u, 1u, 0u, 0u, 192u, &accepted);
    ds_media_assert("audio-diagnosis", "published-slot-ready", DSAudioProofTraceReady(trace) ? 1u : 0u, 1u);
    atomic_store_explicit(&trace->producers[0].published, 0u, memory_order_release);
    ds_media_assert("audio-diagnosis", "missing-slot-refused", DSAudioProofTraceReady(trace) ? 0u : 1u, 1u);

    free(ring);
    free(trace);
}

static void ds_media_audio_cases(void)
{
    uint8_t pcm[DSHostPCMFrames * 8u];
    DSAudioRing *ring;
    DSAudioRenderContext context;
    uint32_t accepted;
    int valid;

    ds_media_case("audio-format");
    ds_media_assert("audio-format", "rate", (uint64_t)(DSAudioSampleRate() + 0.5), 111861u);
    ds_media_assert("audio-format", "ring-power-of-two",
                    (DSHostAudioRingFrames & (DSHostAudioRingFrames - 1)) == 0 ? 1u : 0u, 1u);
    ds_media_assert("audio-format", "max-render-bound", DSHostAudioMaxRenderFrames > DSHostAudioRingFrames ? 1u : 0u, 1u);

    /* Unsigned little-endian decode and channel order. */
    ds_media_case("audio-pcm");
    ring = ds_media_ring();
    ds_media_assert("audio-pcm", "ring", ring != NULL ? 1u : 0u, 1u);
    ds_media_assert("audio-pcm", "lock-free", DSAudioRingLockFree(ring) ? 1u : 0u, 1u);
    ds_media_pcm(pcm, 6094848u, 0u);
    ds_media_pcm(pcm + 8u, 6094848u, 0u);
    valid = DSAudioPushPCM(ring, pcm, 16u, 2u, 0u, 2u, 0u, 0u, 384u, &accepted);
    ds_media_assert_int("audio-pcm", "valid", valid, 1);
    ds_media_assert("audio-pcm", "accepted", accepted, 2u);
    ds_media_assert("audio-pcm", "left-positive", ring->stereo[0][0] > 0.9f ? 1u : 0u, 1u);
    ds_media_assert("audio-pcm", "right-zero", fabsf(ring->stereo[0][1]) < 0.0001f ? 1u : 0u, 1u);
    ds_media_pcm(pcm, 0u, 6094848u);
    ds_media_pcm(pcm + 8u, 0u, 6094848u);
    valid = DSAudioPushPCM(ring, pcm, 16u, 2u, 0u, 2u, 2u, 384u, 768u, &accepted);
    ds_media_assert_int("audio-pcm", "second-valid", valid, 1);
    ds_media_assert("audio-pcm", "right-positive", ring->stereo[2][1] > 0.9f ? 1u : 0u, 1u);
    ds_media_assert("audio-pcm", "left-second", fabsf(ring->stereo[2][0]) < 0.01f ? 1u : 0u, 1u);
    free(ring);

    /* Counter validation: alignment, capacity, sequence, first and offers. */
    ds_media_case("audio-counters");
    ring = ds_media_ring();
    ds_media_pcm(pcm, 1000u, 2000u);
    ds_media_pcm(pcm + 8u, 3000u, 4000u);
    ds_media_assert_int("audio-counters", "short-bytes", DSAudioPushPCM(ring, pcm, 15u, 2u, 0u, 2u, 0u, 0u, 384u, &accepted),
                    0);
    ds_media_assert_int("audio-counters", "capacity", DSAudioPushPCM(ring, pcm, 8u * 193u, 193u, 0u, 193u, 0u, 0u, 193u * 192u,
                                                               &accepted),
                    0);
    ds_media_assert_int("audio-counters", "seq", DSAudioPushPCM(ring, pcm, 16u, 2u, 0u, 3u, 0u, 0u, 384u, &accepted), 0);
    ds_media_assert_int("audio-counters", "first", DSAudioPushPCM(ring, pcm, 16u, 2u, 0u, 2u, 1u, 0u, 384u, &accepted), 0);
    ds_media_assert_int("audio-counters", "offers", DSAudioPushPCM(ring, pcm, 16u, 2u, 0u, 1u, 0u, 0u, 384u, &accepted), 0);
    ds_media_assert_int("audio-counters", "backwards", DSAudioPushPCM(ring, pcm, 16u, 2u, 0u, 2u, 2u, 384u, 0u, &accepted), 0);
    ds_media_assert("audio-counters", "nothing-written", atomic_load_explicit(&ring->writeCursor, memory_order_acquire), 0u);
    ds_media_assert("audio-counters", "no-overflow", atomic_load_explicit(&ring->overflowFrames, memory_order_acquire), 0u);
    valid = DSAudioPushPCM(ring, NULL, 0u, 0u, 2u, 2u, 0u, 0u, 384u, &accepted);
    ds_media_assert_int("audio-counters", "core-loss-valid", valid, 1);
    ds_media_assert("audio-counters", "core-loss-count", atomic_load_explicit(&ring->coreLostFrames, memory_order_acquire),
                    2u);
    ds_media_assert("audio-counters", "core-loss-separate",
                    atomic_load_explicit(&ring->overflowFrames, memory_order_acquire), 0u);
    printf("NATIVE_MEDIA_CONTROL audio-counter-refused ok\n");
    free(ring);

    /* Empty, partial and full ring behaviour with the real leaf. */
    ds_media_case("audio-ring");
    ring = ds_media_ring();
    context.ring = ring;
    context.generation = 1u;
    {
        float left[8];
        float right[8];
        DSBufferList2 list;
        BOOL silence = NO;
        UInt32 i;

        for (i = 0u; i < 8u; i++) {
            left[i] = 1.0f;
            right[i] = 1.0f;
        }
        ds_media_planar(&list, left, right, 4u);
        ds_media_assert("audio-ring", "empty-render",
                        (uint64_t)DSAudioRender(&context, &silence, 4u, (AudioBufferList *)&list), 0u);
        ds_media_assert("audio-ring", "empty-silence", silence ? 1u : 0u, 1u);
        ds_media_assert("audio-ring", "empty-consumed",
                        atomic_load_explicit(&ring->consumedFrames, memory_order_acquire), 0u);
        ds_media_assert("audio-ring", "empty-underflow",
                        atomic_load_explicit(&ring->underflowFrames, memory_order_acquire), 4u);
        ds_media_assert("audio-ring", "empty-callbacks", atomic_load_explicit(&ring->callbacks, memory_order_acquire),
                        1u);
        ds_media_pcm(pcm, 6094848u, 0u);
        ds_media_pcm(pcm + 8u, 6094848u, 0u);
        valid = DSAudioPushPCM(ring, pcm, 16u, 2u, 0u, 2u, 0u, 0u, 384u, &accepted);
        ds_media_assert_int("audio-ring", "push", valid, 1);
        for (i = 0u; i < 8u; i++) {
            left[i] = 1.0f;
            right[i] = 1.0f;
        }
        ds_media_planar(&list, left, right, 4u);
        ds_media_assert("audio-ring", "partial-render",
                        (uint64_t)DSAudioRender(&context, &silence, 4u, (AudioBufferList *)&list), 0u);
        ds_media_assert("audio-ring", "partial-not-silence", silence ? 0u : 1u, 1u);
        ds_media_assert("audio-ring", "partial-left0", left[0] > 0.9f ? 1u : 0u, 1u);
        ds_media_assert("audio-ring", "partial-left2", left[2] == 0.0f ? 1u : 0u, 1u);
        ds_media_assert("audio-ring", "partial-right0", fabsf(right[0]) < 0.0001f ? 1u : 0u, 1u);
        ds_media_assert("audio-ring", "partial-consumed",
                        atomic_load_explicit(&ring->consumedFrames, memory_order_acquire), 2u);
        ds_media_assert("audio-ring", "partial-underflow",
                        atomic_load_explicit(&ring->underflowFrames, memory_order_acquire), 6u);
    }
    free(ring);

    /* Full ring drops the newest, counts overflow and preserves FIFO. */
    ds_media_case("audio-overfill");
    ring = ds_media_ring();
    {
        uint32_t batch;
        uint64_t start = 0u;
        uint64_t first = 0u;
        uint32_t total = 0u;
        float *left = calloc(DSHostAudioRingFrames, sizeof(float));
        float *right = calloc(DSHostAudioRingFrames, sizeof(float));
        DSBufferList2 list;
        BOOL silence = NO;

        ds_media_assert("audio-overfill", "buffers", (left != NULL && right != NULL) ? 1u : 0u, 1u);
        for (batch = 0u; batch < 43u; batch++) {
            uint32_t i;

            for (i = 0u; i < 192u; i++) {
                ds_media_pcm(pcm + (size_t)i * 8u, 6094848u, 0u);
            }
            valid = DSAudioPushPCM(ring, pcm, 192u * 8u, 192u, 0u, 192u, first, start, start + 192u * 192u, &accepted);
            ds_media_assert_int("audio-overfill", "batch-valid", valid, 1);
            total += accepted;
            start += 192u * 192u;
            first += 192u;
        }
        ds_media_assert("audio-overfill", "queued", atomic_load_explicit(&ring->writeCursor, memory_order_acquire),
                        DSHostAudioRingFrames);
        ds_media_assert("audio-overfill", "overflow", atomic_load_explicit(&ring->overflowFrames, memory_order_acquire),
                        64u);
        ds_media_assert("audio-overfill", "accepted-total", total, DSHostAudioRingFrames);
        valid = DSAudioPushPCM(ring, pcm, 8u, 1u, 0u, 1u, first, start, start + 192u, &accepted);
        ds_media_assert_int("audio-overfill", "one-more-valid", valid, 1);
        ds_media_assert("audio-overfill", "one-more-dropped", accepted, 0u);
        ds_media_assert("audio-overfill", "overflow-after",
                        atomic_load_explicit(&ring->overflowFrames, memory_order_acquire), 65u);
        ds_media_planar(&list, left, right, DSHostAudioRingFrames);
        ds_media_assert("audio-overfill", "drain",
                        (uint64_t)DSAudioRender(&(DSAudioRenderContext){ring, 1u}, &silence, DSHostAudioRingFrames,
                                                (AudioBufferList *)&list),
                        0u);
        ds_media_assert("audio-overfill", "drained",
                        atomic_load_explicit(&ring->consumedFrames, memory_order_acquire), DSHostAudioRingFrames);
        ds_media_assert("audio-overfill", "no-underflow",
                        atomic_load_explicit(&ring->underflowFrames, memory_order_acquire), 0u);
        free(left);
        free(right);
    }
    DSAudioRingReset(ring, 2u);
    ds_media_assert("audio-overfill", "reset-cursor", atomic_load_explicit(&ring->writeCursor, memory_order_acquire), 0u);
    ds_media_assert("audio-overfill", "reset-overflow",
                    atomic_load_explicit(&ring->overflowFrames, memory_order_acquire), 0u);
    ds_media_assert("audio-overfill", "reset-filter", ring->highPassY1[0] == 0.0f ? 1u : 0u, 1u);
    free(ring);

    /* A wrapped ring keeps FIFO order across the array boundary: the read
     * cursor passes 8192 and the newest frames are read last. */
    ds_media_case("audio-wrapped");
    ring = ds_media_ring();
    {
        uint32_t batch;
        uint64_t start = 0u;
        uint64_t first = 0u;
        uint32_t total = 0u;
        float *left = calloc(DSHostAudioRingFrames, sizeof(float));
        float *right = calloc(DSHostAudioRingFrames, sizeof(float));
        DSBufferList2 list;
        BOOL silence = NO;

        ds_media_assert("audio-wrapped", "buffers", (left != NULL && right != NULL) ? 1u : 0u, 1u);
        for (batch = 0u; batch < 42u; batch++) {
            uint32_t i;

            for (i = 0u; i < 192u; i++) {
                ds_media_pcm(pcm + (size_t)i * 8u, 6094848u, 0u);
            }
            valid = DSAudioPushPCM(ring, pcm, 192u * 8u, 192u, 0u, 192u, first, start, start + 192u * 192u, &accepted);
            ds_media_assert_int("audio-wrapped", "fill-valid", valid, 1);
            total += accepted;
            start += 192u * 192u;
            first += 192u;
        }
        {
            uint32_t i;

            for (i = 0u; i < 128u; i++) {
                ds_media_pcm(pcm + (size_t)i * 8u, 6094848u, 0u);
            }
            valid = DSAudioPushPCM(ring, pcm, 128u * 8u, 128u, 0u, 128u, first, start, start + 128u * 192u, &accepted);
            ds_media_assert_int("audio-wrapped", "fill-tail-valid", valid, 1);
            total += accepted;
            start += 128u * 192u;
            first += 128u;
        }
        ds_media_assert("audio-wrapped", "filled", total, DSHostAudioRingFrames);
        ds_media_planar(&list, left, right, 100u);
        ds_media_assert("audio-wrapped", "first-read",
                        (uint64_t)DSAudioRender(&(DSAudioRenderContext){ring, 1u}, &silence, 100u,
                                                (AudioBufferList *)&list),
                        0u);
        ds_media_assert("audio-wrapped", "read-cursor", atomic_load_explicit(&ring->readCursor, memory_order_acquire),
                        100u);
        {
            uint32_t i;

            for (i = 0u; i < 100u; i++) {
                ds_media_pcm(pcm + (size_t)i * 8u, 0u, 6094848u);
            }
            valid = DSAudioPushPCM(ring, pcm, 100u * 8u, 100u, 0u, 100u, first, start, start + 100u * 192u, &accepted);
            ds_media_assert_int("audio-wrapped", "refill-valid", valid, 1);
            ds_media_assert("audio-wrapped", "refill-accepted", accepted, 100u);
            ds_media_assert("audio-wrapped", "write-cursor",
                            atomic_load_explicit(&ring->writeCursor, memory_order_acquire), DSHostAudioRingFrames + 100u);
        }
        {
            float *drainLeft = calloc(DSHostAudioRingFrames, sizeof(float));
            float *drainRight = calloc(DSHostAudioRingFrames, sizeof(float));

            if (drainLeft != NULL && drainRight != NULL) {
                ds_media_planar(&list, drainLeft, drainRight, DSHostAudioRingFrames);
                ds_media_assert("audio-wrapped", "drain",
                                (uint64_t)DSAudioRender(&(DSAudioRenderContext){ring, 1u}, &silence,
                                                        DSHostAudioRingFrames, (AudioBufferList *)&list),
                                0u);
                ds_media_assert("audio-wrapped", "drained",
                                atomic_load_explicit(&ring->consumedFrames, memory_order_acquire),
                                DSHostAudioRingFrames + 100u);
                ds_media_assert("audio-wrapped", "no-overflow",
                                atomic_load_explicit(&ring->overflowFrames, memory_order_acquire), 0u);
                ds_media_assert("audio-wrapped", "last-right",
                                drainRight[DSHostAudioRingFrames - 1] > 0.5f ? 1u : 0u, 1u);
                ds_media_assert("audio-wrapped", "last-left",
                                drainLeft[DSHostAudioRingFrames - 1] < -0.5f ? 1u : 0u, 1u);
            }
            free(drainLeft);
            free(drainRight);
        }
        free(left);
        free(right);
    }
    free(ring);

    /* A stopped generation is never reused: the stale block only silences. */
    ds_media_case("audio-stop");
    ring = ds_media_ring();
    context.ring = ring;
    context.generation = 1u;
    {
        float left[4] = {1.0f, 1.0f, 1.0f, 1.0f};
        float right[4] = {1.0f, 1.0f, 1.0f, 1.0f};
        DSBufferList2 list;
        BOOL silence = NO;
        uint64_t consumed;
        uint64_t callbacks;

        ds_media_pcm(pcm, 6094848u, 0u);
        valid = DSAudioPushPCM(ring, pcm, 8u, 1u, 0u, 1u, 0u, 0u, 192u, &accepted);
        ds_media_assert_int("audio-stop", "push", valid, 1);
        ds_media_planar(&list, left, right, 2u);
        ds_media_assert("audio-stop", "before-stop",
                        (uint64_t)DSAudioRender(&context, &silence, 2u, (AudioBufferList *)&list), 0u);
        consumed = atomic_load_explicit(&ring->consumedFrames, memory_order_acquire);
        callbacks = atomic_load_explicit(&ring->callbacks, memory_order_acquire);
        DSAudioRingStop(ring);
        ds_media_assert("audio-stop", "no-quiesce-timeout", ring->quiesceTimedOut, 0u);
        silence = NO;
        ds_media_planar(&list, left, right, 4u);
        ds_media_assert("audio-stop", "stale-render",
                        (uint64_t)DSAudioRender(&context, &silence, 4u, (AudioBufferList *)&list), 0u);
        ds_media_assert("audio-stop", "stale-silence", silence ? 1u : 0u, 1u);
        ds_media_assert("audio-stop", "stale-consumed",
                        atomic_load_explicit(&ring->consumedFrames, memory_order_acquire), consumed);
        ds_media_assert("audio-stop", "stale-callbacks", atomic_load_explicit(&ring->callbacks, memory_order_acquire),
                        callbacks);
        ds_media_assert("audio-stop", "stale-left-zero", left[0] == 0.0f ? 1u : 0u, 1u);
        context.generation = 3u;
        DSAudioRingReset(ring, 3u);
        ds_media_pcm(pcm, 6094848u, 0u);
        valid = DSAudioPushPCM(ring, pcm, 8u, 1u, 0u, 1u, 0u, 0u, 192u, &accepted);
        ds_media_assert_int("audio-stop", "fresh-push", valid, 1);
        ds_media_planar(&list, left, right, 1u);
        ds_media_assert("audio-stop", "fresh-render",
                        (uint64_t)DSAudioRender(&context, &silence, 1u, (AudioBufferList *)&list), 0u);
        ds_media_assert("audio-stop", "fresh-consumed",
                        atomic_load_explicit(&ring->consumedFrames, memory_order_acquire), 1u);
    }
    free(ring);

    /* A multi-buffer list whose buffer declares more than one channel can no
     * longer be mapped as one channel per buffer: the guarded leaf zero-fills
     * it in place without touching the neighbouring single-channel buffer or
     * overrunning the declared byte size. */
    ds_media_case("audio-channel-guard");
    ring = ds_media_ring();
    context.ring = ring;
    context.generation = 1u;
    {
        float left[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        float guarded[10];
        DSBufferList2 list;
        BOOL silence = NO;
        uint32_t i;

        ds_media_assert("audio-channel-guard", "ring", ring != NULL ? 1u : 0u, 1u);
        ds_media_pcm(pcm, 6094848u, 6094848u);
        ds_media_pcm(pcm + 8u, 6094848u, 6094848u);
        valid = DSAudioPushPCM(ring, pcm, 16u, 2u, 0u, 2u, 0u, 0u, 384u, &accepted);
        ds_media_assert_int("audio-channel-guard", "push", valid, 1);
        for (i = 0u; i < 10u; i++) {
            guarded[i] = 7.0f;
        }
        memset(&list, 0, sizeof(list));
        list.mNumberBuffers = 2u;
        list.mBuffers[0].mNumberChannels = 1u;
        list.mBuffers[0].mDataByteSize = 4u * (UInt32)sizeof(float);
        list.mBuffers[0].mData = left;
        list.mBuffers[1].mNumberChannels = 2u;
        list.mBuffers[1].mDataByteSize = 8u * (UInt32)sizeof(float);
        list.mBuffers[1].mData = guarded;
        ds_media_assert("audio-channel-guard", "render",
                        (uint64_t)DSAudioRender(&context, &silence, 4u, (AudioBufferList *)&list), 0u);
        ds_media_assert("audio-channel-guard", "left-filled", left[0] > 0.9f ? 1u : 0u, 1u);
        ds_media_assert("audio-channel-guard", "guarded-zero-low", guarded[0] == 0.0f ? 1u : 0u, 1u);
        ds_media_assert("audio-channel-guard", "guarded-zero-high", guarded[7] == 0.0f ? 1u : 0u, 1u);
        ds_media_assert("audio-channel-guard", "canary-low", guarded[8] == 7.0f ? 1u : 0u, 1u);
        ds_media_assert("audio-channel-guard", "canary-high", guarded[9] == 7.0f ? 1u : 0u, 1u);
    }
    free(ring);

    /* The production source-node block calls the same leaf. */
    ds_media_case("audio-block");
    {
        DSAudioOutput *output = [[DSAudioOutput alloc] init];
        float left[4] = {1.0f, 1.0f, 1.0f, 1.0f};
        float right[4] = {1.0f, 1.0f, 1.0f, 1.0f};
        DSBufferList2 list;
        BOOL silence = NO;

        ds_media_assert("audio-block", "output", output != nil ? 1u : 0u, 1u);
        ds_media_pcm(pcm, 6094848u, 0u);
        ds_media_pcm(pcm + 8u, 6094848u, 0u);
        ds_media_assert("audio-block", "push",
                        [output pushPCMBytes:pcm byteCount:16u frameCount:2u lost:0u seq:2u first:0u startMclk:0u
                                     endMclk:384u]
                            ? 1u
                            : 0u,
                        1u);
        ds_media_planar(&list, left, right, 4u);
        ds_media_assert("audio-block", "render",
                        (uint64_t)[output proofRenderBlock:&silence frameCount:4u outputData:(AudioBufferList *)&list], 0u);
        ds_media_assert("audio-block", "consumed", [output consumedFrameCount], 2u);
        ds_media_assert("audio-block", "underflow", [output underflowFrameCount], 2u);
        ds_media_assert("audio-block", "not-silence", silence ? 0u : 1u, 1u);
        [output stopAndClear];
        silence = NO;
        ds_media_planar(&list, left, right, 4u);
        ds_media_assert("audio-block", "after-stop",
                        (uint64_t)[output proofRenderBlock:&silence frameCount:4u outputData:(AudioBufferList *)&list], 0u);
        ds_media_assert("audio-block", "after-stop-silence", silence ? 1u : 0u, 1u);
        ds_media_assert("audio-block", "after-stop-consumed", [output consumedFrameCount], 2u);
    }

    /* The proof-only refusal exercises ring cleanup without constructing or
     * starting a host audio graph in this isolated, device-free suite. */
    ds_media_case("audio-start-failure");
    {
        DSAudioOutput *output = [[DSAudioOutput alloc] init];
        NSString *error = nil;
        BOOL started;

        ds_media_assert("audio-start-failure", "output", output != nil ? 1u : 0u, 1u);
        ds_media_assert("audio-start-failure", "enable-trace", [output enableAudioDiagnosis] ? 1u : 0u, 1u);
        DSHostProofFailAudioStart = 1;
        started = [output start:&error];
        DSHostProofFailAudioStart = 0;
        ds_media_assert("audio-start-failure", "refused", started ? 0u : 1u, 1u);
        ds_media_assert("audio-start-failure", "not-started", [output proofStarted] ? 0u : 1u, 1u);
        ds_media_assert("audio-start-failure", "generation-advanced", [output proofGeneration] > 0u ? 1u : 0u, 1u);
        ds_media_assert("audio-start-failure", "no-quiesce-timeout", [output proofQuiesceTimedOut] ? 0u : 1u, 1u);
        [output stopAndClear];
        ds_media_assert("audio-start-failure", "still-stopped", [output proofStarted] ? 0u : 1u, 1u);
        NSString *trace = [output audioDiagnosisLog];
        [output stopAndClear];
        ds_media_assert("audio-start-failure", "stop-witness-preserved",
                        [[output audioDiagnosisLog] isEqualToString:trace] ? 1u : 0u, 1u);
        ds_media_assert("audio-start-failure", "trace-complete",
                        [trace containsString:@"AUDIO_DIAG_END status=complete"] ? 1u : 0u, 1u);
    }

    /* Concurrent producer and consumer share the real lock-free ring. */
    ds_media_case("audio-concurrent");
    ring = ds_media_ring();
    {
        __block uint32_t offered = 0u;
        dispatch_queue_t producer = dispatch_queue_create("org.duospool.media.producer", DISPATCH_QUEUE_SERIAL);
        dispatch_group_t group = dispatch_group_create();
        float *left = calloc(4u, sizeof(float));
        float *right = calloc(4u, sizeof(float));
        uint32_t round;
        uint32_t i;

        ds_media_assert("audio-concurrent", "buffers", (left != NULL && right != NULL) ? 1u : 0u, 1u);
        dispatch_group_async(group, producer, ^{
            uint32_t batch;

            for (batch = 0u; batch < 1000u; batch++) {
                uint8_t local[8u * 8u];
                uint32_t k;
                uint32_t got = 0u;

                for (k = 0u; k < 8u; k++) {
                    ds_media_pcm(local + (size_t)k * 8u, (k & 1u) == 0u ? 6094848u : 0u, 0u);
                }
                (void)DSAudioPushPCM(ring, local, 64u, 8u, 0u, 8u, (uint64_t)batch * 8u, (uint64_t)batch * 8u * 192u,
                                     (uint64_t)(batch + 1u) * 8u * 192u, &got);
                offered += 8u;
            }
        });
        for (round = 0u; round < 1000u; round++) {
            DSBufferList2 list;
            BOOL silence = NO;

            ds_media_planar(&list, left, right, 4u);
            (void)DSAudioRender(&(DSAudioRenderContext){ring, 1u}, &silence, 4u, (AudioBufferList *)&list);
        }
        dispatch_group_wait(group, DISPATCH_TIME_FOREVER);
        {
            float *drainLeft = calloc(DSHostAudioRingFrames, sizeof(float));
            float *drainRight = calloc(DSHostAudioRingFrames, sizeof(float));
            DSBufferList2 list;
            BOOL silence = NO;

            if (drainLeft != NULL && drainRight != NULL) {
                ds_media_planar(&list, drainLeft, drainRight, DSHostAudioRingFrames);
                (void)DSAudioRender(&(DSAudioRenderContext){ring, 1u}, &silence, DSHostAudioRingFrames,
                                    (AudioBufferList *)&list);
            }
            free(drainLeft);
            free(drainRight);
        }
        {
            uint64_t consumed = atomic_load_explicit(&ring->consumedFrames, memory_order_acquire);
            uint64_t overflow = atomic_load_explicit(&ring->overflowFrames, memory_order_acquire);
            uint64_t queued = (uint64_t)atomic_load_explicit(&ring->writeCursor, memory_order_acquire) -
                              (uint64_t)atomic_load_explicit(&ring->readCursor, memory_order_acquire);

            ds_media_assert("audio-concurrent", "offered", offered, 8000u);
            ds_media_assert("audio-concurrent", "accounted", consumed + overflow + queued, offered);
            ds_media_assert("audio-concurrent", "no-core-loss",
                            atomic_load_explicit(&ring->coreLostFrames, memory_order_acquire), 0u);
            (void)i;
        }
        free(left);
        free(right);
    }
    free(ring);
}

int main(int argc, char **argv)
{
    BOOL video = NO;
    BOOL audio = NO;
    int i;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--video") == 0) {
            video = YES;
        } else if (strcmp(argv[i], "--audio") == 0) {
            audio = YES;
        }
    }
    if (video == audio) {
        fprintf(stderr, "HARNESS_ERROR MEDIA_TEST reason=arguments\n");
        return 2;
    }

    @autoreleasepool {
        if (video) {
            ds_media_video_cases();
            printf("NATIVE_MEDIA_VIDEO_RESULT %s cases=%d evidence=E0-repeatability-only\n", g_failures == 0 ? "ok" : "FAIL",
                   g_cases);
        } else {
            ds_media_audio_cases();
            ds_media_audio_diagnosis_cases();
            printf("NATIVE_MEDIA_AUDIO_RESULT %s cases=%d evidence=E0-repeatability-only\n", g_failures == 0 ? "ok" : "FAIL",
                   g_cases);
        }
    }
    return g_failures == 0 ? 0 : 1;
}
