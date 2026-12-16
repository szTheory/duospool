/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
#import <AppKit/AppKit.h>
#import <AVFoundation/AVFoundation.h>
#import <duospool/duospool.h>

#include "AudioRender.h"

#include <stdatomic.h>
#include <stdint.h>

NS_ASSUME_NONNULL_BEGIN

enum {
    DSHostVideoBytes = 96 * 1024,
    DSHostFrameMaxLines = 263,
    DSHostFrameMaxWidth = 682
};

typedef struct DSVideoCursor {
    BOOL collecting;
    uint32_t frameNumber;
    uint16_t frameLines;
    uint16_t nextLine;
    uint64_t originMclk;
    uint64_t nextOriginMclk;
} DSVideoCursor;

typedef struct DSFrameAssembler {
    uint8_t *rgba;
    uint16_t rowWidths[DSHostFrameMaxLines];
    DSVideoCursor cursor;
    uint32_t capacity;
    uint16_t maxWidth;
    uint32_t publishedFrames;
    uint64_t lostRecords;
} DSFrameAssembler;

typedef struct DSFrameSnapshot {
    uint8_t *pixels;
    uint16_t width;
    uint16_t height;
    uint32_t frameNumber;
    uint64_t originMclk;
} DSFrameSnapshot;

BOOL DSFrameAssemblerInit(DSFrameAssembler *assembler, uint32_t capacity);
void DSFrameAssemblerReset(DSFrameAssembler *assembler);
void DSFrameAssemblerDestroy(DSFrameAssembler *assembler);
/* Validate one whole sink batch before publishing. Returns -1 for a typed
 * refusal, 0 for an accepted batch without a new frame, 1 when snapshot holds
 * a newly published complete frame. snapshot is zeroed on every call. */
int DSFrameAssemblerAppend(DSFrameAssembler *assembler, const duospool_sink *video, DSFrameSnapshot *snapshot);
void DSFrameSnapshotDestroy(DSFrameSnapshot *snapshot);

@interface DSAudioOutput : NSObject
- (instancetype)init;
- (BOOL)start:(NSString * _Nullable * _Nullable)error;
- (void)stopAndClear;
- (BOOL)pushPCMBytes:(const uint8_t *)bytes byteCount:(uint64_t)byteCount frameCount:(uint32_t)count lost:(uint32_t)lost
                 seq:(uint64_t)seq first:(uint64_t)first startMclk:(uint64_t)startMclk endMclk:(uint64_t)endMclk;
- (uint64_t)callbackCount;
- (uint64_t)consumedFrameCount;
- (uint64_t)underflowFrameCount;
- (uint64_t)overflowFrameCount;
- (uint64_t)coreLostFrameCount;
- (uint32_t)queuedFrameCount;
#if defined(DS_HOST_PROOF)
- (uint64_t)staleCallbackCount;
- (uint64_t)inFlightCallbackCount;
- (OSStatus)proofRenderBlock:(BOOL *)isSilence frameCount:(AVAudioFrameCount)frameCount outputData:(AudioBufferList *)outputData;
- (BOOL)proofStarted;
- (BOOL)enablePacingAudioLog;
- (NSString *)pacingAudioLog;
- (BOOL)enableAudioDiagnosis;
- (NSString *)audioDiagnosisLog;
- (uint32_t)proofGeneration;
- (BOOL)proofQuiesceTimedOut;
#endif
@end

#if defined(DS_HOST_PROOF)
/* A fixture-proof-only, device-free audio-start refusal used by the isolated
 * media controls before source-node or engine graph construction. */
extern int DSHostProofFailAudioStart;
#endif

@interface DSHostObservation : NSObject
@property(nonatomic, readonly) uint64_t generation;
@property(nonatomic, readonly) uint64_t machineTime;
@property(nonatomic, readonly) uint64_t rawVideoRecords;
@property(nonatomic, readonly) uint64_t rawPCMFrames;
@property(nonatomic, readonly) uint64_t frameNumber;
@property(nonatomic, readonly) BOOL guestReady;
@property(nonatomic, readonly) BOOL running;
@property(nonatomic, readonly, nullable) NSData *frameRGBA;
@property(nonatomic, readonly) uint16_t frameWidth;
@property(nonatomic, readonly) uint16_t frameHeight;
@property(nonatomic, readonly) NSString *status;
@property(nonatomic, readonly) NSString *refusal;
/* Populated only by the fixture proof build; never shown in the player UI. */
@property(nonatomic, readonly, nullable) NSString *proofRefusalCode;
@property(nonatomic, readonly) BOOL proofMachineActive;
@property(nonatomic, readonly) BOOL proofFramePublished;
@property(nonatomic, readonly) uint32_t proofQueuedPCMFrames;
#if defined(DS_HOST_PROOF)
@property(nonatomic, readonly) BOOL proofFixtureRead;
@property(nonatomic, readonly) uint8_t proofPadByte;
@property(nonatomic, readonly) uint8_t proofOutcomeByte;
@property(nonatomic, readonly) uint8_t proofDirectionByte;
@property(nonatomic, readonly) uint64_t proofInputAckTime;
@property(nonatomic, readonly) uint64_t proofInputAckGeneration;
@property(nonatomic, readonly) uint32_t proofInputAckMask;
@property(nonatomic, readonly) uint64_t proofInputQueuedTransitions;
@property(nonatomic, readonly) uint64_t proofInputLostTransitions;
@property(nonatomic, readonly) uint64_t proofInputAppliedTransitions;
@property(nonatomic, readonly) uint16_t proofRawPalette;
@property(nonatomic, readonly) BOOL proofRawPaletteValid;
@property(nonatomic, readonly) BOOL proofRawPCMNonzero;
@property(nonatomic, readonly) uint32_t proofRawPCMPeak;
/* Lifecycle ownership counters (plan 12-05-01; T-12-12): zero means the host
 * holds no borrowed resource of that kind after a teardown. */
@property(nonatomic, readonly) BOOL proofWorkerRunning;
@property(nonatomic, readonly) BOOL proofTempBufferActive;
@property(nonatomic, readonly) BOOL proofScopedAccessActive;
@property(nonatomic, readonly) int32_t proofFDOpen;
@property(nonatomic, readonly) uint64_t proofPublishedFrames;
@property(nonatomic, readonly) uint64_t proofStalePublications;
@property(nonatomic, readonly) uint64_t proofOldGenerationCallbacks;
@property(nonatomic, readonly) uint64_t proofReadyMclk;
@property(nonatomic, readonly) NSString *proofAckLog;
@property(nonatomic, readonly) uint32_t pacingRGBA;
@property(nonatomic, readonly) uint64_t pacingOrigin;
#endif
- (instancetype)initWithGeneration:(uint64_t)generation machineTime:(uint64_t)machineTime
                  rawVideoRecords:(uint64_t)rawVideoRecords rawPCMFrames:(uint64_t)rawPCMFrames
                       frameNumber:(uint64_t)frameNumber guestReady:(BOOL)guestReady running:(BOOL)running
                          frameRGBA:(nullable NSData *)frameRGBA frameWidth:(uint16_t)frameWidth
                        frameHeight:(uint16_t)frameHeight status:(NSString *)status refusal:(NSString *)refusal;
@end

@interface DSGuestView : NSView
@property(nonatomic, readonly) uint64_t presentationCount;
@property(nonatomic, copy, nullable) void (^inputMaskHandler)(uint32_t mask);
@property(nonatomic, copy, nullable) dispatch_block_t focusLossHandler;
- (void)showIdleMessage;
- (void)clearGuestImage;
- (void)setFrameRGBA:(nullable NSData *)pixels width:(uint16_t)width height:(uint16_t)height;
@end

uint64_t DSHostAdvanceDeadline(uint64_t previous, uint64_t period, uint64_t now);

typedef void (^DSHostUpdateHandler)(DSHostObservation *observation);

@interface DSMachineSession : NSObject
- (instancetype)initWithAudioOutput:(DSAudioOutput *)audioOutput updateHandler:(DSHostUpdateHandler)updateHandler;
- (void)openURL:(NSURL *)url;
- (void)reset;
- (void)enqueueInputMask:(uint32_t)mask;
- (void)enqueueFocusLoss;
- (void)stopWithCompletion:(dispatch_block_t)completion;
#if defined(DS_HOST_PROOF)
/* Enable on a fresh session before opening the authored fixture. Read only after stop. */
- (BOOL)enablePacing:(NSString *)scenario;
- (void)recordPacingDraw:(DSHostObservation *)observation;
- (NSString *)pacingTrace;
#endif
@end

#if defined(DS_HOST_PROOF)
BOOL DSHostProofPickerEnabled(void);
BOOL DSHostProofPickerURLIsOwned(NSURL *url);
BOOL DSHostWritePickerConfigurationProof(BOOL canChooseFiles, BOOL canChooseDirectories,
                                         BOOL allowsMultipleSelection, BOOL canCreateDirectories,
                                         NSString *title, NSString *prompt);
BOOL DSHostWritePickerResponseProof(NSString *response, BOOL completed);
/* Write one bounded key=value proof record to the run-owned channel. */
BOOL DSHostWriteNativeUIState(NSString *record);
/* Consume a one-shot command file the XCTest runner wrote; YES once. */
BOOL DSHostProofConsumeCommand(NSString *name);
#endif

NS_ASSUME_NONNULL_END
