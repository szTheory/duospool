/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
#import <AppKit/AppKit.h>
#import <AVFoundation/AVFoundation.h>
#import <duospool/duospool.h>

#include <stdatomic.h>
#include <stdint.h>

NS_ASSUME_NONNULL_BEGIN

enum {
    DSHostVideoBytes = 96 * 1024,
    DSHostPCMFrames = 192,
    DSHostAudioRingFrames = 8192,
    DSHostFrameMaxLines = 263,
    DSHostFrameMaxWidth = 682,
    DSHostFrameAssemblerBytes = 768 * 1024
};

typedef struct DSFrameAssembler {
    uint8_t *rgba;
    uint16_t rowWidths[DSHostFrameMaxLines];
    uint32_t frameNumber;
    uint64_t originMclk;
    uint16_t frameLines;
    uint16_t nextLine;
    uint16_t maxWidth;
    size_t recordBytes;
    BOOL collecting;
} DSFrameAssembler;

typedef struct DSFrameSnapshot {
    uint8_t *pixels;
    uint16_t width;
    uint16_t height;
    uint32_t frameNumber;
    uint64_t originMclk;
} DSFrameSnapshot;

BOOL DSFrameAssemblerInit(DSFrameAssembler *assembler);
void DSFrameAssemblerReset(DSFrameAssembler *assembler);
void DSFrameAssemblerDestroy(DSFrameAssembler *assembler);
int DSFrameAssemblerAppend(DSFrameAssembler *assembler, const uint8_t *bytes, size_t length, uint32_t count,
                           DSFrameSnapshot *snapshot);
void DSFrameSnapshotDestroy(DSFrameSnapshot *snapshot);

typedef struct DSAudioRing {
    float stereo[DSHostAudioRingFrames][2];
    _Atomic uint32_t readCursor;
    _Atomic uint32_t writeCursor;
    _Atomic uint64_t callbacks;
    _Atomic uint64_t underflowFrames;
    _Atomic uint64_t overflowFrames;
} DSAudioRing;

@interface DSAudioOutput : NSObject
- (instancetype)init;
- (BOOL)start:(NSString * _Nullable * _Nullable)error;
- (void)stopAndClear;
- (void)pushPCMBytes:(const uint8_t *)bytes frameCount:(uint32_t)count;
- (uint64_t)callbackCount;
- (uint64_t)underflowFrameCount;
- (uint64_t)overflowFrameCount;
- (uint32_t)queuedFrameCount;
@end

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

typedef void (^DSHostUpdateHandler)(DSHostObservation *observation);

@interface DSMachineSession : NSObject
- (instancetype)initWithAudioOutput:(DSAudioOutput *)audioOutput updateHandler:(DSHostUpdateHandler)updateHandler;
- (void)openURL:(NSURL *)url;
- (void)reset;
- (void)enqueueInputMask:(uint32_t)mask;
- (void)enqueueFocusLoss;
- (void)stopWithCompletion:(dispatch_block_t)completion;
@end

#if defined(DS_HOST_PROOF)
BOOL DSHostProofPickerEnabled(void);
BOOL DSHostProofPickerURLIsOwned(NSURL *url);
BOOL DSHostWritePickerConfigurationProof(BOOL canChooseFiles, BOOL canChooseDirectories,
                                         BOOL allowsMultipleSelection, BOOL canCreateDirectories,
                                         NSString *title, NSString *prompt);
BOOL DSHostWritePickerResponseProof(NSString *response, BOOL completed);
#endif

NS_ASSUME_NONNULL_END
