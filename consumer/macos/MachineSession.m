/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
#import "PlayerHost.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

enum {
    DSHostROMCap = 1024 * 1024,
    DSHostRunChunkMclk = 32768,
    DSHostReadyBlockOffset = 0x1F00,
    DSHostReadyBlockBytes = 256,
    DSHostPadOffset = 0x0410,
    DSHostInputFIFOCapacity = 64
};

static const char DSHostRefusalCopy[] = "This image cannot be opened. Choose a supported HuCard image.";

#if defined(DS_HOST_PROOF)
/* Worker-thread-only ownership counters for the lifecycle proof (plan 12-05-01;
 * T-12-12). A teardown is proved by these returning to zero, not by a process
 * exit. */
static _Atomic int32_t ds_proof_fd_open = 0;
static _Atomic int32_t ds_proof_temp_buffers = 0;
static _Atomic int32_t ds_proof_scoped_access = 0;
#endif

/* The product default console is TurboGrafx-16, so bit 6 of the input-port read binds 0. The proof lane binds 1
 * explicitly because the fixture oracle's neutral-pad check assumes it. This is a source constant selected here, not a
 * macOS runtime proof. */
#define DSHostProductD6 "0"
#define DSHostProofD6 "1"
#if defined(DS_HOST_PROOF)
#define DSHostD6Default DSHostProofD6
#else
#define DSHostD6Default DSHostProductD6
#endif

/* Expected raw pad byte of the neutral fixture state. The proof lane keeps FF. The product value BF is FF with bit 6
 * cleared, derived from the ledger statement of the F0-or-button-nibble read; it is not observed on macOS. */
#define DSHostProofNeutralPad 0xFFu
#define DSHostProductNeutralPad 0xBFu
#if defined(DS_HOST_PROOF)
#define DSHostNeutralPad DSHostProofNeutralPad
#else
#define DSHostNeutralPad DSHostProductNeutralPad
#endif

static const duospool_binding DSHostProfileBindings[7] = {
    {"io_1000_d6_value", DSHostD6Default},
    {"io_1000_d7_value", "1"},
    {"lines_per_frame", "262"},
    {"psg_tick_divisor", "6"},
    {"content_byte_order", "pce"},
    {"content_copier_header", "refuse"},
    {"powerup_policy", "zero"},
};

#if defined(DS_HOST_PROOF)
typedef enum {
    DSPaceChunk, DSPaceEnqueue, DSPacePush, DSPaceFrame, DSPaceReplace, DSPaceReceipt, DSPaceDraw
} DSPaceKind;

typedef struct {
    DSPaceKind kind;
    uint64_t ns, generation, mclk, frame, origin;
    uint32_t rgba, mask, queued;
    uint64_t lost, underflow, overflow, callbacks;
} DSPaceEvent;

enum { DSPaceCapacity = 2048 };

/* FNV-1a records repeatability of the complete raw sink prefix. */
static uint64_t ds_pacing_digest(uint64_t hash, const uint8_t *bytes, size_t count)
{
    for (size_t i = 0u; i < count; i++) {
        hash = (hash ^ bytes[i]) * UINT64_C(1099511628211);
    }
    return hash;
}
#endif

@interface DSHostObservation ()
@property(nonatomic, readwrite) uint64_t generation;
@property(nonatomic, readwrite) uint64_t machineTime;
@property(nonatomic, readwrite) uint64_t rawVideoRecords;
@property(nonatomic, readwrite) uint64_t rawPCMFrames;
@property(nonatomic, readwrite) uint64_t frameNumber;
@property(nonatomic, readwrite) BOOL guestReady;
@property(nonatomic, readwrite) BOOL running;
@property(nonatomic, readwrite, nullable) NSData *frameRGBA;
@property(nonatomic, readwrite) uint16_t frameWidth;
@property(nonatomic, readwrite) uint16_t frameHeight;
@property(nonatomic, readwrite) NSString *status;
@property(nonatomic, readwrite) NSString *refusal;
@property(nonatomic, readwrite, nullable) NSString *proofRefusalCode;
@property(nonatomic, readwrite) BOOL proofMachineActive;
@property(nonatomic, readwrite) BOOL proofFramePublished;
@property(nonatomic, readwrite) uint32_t proofQueuedPCMFrames;
#if defined(DS_HOST_PROOF)
@property(nonatomic, readwrite) BOOL proofFixtureRead;
@property(nonatomic, readwrite) uint8_t proofPadByte;
@property(nonatomic, readwrite) uint8_t proofOutcomeByte;
@property(nonatomic, readwrite) uint8_t proofDirectionByte;
@property(nonatomic, readwrite) uint64_t proofInputAckTime;
@property(nonatomic, readwrite) uint64_t proofInputAckGeneration;
@property(nonatomic, readwrite) uint32_t proofInputAckMask;
@property(nonatomic, readwrite) uint64_t proofInputQueuedTransitions;
@property(nonatomic, readwrite) uint64_t proofInputLostTransitions;
@property(nonatomic, readwrite) uint64_t proofInputAppliedTransitions;
@property(nonatomic, readwrite) uint16_t proofRawPalette;
@property(nonatomic, readwrite) BOOL proofRawPaletteValid;
@property(nonatomic, readwrite) BOOL proofRawPCMNonzero;
@property(nonatomic, readwrite) uint32_t proofRawPCMPeak;
@property(nonatomic, readwrite) BOOL proofWorkerRunning;
@property(nonatomic, readwrite) BOOL proofTempBufferActive;
@property(nonatomic, readwrite) BOOL proofScopedAccessActive;
@property(nonatomic, readwrite) int32_t proofFDOpen;
@property(nonatomic, readwrite) uint64_t proofPublishedFrames;
@property(nonatomic, readwrite) uint64_t proofStalePublications;
@property(nonatomic, readwrite) uint64_t proofOldGenerationCallbacks;
@property(nonatomic, readwrite) uint64_t proofReadyMclk;
@property(nonatomic, readwrite) uint32_t pacingRGBA;
@property(nonatomic, readwrite) uint64_t pacingOrigin;
@property(nonatomic, readwrite) NSString *proofAckLog;
#endif
@end

@implementation DSHostObservation
- (instancetype)initWithGeneration:(uint64_t)generation machineTime:(uint64_t)machineTime
                  rawVideoRecords:(uint64_t)rawVideoRecords rawPCMFrames:(uint64_t)rawPCMFrames
                       frameNumber:(uint64_t)frameNumber guestReady:(BOOL)guestReady running:(BOOL)running
                          frameRGBA:(NSData *)frameRGBA frameWidth:(uint16_t)frameWidth
                        frameHeight:(uint16_t)frameHeight status:(NSString *)status refusal:(NSString *)refusal
{
    self = [super init];
    if (self != nil) {
        _generation = generation;
        _machineTime = machineTime;
        _rawVideoRecords = rawVideoRecords;
        _rawPCMFrames = rawPCMFrames;
        _frameNumber = frameNumber;
        _guestReady = guestReady;
        _running = running;
        _frameRGBA = frameRGBA;
        _frameWidth = frameWidth;
        _frameHeight = frameHeight;
        _status = [status copy];
        _refusal = [refusal copy];
    }
    return self;
}
@end

@interface DSMachineSession () {
    dispatch_queue_t _worker;
    DSAudioOutput *_audioOutput;
    DSHostUpdateHandler _updateHandler;
    _Atomic uint64_t _generation;
    NSLock *_inputLock;
    uint32_t _inputFIFO[DSHostInputFIFOCapacity];
    uint32_t _inputFIFOCount;
    uint32_t _inputFIFOHead;
    uint32_t _inputLastEnqueuedMask;
    uint32_t _inputLastAppliedMask;
    uint32_t _inputLatestDesiredMask;
    BOOL _inputFocusLossPending;
    BOOL _inputReconcilePending;
    uint64_t _inputGeneration;
    uint64_t _inputQueuedTransitions;
    uint64_t _inputLostTransitions;
    uint64_t _inputAppliedTransitions;
    uint64_t _inputAckTime;
    uint64_t _inputAckGeneration;
    uint32_t _inputAckMask;
    NSLock *_deliveryLock;
    DSHostObservation *_pendingObservation;
    BOOL _deliveryScheduled;
    NSURL *_activeURL;
    uint64_t _rawVideoRecords;
    uint64_t _rawPCMFrames;
    uint64_t _machineTime;
    uint64_t _frameNumber;
    NSData *_latestFrame;
    uint16_t _frameWidth;
    uint16_t _frameHeight;
    BOOL _guestReady;
#if defined(DS_HOST_PROOF)
    BOOL _proofFixtureRead;
    uint8_t _proofPadByte;
    uint8_t _proofOutcomeByte;
    uint8_t _proofDirectionByte;
    uint16_t _proofRawPalette;
    BOOL _proofRawPaletteValid;
    BOOL _proofRawPCMNonzero;
    uint32_t _proofRawPCMPeak;
    BOOL _proofWorkerRunning;
    uint64_t _proofPublishedFrames;
    _Atomic uint64_t _proofStalePublications;
    uint64_t _proofReadyMclk;
    NSMutableString *_proofAckLog;
    NSString *_paceScenario;
    NSLock *_paceLock;
    DSPaceEvent *_paceEvents;
    NSUInteger _paceCount;
    BOOL _paceOverflow;
    uint64_t _paceStart;
    uint64_t _paceOrigin;
    uint32_t _paceRGBA;
    uint32_t _paceMask;
    uint64_t _paceVideoDigest, _paceAudioDigest, _paceMediaClock;
    uint64_t _paceInputClock, _paceVideoBytes, _paceAudioBytes;
    BOOL _paceWaitingForSuccessor;
    unsigned int _paceResponsive;
#endif
}
@end

static uint64_t ds_monotonic_ns(void)
{
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0 || now.tv_sec < 0) {
        return 0u;
    }
    return (uint64_t)now.tv_sec * UINT64_C(1000000000) + (uint64_t)now.tv_nsec;
}

/* Keep the previous schedule after a small scheduling overrun. Rebase when
 * already a whole additional period late to bound the catch-up burst. */
uint64_t DSHostAdvanceDeadline(uint64_t previous, uint64_t period, uint64_t now)
{
    if (previous == 0u || now == 0u || previous > UINT64_MAX - period) return 0u;
    uint64_t next = previous + period;
    return now > next && now - next >= period ? now : next;
}

static void ds_wait_until_ns(uint64_t deadline)
{
    uint64_t now = ds_monotonic_ns();
    struct timespec waitTime;

    if (now == 0u || deadline <= now) {
        return;
    }
    waitTime.tv_sec = (time_t)((deadline - now) / UINT64_C(1000000000));
    waitTime.tv_nsec = (long)((deadline - now) % UINT64_C(1000000000));
    while (nanosleep(&waitTime, &waitTime) != 0 && errno == EINTR) {
    }
}

#if defined(DS_HOST_PROOF)
static BOOL ds_resolve_proof_channel(char resolved[PATH_MAX])
{
    const char *channel = getenv("DUOSPOOL_UI_PROOF_CHANNEL");
    char ownerMarker[PATH_MAX];
    struct stat info;
    const char *scratchPrefix = "/private/tmp/duospool-macos-proof.";
    const char *scratchEnd;
    size_t scratchLength;
    size_t prefixLength = strlen(scratchPrefix);

    if (channel == NULL || channel[0] == '\0' || realpath(channel, resolved) == NULL ||
        strncmp(resolved, scratchPrefix, prefixLength) != 0 || resolved[prefixLength] == '\0' ||
        resolved[prefixLength] == '/') {
        return NO;
    }
    scratchEnd = strchr(resolved + prefixLength, '/');
    scratchLength = scratchEnd == NULL ? strlen(resolved) : (size_t)(scratchEnd - resolved);
    int markerLength = snprintf(ownerMarker, sizeof(ownerMarker), "%.*s/.duospool-macos-proof-owned",
                                (int)scratchLength, resolved);
    if (markerLength < 0 || (size_t)markerLength >= sizeof(ownerMarker) || lstat(ownerMarker, &info) != 0 ||
        !S_ISREG(info.st_mode)) {
        return NO;
    }
    return YES;
}

BOOL DSHostProofPickerEnabled(void)
{
    const char *enabled = getenv("DUOSPOOL_UI_PROOF_PICKER");
    char resolved[PATH_MAX];
    return enabled != NULL && strcmp(enabled, "1") == 0 && ds_resolve_proof_channel(resolved);
}

BOOL DSHostProofPickerURLIsOwned(NSURL *url)
{
    char resolvedChannel[PATH_MAX];
    char resolvedFile[PATH_MAX];
    char scratchRoot[PATH_MAX];
    const char *scratchPrefix = "/private/tmp/duospool-macos-proof.";
    const char *scratchEnd;
    size_t prefixLength = strlen(scratchPrefix);
    size_t scratchLength;
    size_t rootLength;

    if (!DSHostProofPickerEnabled() || url == nil || !url.isFileURL ||
        ds_resolve_proof_channel(resolvedChannel) == NO ||
        realpath(url.fileSystemRepresentation, resolvedFile) == NULL ||
        strncmp(resolvedChannel, scratchPrefix, prefixLength) != 0) {
        return NO;
    }
    scratchEnd = strchr(resolvedChannel + prefixLength, '/');
    scratchLength = scratchEnd == NULL ? strlen(resolvedChannel) : (size_t)(scratchEnd - resolvedChannel);
    if (scratchLength == 0u || scratchLength >= sizeof(scratchRoot)) return NO;
    (void)memcpy(scratchRoot, resolvedChannel, scratchLength);
    scratchRoot[scratchLength] = '\0';
    rootLength = strlen(scratchRoot);
    return strncmp(resolvedFile, scratchRoot, rootLength) == 0 && resolvedFile[rootLength] == '/';
}

BOOL DSHostWritePickerConfigurationProof(BOOL canChooseFiles, BOOL canChooseDirectories,
                                         BOOL allowsMultipleSelection, BOOL canCreateDirectories,
                                         NSString *title, NSString *prompt)
{
    char resolved[PATH_MAX];
    char recordPath[PATH_MAX];
    const char *record = canChooseFiles && !canChooseDirectories && !allowsMultipleSelection &&
                         !canCreateDirectories && [title isEqualToString:@"Open HuCard Image"] &&
                         [prompt isEqualToString:@"Open"]
                             ? "files=1 directories=0 multiple=0 create=0 title=Open HuCard Image prompt=Open\n"
                             : "invalid\n";
    size_t recordLength = strlen(record);
    int pathLength;
    int descriptor;
    ssize_t written;

    if (!DSHostProofPickerEnabled() || !ds_resolve_proof_channel(resolved)) return NO;
    pathLength = snprintf(recordPath, sizeof(recordPath), "%s/picker-configuration", resolved);
    if (pathLength < 0 || (size_t)pathLength >= sizeof(recordPath)) return NO;
    descriptor = open(recordPath, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
    if (descriptor < 0) return NO;
    written = write(descriptor, record, recordLength);
    (void)close(descriptor);
    return written == (ssize_t)recordLength && strcmp(record, "invalid\n") != 0 ? YES : NO;
}

BOOL DSHostWritePickerResponseProof(NSString *response, BOOL completed)
{
    char resolved[PATH_MAX];
    char recordPath[PATH_MAX];
    const char *responseName;
    char record[64];
    int pathLength;
    int recordLength;
    int descriptor;
    ssize_t written;

    if ([response isEqualToString:@"cancel"]) responseName = "cancel";
    else if ([response isEqualToString:@"fixture"]) responseName = "fixture";
    else if ([response isEqualToString:@"unsupported"]) responseName = "unsupported";
    else return NO;
    if (!DSHostProofPickerEnabled() || !ds_resolve_proof_channel(resolved)) return NO;
    pathLength = snprintf(recordPath, sizeof(recordPath), "%s/picker-response", resolved);
    if (pathLength < 0 || (size_t)pathLength >= sizeof(recordPath)) return NO;
    recordLength = snprintf(record, sizeof(record), "response=%s stage=%s\n", responseName,
                            completed ? "completed" : "scheduled");
    if (recordLength <= 0 || (size_t)recordLength >= sizeof(record)) return NO;
    descriptor = open(recordPath, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
    if (descriptor < 0) return NO;
    written = write(descriptor, record, (size_t)recordLength);
    (void)close(descriptor);
    return written == (ssize_t)recordLength ? YES : NO;
}

/* Write one bounded key=value proof record into the run-owned channel. The
 * write goes to a sibling temp file and is renamed into place, so the XCTest
 * reader never sees a truncated record. */
BOOL DSHostWriteNativeUIState(NSString *record)
{
    char resolved[PATH_MAX];
    char statePath[PATH_MAX];
    char tempPath[PATH_MAX];
    const char *text = record.UTF8String;
    size_t length;
    int pathLength;
    int tempLength;
    int descriptor;
    ssize_t written;
    BOOL ok;

    if (record == nil || text == NULL || !ds_resolve_proof_channel(resolved)) return NO;
    length = strlen(text);
    if (length == 0u || length > 4096u) return NO;
    pathLength = snprintf(statePath, sizeof(statePath), "%s/native-ui-state", resolved);
    tempLength = snprintf(tempPath, sizeof(tempPath), "%s/native-ui-state.tmp", resolved);
    if (pathLength < 0 || (size_t)pathLength >= sizeof(statePath) || tempLength < 0 ||
        (size_t)tempLength >= sizeof(tempPath)) {
        return NO;
    }
    descriptor = open(tempPath, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
    if (descriptor < 0) return NO;
    written = write(descriptor, text, length);
    (void)close(descriptor);
    ok = written == (ssize_t)length ? YES : NO;
    if (!ok) {
        (void)unlink(tempPath);
        return NO;
    }
    if (rename(tempPath, statePath) != 0) {
        (void)unlink(tempPath);
        return NO;
    }
    return YES;
}

/* Consume a one-shot command file the XCTest runner wrote. Only fixed
 * lower-case command names are accepted so the path cannot escape the channel. */
BOOL DSHostProofConsumeCommand(NSString *name)
{
    char resolved[PATH_MAX];
    char commandPath[PATH_MAX];
    const char *commandName = name.UTF8String;
    size_t index;
    size_t length;
    int pathLength;

    if (name == nil || commandName == NULL || !ds_resolve_proof_channel(resolved)) return NO;
    length = strlen(commandName);
    if (length == 0u || length > 64u) return NO;
    for (index = 0u; index < length; index++) {
        char character = commandName[index];

        if (!((character >= 'a' && character <= 'z') || (character >= '0' && character <= '9') || character == '-')) {
            return NO;
        }
    }
    pathLength = snprintf(commandPath, sizeof(commandPath), "%s/%s", resolved, commandName);
    if (pathLength < 0 || (size_t)pathLength >= sizeof(commandPath)) return NO;
    if (access(commandPath, F_OK) != 0) return NO;
    return unlink(commandPath) == 0 ? YES : NO;
}

static BOOL ds_wait_before_completion(uint64_t generation, const _Atomic uint64_t *currentGeneration)
{
    char resolved[PATH_MAX];
    char holdPath[PATH_MAX];
    char releasePath[PATH_MAX];
    char enteredPath[PATH_MAX];
    int descriptor;
    uint64_t deadline;

    if (!ds_resolve_proof_channel(resolved)) {
        return YES;
    }
    int holdLength = snprintf(holdPath, sizeof(holdPath), "%s/completion.hold", resolved);
    int releaseLength = snprintf(releasePath, sizeof(releasePath), "%s/completion.release", resolved);
    int enteredLength = snprintf(enteredPath, sizeof(enteredPath), "%s/completion.entered", resolved);
    if (holdLength < 0 || (size_t)holdLength >= sizeof(holdPath) || releaseLength < 0 ||
        (size_t)releaseLength >= sizeof(releasePath) || enteredLength < 0 ||
        (size_t)enteredLength >= sizeof(enteredPath) || access(holdPath, F_OK) != 0) {
        return YES;
    }
    descriptor = open(enteredPath, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
    if (descriptor < 0) {
        return YES;
    }
    (void)write(descriptor, "entered\n", 8u);
    (void)close(descriptor);
    deadline = ds_monotonic_ns();
    if (deadline == 0u || deadline > UINT64_MAX - UINT64_C(3000000000)) {
        return YES;
    }
    deadline += UINT64_C(3000000000);
    while (atomic_load_explicit(currentGeneration, memory_order_acquire) == generation &&
           access(holdPath, F_OK) == 0 && access(releasePath, F_OK) != 0 && ds_monotonic_ns() < deadline) {
        struct timespec pause = {.tv_sec = 0, .tv_nsec = 20000000L};
        while (nanosleep(&pause, &pause) != 0 && errno == EINTR) {
        }
    }
    return atomic_load_explicit(currentGeneration, memory_order_acquire) == generation ? YES : NO;
}

static void ds_write_proof_observation(uint64_t generation, const char *refusalCode, BOOL machineActive,
                                       BOOL framePublished, uint32_t queuedPCMFrames)
{
    char resolved[PATH_MAX];
    char observationPath[PATH_MAX];
    char tempPath[PATH_MAX];
    char record[160];
    const char *fixedResult = refusalCode == NULL ? "guest_running" :
                              strcmp(refusalCode, "load.size_unsupported") == 0 ? "load.size_unsupported" : "other";
    int pathLength;
    int tempLength;
    int recordLength;
    int descriptor;
    ssize_t written;
    BOOL ok;
    if (!ds_resolve_proof_channel(resolved)) {
        return;
    }
    pathLength = snprintf(observationPath, sizeof(observationPath), "%s/native-ui-observation", resolved);
    tempLength = snprintf(tempPath, sizeof(tempPath), "%s/native-ui-observation.tmp", resolved);
    if (pathLength < 0 || (size_t)pathLength >= sizeof(observationPath) || tempLength < 0 ||
        (size_t)tempLength >= sizeof(tempPath)) {
        return;
    }
    recordLength = snprintf(record, sizeof(record),
                            "generation=%llu result=%s machine_active=%u frame_published=%u pcm_queued=%u\n",
                            (unsigned long long)generation, fixedResult, machineActive ? 1u : 0u,
                            framePublished ? 1u : 0u, queuedPCMFrames);
    if (recordLength <= 0 || (size_t)recordLength >= sizeof(record)) {
        return;
    }
    /* Write the sibling temp file, then rename it into place so a polling
     * reader never sees a truncated observation record. */
    descriptor = open(tempPath, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
    if (descriptor < 0) {
        return;
    }
    written = write(descriptor, record, (size_t)recordLength);
    (void)close(descriptor);
    ok = written == (ssize_t)recordLength ? YES : NO;
    if (ok && rename(tempPath, observationPath) != 0) {
        (void)unlink(tempPath);
        return;
    }
    if (!ok) {
        (void)unlink(tempPath);
    }
}
#endif

static BOOL ds_guest_ready(const uint8_t *block)
{
    uint32_t sum = 0u;
    uint32_t i;
    uint16_t recorded;

    if (block[0] != 'D' || block[1] != 'S' || block[2] != 'V' || block[3] != '1' || block[4] != 0xA5u || block[5] != 0x5Au ||
        block[6] != 1u || block[7] != 1u || block[8] != 30u || block[9] != 1u || block[10] != 0u || block[11] != 0u ||
        block[12] != 1u || block[13] != 0u || block[14] != 0u || block[15] != 0u || block[0x10] != 0x50u || block[0x11] != 0u ||
        block[0x80] == 0u || block[0xFE] != 0x5Au || block[0xFF] != 0xA5u) {
        return NO;
    }
    for (i = 0u; i < 0xDAu; i++) {
        sum += block[6u + i];
    }
    recorded = (uint16_t)((uint16_t)block[0xE0] | ((uint16_t)block[0xE1] << 8u));
    return (uint16_t)sum == recorded ? YES : NO;
}

#if defined(DS_HOST_PROOF)
static uint16_t ds_proof_u16(const uint8_t *bytes)
{
    return (uint16_t)((uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8u));
}

static uint32_t ds_proof_u32(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8u) | ((uint32_t)bytes[2] << 16u) | ((uint32_t)bytes[3] << 24u);
}

/* Find the first raw DSVR record with an active row and return its first color
 * word. This is a proof-only observation of the fixture's palette cue; it is
 * never consulted by the production input or presentation paths. */
static BOOL ds_proof_raw_palette(const uint8_t *bytes, uint64_t length, uint32_t count, uint16_t *palette)
{
    uint64_t offset = 0u;
    uint32_t seen = 0u;

    if (bytes == NULL || palette == NULL) {
        return NO;
    }
    while (offset < length && seen < count) {
        const uint8_t *record;
        uint32_t recordBytes;
        uint32_t activeW;
        size_t colorOffset;

        if (length - offset < 64u) {
            return NO;
        }
        record = bytes + (size_t)offset;
        recordBytes = (uint32_t)ds_proof_u16(record + 16u);
        activeW = (uint32_t)ds_proof_u16(record + 24u);
        if (recordBytes < 64u || (uint64_t)recordBytes > length - offset || activeW > 682u) {
            return NO;
        }
        colorOffset = 64u + (size_t)activeW * 2u;
        if (activeW != 0u && colorOffset + 2u <= (size_t)recordBytes) {
            *palette = ds_proof_u16(record + colorOffset);
            return YES;
        }
        offset += (uint64_t)recordBytes;
        seen++;
    }
    return NO;
}

/* Peak unsigned sample of a PCM chunk, both channels, bounded by the count the
 * sink reported. */
static uint32_t ds_proof_pcm_peak(const uint8_t *bytes, uint32_t count)
{
    uint32_t peak = 0u;
    uint32_t i;

    if (bytes == NULL) {
        return 0u;
    }
    for (i = 0u; i < count * 2u; i++) {
        uint32_t sample = ds_proof_u32(bytes + (size_t)i * 4u);
        if (sample > peak) {
            peak = sample;
        }
    }
    return peak;
}
#endif

static uint8_t *ds_read_url(NSURL *url, size_t *outLength, BOOL *scopedAccess, const char **failure)
{
    struct stat info;
    uint8_t *bytes = NULL;
    size_t expected;
    size_t offset = 0u;
    int fd = -1;
    const char *path;

    *outLength = 0u;
    *scopedAccess = NO;
    *failure = "file_invalid";
    if (![url isFileURL]) {
        return NULL;
    }
    *scopedAccess = [url startAccessingSecurityScopedResource];
#if defined(DS_HOST_PROOF)
    if (*scopedAccess) {
        (void)atomic_fetch_add_explicit(&ds_proof_scoped_access, 1, memory_order_relaxed);
    }
#endif
    path = [url fileSystemRepresentation];
    if (path == NULL) {
        *failure = "file_path_invalid";
        goto done;
    }
    fd = open(path, O_RDONLY | O_CLOEXEC | O_NONBLOCK);
    if (fd < 0) {
        *failure = "file_open_failed";
        goto done;
    }
#if defined(DS_HOST_PROOF)
    (void)atomic_fetch_add_explicit(&ds_proof_fd_open, 1, memory_order_relaxed);
#endif
    if (fstat(fd, &info) != 0 || !S_ISREG(info.st_mode) || info.st_size < 0) {
        *failure = "file_type_invalid";
        goto done;
    }
    if ((uint64_t)info.st_size == 0u) {
        *failure = "load.empty";
        goto done;
    }
    if ((uint64_t)info.st_size > (uint64_t)DSHostROMCap + 513u || (uint64_t)info.st_size > (uint64_t)SIZE_MAX - 1u) {
        *failure = "load.too_large";
        goto done;
    }
    expected = (size_t)info.st_size;
    bytes = malloc(expected + 1u);
    if (bytes == NULL) {
        *failure = "out_of_memory";
        goto done;
    }
    while (offset < expected) {
        ssize_t received = read(fd, bytes + offset, expected - offset);
        if (received > 0) {
            offset += (size_t)received;
            continue;
        }
        if (received < 0 && errno == EINTR) {
            continue;
        }
        *failure = "file_short_read";
        free(bytes);
        bytes = NULL;
        goto done;
    }
    {
        uint8_t sentinel;
        ssize_t received;
        do {
            received = read(fd, &sentinel, 1u);
        } while (received < 0 && errno == EINTR);
        if (received != 0) {
            *failure = "file_grew";
            free(bytes);
            bytes = NULL;
            goto done;
        }
    }
    bytes[expected] = 0u;
    *outLength = expected;
    *failure = NULL;
#if defined(DS_HOST_PROOF)
    (void)atomic_fetch_add_explicit(&ds_proof_temp_buffers, 1, memory_order_relaxed);
#endif

done:
    if (fd >= 0) {
        (void)close(fd);
#if defined(DS_HOST_PROOF)
        (void)atomic_fetch_sub_explicit(&ds_proof_fd_open, 1, memory_order_relaxed);
#endif
    }
    return bytes;
}

static void ds_stop_scoped_access(NSURL *url, BOOL scopedAccess)
{
    if (scopedAccess) {
        [url stopAccessingSecurityScopedResource];
#if defined(DS_HOST_PROOF)
        (void)atomic_fetch_sub_explicit(&ds_proof_scoped_access, 1, memory_order_relaxed);
#endif
    }
}

static BOOL ds_alloc_aligned(void **out, size_t alignment, size_t bytes)
{
    if (out == NULL || alignment == 0u || (alignment & (alignment - 1u)) != 0u || bytes == 0u || alignment < sizeof(void *)) {
        return NO;
    }
    *out = NULL;
    return posix_memalign(out, alignment, bytes) == 0 && *out != NULL ? YES : NO;
}

static const char *ds_boot_machine(NSURL *url, void **machineMemory, size_t *machineMemorySize,
                                  duospool_machine **machine, BOOL *scopedAccess, const char **publicRefusal)
{
    size_t contentLength = 0u;
    size_t machineSize;
    size_t machineAlign;
    uint8_t *content = NULL;
    const char *failure = NULL;
    duospool_boot_request request;
    duospool_boot_result result;
    uint32_t status;

    *machineMemory = NULL;
    *machineMemorySize = 0u;
    *machine = NULL;
    *scopedAccess = NO;
    *publicRefusal = NULL;
    if (duospool_abi_version() != DUOSPOOL_ABI_VERSION) {
        return "abi_mismatch";
    }
    content = ds_read_url(url, &contentLength, scopedAccess, &failure);
    if (content == NULL) {
        return failure != NULL ? failure : "file_invalid";
    }
    machineSize = duospool_machine_size();
    machineAlign = duospool_machine_align();
    if (machineSize == 0u || machineAlign == 0u || machineAlign < sizeof(void *) ||
        (machineAlign & (machineAlign - 1u)) != 0u) {
        failure = "machine_layout_invalid";
        goto done;
    }
    if (!ds_alloc_aligned(machineMemory, machineAlign, machineSize)) {
        failure = "machine_memory_failed";
        goto done;
    }
    *machineMemorySize = machineSize;
    memset(&request, 0, sizeof(request));
    request.struct_size = (uint32_t)sizeof(request);
    request.profile_id = "pce-hucard-2btn";
    request.profile_rev = 1u;
    request.binding_count = (uint32_t)(sizeof(DSHostProfileBindings) / sizeof(DSHostProfileBindings[0]));
    request.bindings = DSHostProfileBindings;
    request.mapper = "plain";
    request.byte_order = DUOSPOOL_BYTE_ORDER_PCE;
    request.header = DUOSPOOL_HEADER_NONE;
    request.content = content;
    request.length = contentLength;
    memset(&result, 0, sizeof(result));
    status = duospool_boot(*machineMemory, *machineMemorySize, &request, &result);
    if (status != DUOSPOOL_OK || result.machine == NULL) {
        const char *name = duospool_refusal_name(status);
        failure = name != NULL ? name : "boot_refused";
        *publicRefusal = name;
        goto done;
    }
    *machine = result.machine;
    failure = NULL;

done:
    if (content != NULL) {
#if defined(DS_HOST_PROOF)
        (void)atomic_fetch_sub_explicit(&ds_proof_temp_buffers, 1, memory_order_relaxed);
#endif
        free(content);
    }
    return failure;
}

static BOOL ds_validate_sink(const duospool_sink *video, const duospool_sink *pcm)
{
    if (video->bytes > (uint64_t)DSHostVideoBytes ||
        video->seq != (uint64_t)video->count + (uint64_t)video->lost ||
        (video->count == 0u && video->bytes != 0u) || (video->count != 0u && video->bytes == 0u)) {
        return NO;
    }
    if (pcm->count > DSHostPCMFrames || pcm->bytes != (uint64_t)pcm->count * (uint64_t)DUOSPOOL_PCM_FRAME_BYTES ||
        pcm->seq != (uint64_t)pcm->count + (uint64_t)pcm->lost) {
        return NO;
    }
    return YES;
}

static NSData *ds_take_snapshot(DSFrameSnapshot *snapshot)
{
    size_t byteCount = (size_t)snapshot->width * (size_t)snapshot->height * 4u;
    void *pixels = snapshot->pixels;
    snapshot->pixels = NULL;
    return [NSData dataWithBytesNoCopy:pixels length:byteCount freeWhenDone:YES];
}

@implementation DSMachineSession

#if defined(DS_HOST_PROOF)
- (BOOL)enablePacing:(NSString *)scenario
{
    if (_paceEvents != NULL || ![@[@"i", @"neutral", @"ii", @"delayed"] containsObject:scenario]) {
        return NO;
    }
    _paceEvents = calloc(DSPaceCapacity, sizeof(*_paceEvents));
    if (_paceEvents == NULL) return NO;
    _paceScenario = [scenario copy];
    _paceLock = [[NSLock alloc] init];
    _paceStart = ds_monotonic_ns();
    _paceVideoDigest = UINT64_C(14695981039346656037);
    _paceAudioDigest = UINT64_C(14695981039346656037);
    return _paceStart != 0u;
}

- (void)recordPacingEvent:(DSPaceEvent)event
{
    [_paceLock lock];
    uint64_t now = ds_monotonic_ns();
    if (_paceCount == DSPaceCapacity || now < _paceStart) {
        _paceOverflow = YES;
    } else {
        event.ns = now - _paceStart;
        _paceEvents[_paceCount++] = event;
    }
    [_paceLock unlock];
}

- (void)recordPacingObservation:(DSHostObservation *)observation kind:(DSPaceKind)kind
{
    if (_paceEvents != NULL && observation.running && observation.frameRGBA != nil) {
        [self recordPacingEvent:(DSPaceEvent){.kind = kind, .generation = observation.generation,
            .mclk = observation.machineTime, .frame = observation.frameNumber,
            .origin = observation.pacingOrigin, .rgba = observation.pacingRGBA}];
    }
}

- (void)recordPacingDraw:(DSHostObservation *)observation
{
    [self recordPacingObservation:observation kind:DSPaceDraw];
}

- (NSString *)pacingTrace
{
    static const char *const kinds[] = {"chunk", "enqueue", "push", "frame", "replace", "receipt", "draw"};
    NSMutableString *out = [NSMutableString stringWithFormat:@"PACE_RUN scenario=%@ profile=pce-hucard-2btn@1 mapper=plain chunk_mclk=%u schedule=first_neutral_receipt clock=monotonic_ns mclk_hz=21477270 overflow=%u",
        _paceScenario, DSHostRunChunkMclk, _paceOverflow ? 1u : 0u];
    for (size_t i = 0u; i < sizeof(DSHostProfileBindings) / sizeof(DSHostProfileBindings[0]); i++) {
        [out appendFormat:@" %s=%s", DSHostProfileBindings[i].name, DSHostProfileBindings[i].value];
    }
    [out appendString:@"\n"];
    for (NSUInteger i = 0u; i < _paceCount; i++) {
        DSPaceEvent row = _paceEvents[i];
        [out appendFormat:@"PACE_EVENT %s %llu %llu %llu %llu %llu %08x %u %u %llu %llu %llu %llu\n",
            kinds[row.kind], (unsigned long long)row.generation, (unsigned long long)row.ns,
            (unsigned long long)row.mclk, (unsigned long long)row.frame, (unsigned long long)row.origin,
            row.rgba, row.mask, row.queued, (unsigned long long)row.lost, (unsigned long long)row.underflow,
            (unsigned long long)row.overflow, (unsigned long long)row.callbacks];
    }
    [out appendString:@"PACE_END\n"];
    [out appendFormat:@"PACE_MEDIA input_mclk=%llu end_mclk=%llu video_bytes=%llu audio_bytes=%llu video=%016llx audio=%016llx\n",
        (unsigned long long)_paceInputClock, (unsigned long long)_paceMediaClock,
        (unsigned long long)_paceVideoBytes, (unsigned long long)_paceAudioBytes,
        (unsigned long long)_paceVideoDigest, (unsigned long long)_paceAudioDigest];
    return out;
}

- (void)dealloc
{
    free(_paceEvents);
}
#endif

- (instancetype)initWithAudioOutput:(DSAudioOutput *)audioOutput updateHandler:(DSHostUpdateHandler)updateHandler
{
    self = [super init];
    if (self != nil) {
        dispatch_queue_attr_t attributes = dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL, QOS_CLASS_USER_INITIATED, 0);
        _worker = dispatch_queue_create("org.duospool.localplay.machine", attributes);
        _audioOutput = audioOutput;
        _updateHandler = [updateHandler copy];
        _deliveryLock = [[NSLock alloc] init];
        _deliveryScheduled = NO;
        _inputLock = [[NSLock alloc] init];
        _inputFIFOCount = 0u;
        _inputFIFOHead = 0u;
        _inputLastEnqueuedMask = 0u;
        _inputLastAppliedMask = UINT32_MAX;
        _inputLatestDesiredMask = 0u;
        _inputFocusLossPending = NO;
        _inputReconcilePending = YES;
        _inputGeneration = 0u;
        _inputQueuedTransitions = 0u;
        _inputLostTransitions = 0u;
        _inputAppliedTransitions = 0u;
        _inputAckTime = 0u;
        _inputAckGeneration = 0u;
        _inputAckMask = 0u;
        atomic_init(&_generation, 0u);
#if defined(DS_HOST_PROOF)
        _proofAckLog = [[NSMutableString alloc] init];
#endif
    }
    return self;
}

- (void)publishGeneration:(uint64_t)generation machineTime:(uint64_t)machineTime running:(BOOL)running
               refusalCode:(const char *)refusalCode frame:(NSData *)frame frameWidth:(uint16_t)frameWidth
               frameHeight:(uint16_t)frameHeight proofRefusalCode:(const char *)proofRefusalCode machineActive:(BOOL)machineActive
{
    BOOL guestReady = _guestReady;
    uint64_t rawVideoRecords = _rawVideoRecords;
    uint64_t rawPCMFrames = _rawPCMFrames;
    uint64_t frameNumber = _frameNumber;
    NSString *status = running ? @"Running" : @"Ready to play";
    NSString *refusal = refusalCode == NULL ? @"" : [NSString stringWithUTF8String:DSHostRefusalCopy];
    DSHostObservation *observation = [[DSHostObservation alloc] initWithGeneration:generation machineTime:machineTime
                                                                  rawVideoRecords:rawVideoRecords rawPCMFrames:rawPCMFrames
                                                                       frameNumber:frameNumber guestReady:guestReady running:running
                                                                          frameRGBA:frame frameWidth:frameWidth frameHeight:frameHeight
                                                                            status:status refusal:refusal];
#if defined(DS_HOST_PROOF)
    observation.pacingRGBA = _paceRGBA;
    observation.pacingOrigin = _paceOrigin;
    observation.proofRefusalCode = proofRefusalCode == NULL ? nil : [NSString stringWithUTF8String:proofRefusalCode];
    observation.proofMachineActive = machineActive;
    observation.proofFramePublished = frame != nil;
    observation.proofQueuedPCMFrames = [_audioOutput queuedFrameCount];
    observation.proofFixtureRead = _proofFixtureRead;
    observation.proofPadByte = _proofPadByte;
    observation.proofOutcomeByte = _proofOutcomeByte;
    observation.proofDirectionByte = _proofDirectionByte;
    observation.proofInputAckTime = _inputAckTime;
    observation.proofInputAckGeneration = _inputAckGeneration;
    observation.proofInputAckMask = _inputAckMask;
    observation.proofRawPalette = _proofRawPalette;
    observation.proofRawPaletteValid = _proofRawPaletteValid;
    observation.proofRawPCMNonzero = _proofRawPCMNonzero;
    observation.proofRawPCMPeak = _proofRawPCMPeak;
    observation.proofWorkerRunning = _proofWorkerRunning;
    observation.proofTempBufferActive = atomic_load_explicit(&ds_proof_temp_buffers, memory_order_relaxed) > 0 ? YES : NO;
    observation.proofScopedAccessActive = atomic_load_explicit(&ds_proof_scoped_access, memory_order_relaxed) > 0 ? YES : NO;
    observation.proofFDOpen = atomic_load_explicit(&ds_proof_fd_open, memory_order_relaxed);
    observation.proofPublishedFrames = _proofPublishedFrames;
    observation.proofStalePublications = atomic_load_explicit(&_proofStalePublications, memory_order_relaxed);
    observation.proofOldGenerationCallbacks = [_audioOutput staleCallbackCount];
    observation.proofReadyMclk = _proofReadyMclk;
    observation.proofAckLog = [_proofAckLog copy];
    [_inputLock lock];
    observation.proofInputQueuedTransitions = _inputQueuedTransitions;
    observation.proofInputLostTransitions = _inputLostTransitions;
    observation.proofInputAppliedTransitions = _inputAppliedTransitions;
    [_inputLock unlock];
    if (proofRefusalCode != NULL || (machineActive && frame != nil)) {
        ds_write_proof_observation(generation, proofRefusalCode, machineActive, frame != nil,
                                   observation.proofQueuedPCMFrames);
    }
#endif
    [_deliveryLock lock];
#if defined(DS_HOST_PROOF)
    [self recordPacingObservation:_pendingObservation kind:DSPaceReplace];
#endif
    _pendingObservation = observation;
    if (!_deliveryScheduled
#if defined(DS_HOST_PROOF)
        && !_paceWaitingForSuccessor
#endif
    ) {
        _deliveryScheduled = YES;
        dispatch_async(dispatch_get_main_queue(), ^{
            [self drainObservationMailbox];
        });
    }
    [_deliveryLock unlock];
}

- (void)drainObservationMailbox
{
    DSHostObservation *observation;

    [_deliveryLock lock];
#if defined(DS_HOST_PROOF)
    if (_paceWaitingForSuccessor) {
        _deliveryScheduled = NO;
        [_deliveryLock unlock];
        return;
    }
#endif
    observation = _pendingObservation;
    _pendingObservation = nil;
    [_deliveryLock unlock];

    if (observation != nil && atomic_load_explicit(&_generation, memory_order_acquire) == observation.generation) {
#if defined(DS_HOST_PROOF)
        [self recordPacingObservation:observation kind:DSPaceReceipt];
#endif
        _updateHandler(observation);
    } else if (observation != nil) {
#if defined(DS_HOST_PROOF)
        atomic_fetch_add_explicit(&_proofStalePublications, 1u, memory_order_relaxed);
#endif
    }

    [_deliveryLock lock];
    if (_pendingObservation != nil
#if defined(DS_HOST_PROOF)
        && !_paceWaitingForSuccessor
#endif
    ) {
        dispatch_async(dispatch_get_main_queue(), ^{
            [self drainObservationMailbox];
        });
    } else {
        _deliveryScheduled = NO;
    }
    [_deliveryLock unlock];
}

- (void)openURL:(NSURL *)url
{
    uint64_t generation = atomic_fetch_add_explicit(&_generation, 1u, memory_order_acq_rel) + 1u;
    [self clearInputStateForGeneration:generation];
    dispatch_async(dispatch_get_main_queue(), ^{
        if (atomic_load_explicit(&self->_generation, memory_order_acquire) == generation) {
            DSHostObservation *observation = [[DSHostObservation alloc] initWithGeneration:generation machineTime:0u
                                                                          rawVideoRecords:0u rawPCMFrames:0u frameNumber:0u
                                                                                 guestReady:NO running:NO frameRGBA:nil
                                                                                  frameWidth:0u frameHeight:0u status:@"Opening image…"
                                                                                    refusal:@""];
            self->_updateHandler(observation);
        }
    });
    dispatch_async(_worker, ^{
        [self runSelectedURL:url generation:generation reset:NO];
    });
}

- (void)reset
{
    uint64_t generation = atomic_fetch_add_explicit(&_generation, 1u, memory_order_acq_rel) + 1u;
    [self clearInputStateForGeneration:generation];
    dispatch_async(dispatch_get_main_queue(), ^{
        if (atomic_load_explicit(&self->_generation, memory_order_acquire) == generation) {
            DSHostObservation *observation = [[DSHostObservation alloc] initWithGeneration:generation machineTime:0u
                                                                          rawVideoRecords:0u rawPCMFrames:0u frameNumber:0u
                                                                                 guestReady:NO running:NO frameRGBA:nil
                                                                                  frameWidth:0u frameHeight:0u status:@"Restarting guest…"
                                                                                    refusal:@""];
            self->_updateHandler(observation);
        }
    });
    dispatch_async(_worker, ^{
        NSURL *selectedURL = self->_activeURL;
        if (selectedURL == nil) {
            [self publishGeneration:generation machineTime:0u running:NO refusalCode:"reset_without_url" frame:nil frameWidth:0u frameHeight:0u
                    proofRefusalCode:NULL machineActive:NO];
            return;
        }
        [self runSelectedURL:selectedURL generation:generation reset:YES];
    });
}

- (void)syncInputGenerationLocked:(uint64_t)generation
{
    if (_inputGeneration == generation) {
        return;
    }
    _inputFIFOCount = 0u;
    _inputFIFOHead = 0u;
    _inputLastEnqueuedMask = 0u;
    _inputLastAppliedMask = UINT32_MAX;
    _inputLatestDesiredMask = 0u;
    _inputFocusLossPending = NO;
    _inputReconcilePending = YES;
    _inputGeneration = generation;
}

- (void)clearInputStateForGeneration:(uint64_t)generation
{
    [_inputLock lock];
    _inputGeneration = generation;
    _inputFIFOCount = 0u;
    _inputFIFOHead = 0u;
    _inputLastEnqueuedMask = 0u;
    _inputLastAppliedMask = UINT32_MAX;
    _inputLatestDesiredMask = 0u;
    _inputFocusLossPending = NO;
    _inputReconcilePending = YES;
    [_inputLock unlock];
}

/* Ordinary key level: preserve arrival order so two masks queued before a run
 * are applied on two successive runs. A repeated level is a no-op. */
- (void)enqueueInputMask:(uint32_t)mask
{
    uint64_t generation = atomic_load_explicit(&_generation, memory_order_acquire);

    [_inputLock lock];
    [self syncInputGenerationLocked:generation];
    if (mask == _inputLastEnqueuedMask) {
        [_inputLock unlock];
        return;
    }
    _inputLastEnqueuedMask = mask;
    _inputLatestDesiredMask = mask;
    if (_inputFIFOCount < (uint32_t)DSHostInputFIFOCapacity) {
        uint32_t tail = (_inputFIFOHead + _inputFIFOCount) % (uint32_t)DSHostInputFIFOCapacity;
        _inputFIFO[tail] = mask;
        _inputFIFOCount++;
        _inputQueuedTransitions++;
#if defined(DS_HOST_PROOF)
        if (_paceEvents != NULL) {
            [_deliveryLock lock];
            _paceWaitingForSuccessor = [_paceScenario isEqualToString:@"delayed"];
            [_deliveryLock unlock];
            [self recordPacingEvent:(DSPaceEvent){.kind = DSPaceEnqueue, .generation = generation, .mask = mask}];
        }
#endif
    } else {
        /* Ordinary saturation: keep the newest authoritative level and
         * reconcile it after the queue drains, counting the dropped level. */
        _inputLostTransitions++;
        _inputReconcilePending = YES;
    }
    [_inputLock unlock];
}

/* Focus loss: abandoned queued masks are discarded and a zero is applied at the
 * next positive boundary even when the FIFO was full. */
- (void)enqueueFocusLoss
{
    uint64_t generation = atomic_load_explicit(&_generation, memory_order_acquire);

    [_inputLock lock];
    [self syncInputGenerationLocked:generation];
    _inputFIFOCount = 0u;
    _inputFIFOHead = 0u;
    _inputLastEnqueuedMask = 0u;
    _inputLatestDesiredMask = 0u;
    _inputReconcilePending = NO;
    _inputFocusLossPending = YES;
    [_inputLock unlock];
}

- (BOOL)takeInputMaskForGeneration:(uint64_t)generation mask:(uint32_t *)mask
{
    BOOL hasMask = NO;

    [_inputLock lock];
    if (_inputGeneration != generation) {
        [_inputLock unlock];
        return NO;
    }
    if (_inputFocusLossPending) {
        *mask = 0u;
        _inputFocusLossPending = NO;
        _inputLastAppliedMask = 0u;
        _inputAppliedTransitions++;
        hasMask = YES;
    } else if (_inputFIFOCount > 0u) {
        *mask = _inputFIFO[_inputFIFOHead];
        _inputFIFOHead = (_inputFIFOHead + 1u) % (uint32_t)DSHostInputFIFOCapacity;
        _inputFIFOCount--;
        _inputLastAppliedMask = *mask;
        _inputAppliedTransitions++;
        hasMask = YES;
    } else if (_inputReconcilePending && _inputLatestDesiredMask != _inputLastAppliedMask) {
        *mask = _inputLatestDesiredMask;
        _inputReconcilePending = NO;
        _inputLastAppliedMask = *mask;
        _inputAppliedTransitions++;
        hasMask = YES;
    } else if (_inputReconcilePending) {
        _inputReconcilePending = NO;
    }
    [_inputLock unlock];
    return hasMask;
}

- (void)recordInputAckForGeneration:(uint64_t)generation time:(uint64_t)machineTime mask:(uint32_t)mask
{
    _inputAckTime = machineTime;
    _inputAckGeneration = generation;
    _inputAckMask = mask;
#if defined(DS_HOST_PROOF)
    if (_proofAckLog.length < 2048u) {
        [_proofAckLog appendFormat:@"%u:%llu:%llu;", mask, (unsigned long long)generation,
                                   (unsigned long long)machineTime];
    }
#endif
}

- (void)stopWithCompletion:(dispatch_block_t)completion
{
    uint64_t generation = atomic_fetch_add_explicit(&_generation, 1u, memory_order_acq_rel) + 1u;
    [self clearInputStateForGeneration:generation];
    dispatch_async(_worker, ^{
        self->_activeURL = nil;
        self->_guestReady = NO;
        self->_latestFrame = nil;
        self->_rawVideoRecords = 0u;
        self->_rawPCMFrames = 0u;
        self->_machineTime = 0u;
        self->_frameNumber = 0u;
        dispatch_sync(dispatch_get_main_queue(), ^{
            [self->_audioOutput stopAndClear];
        });
        [self publishGeneration:generation machineTime:0u running:NO refusalCode:NULL frame:nil frameWidth:0u frameHeight:0u
                proofRefusalCode:NULL machineActive:NO];
        dispatch_async(dispatch_get_main_queue(), completion);
    });
}

- (void)runSelectedURL:(NSURL *)url generation:(uint64_t)generation reset:(BOOL)reset
{
    void *machineMemory = NULL;
    size_t machineMemorySize = 0u;
    duospool_machine *machine = NULL;
    BOOL scopedAccess = NO;
    const char *failure;
    const char *publicBootRefusal = NULL;
    __block BOOL audioStarted = NO;
    uint8_t *videoBytes = NULL;
    uint8_t *pcmBytes = NULL;
    DSFrameAssembler assembler;
    BOOL assemblerReady = NO;
#if defined(DS_HOST_PROOF)
    BOOL completionBarrierPassed = NO;
#endif
    NSData *newFrame = nil;
    uint16_t newWidth = 0u;
    uint16_t newHeight = 0u;
    uint64_t runDeadline = ds_monotonic_ns();
    const uint64_t runPeriodNs = (uint64_t)DSHostRunChunkMclk * UINT64_C(1000000000) / UINT64_C(21477270);
    dispatch_block_t startAudio = ^{
        NSString *audioError = nil;
        audioStarted = [self->_audioOutput start:&audioError];
    };

    (void)reset;
    memset(&assembler, 0, sizeof(assembler));
#if defined(DS_HOST_PROOF)
    self->_proofWorkerRunning = YES;
#endif
    self->_activeURL = nil;
    self->_guestReady = NO;
    self->_latestFrame = nil;
    self->_rawVideoRecords = 0u;
    self->_rawPCMFrames = 0u;
    self->_machineTime = 0u;
    self->_frameNumber = 0u;
#if defined(DS_HOST_PROOF)
    self->_proofFixtureRead = NO;
    self->_proofPadByte = 0u;
    self->_proofOutcomeByte = 0u;
    self->_proofDirectionByte = 0u;
    self->_proofRawPalette = 0u;
    self->_proofRawPaletteValid = NO;
    self->_proofRawPCMNonzero = NO;
    self->_proofRawPCMPeak = 0u;
    self->_proofReadyMclk = 0u;
#endif

    failure = ds_boot_machine(url, &machineMemory, &machineMemorySize, &machine, &scopedAccess, &publicBootRefusal);
    ds_stop_scoped_access(url, scopedAccess);
    scopedAccess = NO;
    if (failure != NULL || machine == NULL) {
        goto done;
    }
    if (!ds_alloc_aligned((void **)&videoBytes, DUOSPOOL_SINK_ALIGN, (size_t)DSHostVideoBytes) ||
        !ds_alloc_aligned((void **)&pcmBytes, DUOSPOOL_SINK_ALIGN,
                          (size_t)DSHostPCMFrames * (size_t)DUOSPOOL_PCM_FRAME_BYTES) ||
        !DSFrameAssemblerInit(&assembler, (uint32_t)DSHostVideoBytes)) {
        failure = "host_buffers_invalid";
        goto done;
    }
    assemblerReady = YES;
    self->_activeURL = url;
    dispatch_sync(dispatch_get_main_queue(), startAudio);
    if (!audioStarted) {
        failure = "audio_start_failed";
        goto done;
    }

    while (atomic_load_explicit(&self->_generation, memory_order_acquire) == generation) {
        duospool_sink sinks[2];
        duospool_run_request request;
        duospool_run_result result;
        uint8_t readyBlock[DSHostReadyBlockBytes];
        uint8_t rawPad = 0u;
        uint64_t runStart = self->_machineTime;
        uint64_t nextBound;
        uint32_t status;
        int frameResult;
        DSFrameSnapshot snapshot;

        memset(videoBytes, 0, (size_t)DSHostVideoBytes);
        memset(pcmBytes, 0, (size_t)DSHostPCMFrames * (size_t)DUOSPOOL_PCM_FRAME_BYTES);
        memset(sinks, 0, sizeof(sinks));
        sinks[0].struct_size = (uint32_t)sizeof(sinks[0]);
        sinks[0].kind = DUOSPOOL_SINK_VIDEO;
        sinks[0].capacity = (uint32_t)DSHostVideoBytes;
        sinks[0].data = videoBytes;
        sinks[1].struct_size = (uint32_t)sizeof(sinks[1]);
        sinks[1].kind = DUOSPOOL_SINK_PCM;
        sinks[1].capacity = (uint32_t)DSHostPCMFrames;
        sinks[1].data = pcmBytes;
        if (self->_machineTime > UINT64_MAX - (uint64_t)DSHostRunChunkMclk) {
            failure = "machine_time_overflow";
            break;
        }
        nextBound = self->_machineTime + (uint64_t)DSHostRunChunkMclk;
        memset(&request, 0, sizeof(request));
        request.struct_size = (uint32_t)sizeof(request);
        request.until_mclk = nextBound;
        request.sink_count = 2u;
        request.sinks = sinks;
        memset(&result, 0, sizeof(result));
        status = duospool_run(machine, &request, &result);
        if (status != DUOSPOOL_OK || result.reason != DUOSPOOL_RUN_UNTIL || result.machine_time <= self->_machineTime || result.steps == 0u ||
            result.machine_time < nextBound) {
            failure = "machine_run_failed";
            break;
        }
        self->_machineTime = result.machine_time;
        if (!ds_validate_sink(&sinks[0], &sinks[1])) {
            failure = "sink_counters_invalid";
            break;
        }
        self->_rawVideoRecords += sinks[0].count;
        self->_rawPCMFrames += sinks[1].count;
        if (duospool_peek_ram(machine, DSHostReadyBlockOffset, readyBlock, DSHostReadyBlockBytes) != DUOSPOOL_OK) {
            failure = "fixture_readiness_failed";
            break;
        }
        if (!self->_guestReady && ds_guest_ready(readyBlock)) {
            if (self->_machineTime > UINT64_C(1000000)) {
                failure = "fixture_readiness_too_late";
                break;
            }
            if (duospool_peek_ram(machine, DSHostPadOffset, &rawPad, 1u) != DUOSPOOL_OK || rawPad != DSHostNeutralPad) {
                failure = "fixture_neutral_pad_wrong";
                break;
            }
#if defined(DS_HOST_PROOF)
            self->_proofReadyMclk = self->_machineTime;
#endif
            self->_guestReady = YES;
        }
        if (![self->_audioOutput pushPCMBytes:pcmBytes byteCount:sinks[1].bytes frameCount:sinks[1].count
                                          lost:sinks[1].lost seq:sinks[1].seq first:sinks[1].first
                                      startMclk:runStart endMclk:result.machine_time]) {
            failure = "pcm_counters_invalid";
            break;
        }
#if defined(DS_HOST_PROOF)
        if (self->_paceEvents != NULL) {
            [self recordPacingEvent:(DSPaceEvent){.kind = DSPaceChunk, .generation = generation,
                .mclk = self->_machineTime, .origin = runStart, .queued = [self->_audioOutput queuedFrameCount],
                .lost = sinks[1].lost, .underflow = [self->_audioOutput underflowFrameCount],
                .overflow = [self->_audioOutput overflowFrameCount], .callbacks = [self->_audioOutput callbackCount]}];
            if (runStart < UINT64_C(10738635)) {
                self->_paceMediaClock = self->_machineTime;
                self->_paceVideoBytes += sinks[0].bytes;
                self->_paceAudioBytes += sinks[1].bytes;
                self->_paceVideoDigest = ds_pacing_digest(self->_paceVideoDigest, videoBytes, (size_t)sinks[0].bytes);
                self->_paceAudioDigest = ds_pacing_digest(self->_paceAudioDigest, pcmBytes, (size_t)sinks[1].bytes);
            }
        }
#endif
        memset(&snapshot, 0, sizeof(snapshot));
        frameResult = DSFrameAssemblerAppend(&assembler, &sinks[0], &snapshot);
        if (frameResult < 0) {
            failure = "video_record_invalid";
            break;
        }
        if (frameResult > 0) {
#if defined(DS_HOST_PROOF)
            if (self->_paceEvents != NULL) {
                uint32_t rgba = 0u;
                if (snapshot.width > 24u && snapshot.height > 17u) {
                    const uint8_t *pixel = (const uint8_t *)snapshot.pixels + (17u * snapshot.width + 24u) * 4u;
                    rgba = ((uint32_t)pixel[0] << 24u) | ((uint32_t)pixel[1] << 16u) |
                           ((uint32_t)pixel[2] << 8u) | pixel[3];
                }
                self->_paceRGBA = rgba;
                self->_paceOrigin = snapshot.originMclk;
                [self recordPacingEvent:(DSPaceEvent){.kind = DSPaceFrame, .generation = generation,
                    .mclk = self->_machineTime, .frame = snapshot.frameNumber, .origin = snapshot.originMclk,
                    .rgba = rgba, .mask = self->_paceMask}];
                if (self->_paceMask == 1u && rgba == UINT32_C(0xff0000ff) && ++self->_paceResponsive == 2u) {
                    [self->_deliveryLock lock];
                    self->_paceWaitingForSuccessor = NO;
                    [self->_deliveryLock unlock];
                }
            }
#endif
            newFrame = ds_take_snapshot(&snapshot);
            newWidth = snapshot.width;
            newHeight = snapshot.height;
            self->_frameNumber = snapshot.frameNumber;
            DSFrameSnapshotDestroy(&snapshot);
            if (newFrame == nil) {
                failure = "frame_allocation_failed";
                break;
            }
            self->_latestFrame = newFrame;
            self->_frameWidth = newWidth;
            self->_frameHeight = newHeight;
#if defined(DS_HOST_PROOF)
            self->_proofPublishedFrames++;
#endif
        }
        {
            uint32_t inputMask = 0u;

            if ([self takeInputMaskForGeneration:generation mask:&inputMask]) {
                duospool_input_event event;
                event.at = self->_machineTime;
                event.port = 1u;
                event.mask = inputMask;
                if (duospool_input_push(machine, &event, 1u) != DUOSPOOL_OK) {
                    failure = "input_push_failed";
                    break;
                }
                [self recordInputAckForGeneration:generation time:self->_machineTime mask:inputMask];
#if defined(DS_HOST_PROOF)
                if (self->_paceEvents != NULL && inputMask != 0u) {
                    self->_paceMask = inputMask;
                    self->_paceInputClock = self->_machineTime;
                    [self recordPacingEvent:(DSPaceEvent){.kind = DSPacePush, .generation = generation,
                        .mclk = self->_machineTime, .mask = inputMask}];
                }
#endif
            }
        }
#if defined(DS_HOST_PROOF)
        if (self->_guestReady) {
            uint8_t padState[3];
            if (duospool_peek_ram(machine, DSHostPadOffset, padState, 3u) == DUOSPOOL_OK) {
                self->_proofPadByte = padState[0];
                self->_proofOutcomeByte = padState[1];
                self->_proofDirectionByte = padState[2];
                self->_proofFixtureRead = YES;
            }
        }
        {
            uint16_t palette = 0u;
            uint32_t peak;

            if (ds_proof_raw_palette(videoBytes, (uint64_t)sinks[0].bytes, sinks[0].count, &palette)) {
                self->_proofRawPalette = palette;
                self->_proofRawPaletteValid = YES;
            }
            peak = ds_proof_pcm_peak(pcmBytes, sinks[1].count);
            if (peak > self->_proofRawPCMPeak) {
                self->_proofRawPCMPeak = peak;
            }
            if (peak != 0u) {
                self->_proofRawPCMNonzero = YES;
            }
        }
#endif
#if defined(DS_HOST_PROOF)
        if (!completionBarrierPassed && self->_guestReady && self->_latestFrame != nil) {
            completionBarrierPassed = YES;
            if (!ds_wait_before_completion(generation, &self->_generation)) {
                failure = "session_stopped";
                break;
            }
        }
#endif
        [self publishGeneration:generation machineTime:self->_machineTime running:YES refusalCode:NULL frame:self->_latestFrame
                     frameWidth:self->_frameWidth frameHeight:self->_frameHeight proofRefusalCode:NULL machineActive:YES];
        runDeadline = DSHostAdvanceDeadline(runDeadline, runPeriodNs, ds_monotonic_ns());
        if (runDeadline == 0u) {
            failure = "host_clock_unavailable";
            break;
        }
        ds_wait_until_ns(runDeadline);
    }
    if (failure == NULL) {
        failure = "session_stopped";
    }

done:
#if defined(DS_HOST_PROOF)
    self->_proofWorkerRunning = NO;
#endif
    if (scopedAccess) {
        ds_stop_scoped_access(url, scopedAccess);
        scopedAccess = NO;
    }
    if (assemblerReady) {
        DSFrameAssemblerDestroy(&assembler);
    }
    free(videoBytes);
    free(pcmBytes);
    dispatch_sync(dispatch_get_main_queue(), ^{
        [self->_audioOutput stopAndClear];
    });
    if (machineMemory != NULL) {
        free(machineMemory);
        machine = NULL;
    }
    if (failure != NULL && strcmp(failure, "session_stopped") != 0) {
#if defined(DS_HOST_PROOF)
        if (!completionBarrierPassed && !ds_wait_before_completion(generation, &self->_generation)) {
            failure = "session_stopped";
        }
#endif
    }
    if (failure != NULL && strcmp(failure, "session_stopped") != 0) {
        self->_activeURL = nil;
        self->_guestReady = NO;
        self->_latestFrame = nil;
        self->_rawVideoRecords = 0u;
        self->_rawPCMFrames = 0u;
        self->_machineTime = 0u;
        self->_frameNumber = 0u;
        [self publishGeneration:generation machineTime:0u running:NO refusalCode:failure frame:nil frameWidth:0u frameHeight:0u
                proofRefusalCode:(publicBootRefusal != NULL ? publicBootRefusal : failure) machineActive:machine != NULL];
    }
}

@end
