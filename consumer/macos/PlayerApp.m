/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
#import "PlayerHost.h"

#import <CoreGraphics/CoreGraphics.h>
#if defined(DS_HOST_PROOF)
#include <stdio.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#endif
#include <stdlib.h>

@interface DSGuestView () {
    NSData *_frameBytes;
    CGImageRef _guestImage;
    uint16_t _imageWidth;
    uint16_t _imageHeight;
    uint64_t _presentationCount;
    uint32_t _heldMask;
}
@end

@implementation DSGuestView

- (BOOL)isFlipped
{
    return YES;
}

- (BOOL)acceptsFirstResponder
{
    return YES;
}

- (void)mouseDown:(NSEvent *)event
{
    (void)event;
    [self.window makeFirstResponder:self];
}

- (void)releaseHeldInput
{
    _heldMask = 0u;
    if (self.inputMaskHandler != nil) self.inputMaskHandler(0u);
}

- (void)keyDown:(NSEvent *)event
{
    if ((event.modifierFlags & NSEventModifierFlagCommand) != 0u) {
        [super keyDown:event];
        return;
    }
    uint32_t bit = 0u;
    switch (event.keyCode) {
        case 123u: bit = UINT32_C(1) << 7u; break; /* left */
        case 124u: bit = UINT32_C(1) << 5u; break; /* right */
        case 125u: bit = UINT32_C(1) << 6u; break; /* down */
        case 126u: bit = UINT32_C(1) << 4u; break; /* up */
        default: {
            NSString *characters = event.charactersIgnoringModifiers.lowercaseString;
            if ([characters isEqualToString:@"z"]) bit = UINT32_C(1);
            if ([characters isEqualToString:@"x"]) bit = UINT32_C(1) << 1u;
            break;
        }
    }
    if (bit != 0u && (_heldMask & bit) == 0u) {
        _heldMask |= bit;
        if (self.inputMaskHandler != nil) self.inputMaskHandler(_heldMask);
    } else if (bit == 0u) {
        [super keyDown:event];
    }
}

- (void)keyUp:(NSEvent *)event
{
    uint32_t bit = 0u;
    switch (event.keyCode) {
        case 123u: bit = UINT32_C(1) << 7u; break;
        case 124u: bit = UINT32_C(1) << 5u; break;
        case 125u: bit = UINT32_C(1) << 6u; break;
        case 126u: bit = UINT32_C(1) << 4u; break;
        default: {
            NSString *characters = event.charactersIgnoringModifiers.lowercaseString;
            if ([characters isEqualToString:@"z"]) bit = UINT32_C(1);
            if ([characters isEqualToString:@"x"]) bit = UINT32_C(1) << 1u;
            break;
        }
    }
    if (bit != 0u) {
        _heldMask &= ~bit;
        if (self.inputMaskHandler != nil) self.inputMaskHandler(_heldMask);
    } else {
        [super keyUp:event];
    }
}

- (BOOL)resignFirstResponder
{
    [self releaseHeldInput];
    return [super resignFirstResponder];
}

- (uint64_t)presentationCount
{
    return _presentationCount;
}

- (void)setFrameRGBA:(NSData *)pixels width:(uint16_t)width height:(uint16_t)height
{
    if (_guestImage != NULL) {
        CGImageRelease(_guestImage);
        _guestImage = NULL;
    }
    _frameBytes = [pixels copy];
    _imageWidth = width;
    _imageHeight = height;
    if (pixels != nil && width != 0u && height != 0u && pixels.length == (NSUInteger)width * (NSUInteger)height * 4u) {
        CGDataProviderRef provider = CGDataProviderCreateWithCFData((__bridge CFDataRef)_frameBytes);
        CGColorSpaceRef colorSpace = CGColorSpaceCreateDeviceRGB();
        if (provider != NULL && colorSpace != NULL) {
            CGBitmapInfo bitmapInfo = (CGBitmapInfo)((uint32_t)kCGBitmapByteOrderDefault | (uint32_t)kCGImageAlphaLast);
            _guestImage = CGImageCreate(width, height, 8u, 32u, (size_t)width * 4u, colorSpace,
                                        bitmapInfo, provider, NULL, false,
                                        kCGRenderingIntentDefault);
        }
        if (provider != NULL) {
            CGDataProviderRelease(provider);
        }
        if (colorSpace != NULL) {
            CGColorSpaceRelease(colorSpace);
        }
    }
    [self setNeedsDisplay:YES];
}

- (void)clearGuestImage
{
    [self setFrameRGBA:nil width:0u height:0u];
}

- (void)drawRect:(NSRect)dirtyRect
{
    (void)dirtyRect;
    NSRect bounds = self.bounds;
    if (_guestImage == NULL) {
        [NSColor.windowBackgroundColor setFill];
        NSRectFill(bounds);
        NSDictionary<NSAttributedStringKey, id> *headingAttrs = @{
            NSFontAttributeName: [NSFont systemFontOfSize:18.0 weight:NSFontWeightSemibold],
            NSForegroundColorAttributeName: NSColor.labelColor,
        };
        NSDictionary<NSAttributedStringKey, id> *bodyAttrs = @{
            NSFontAttributeName: [NSFont systemFontOfSize:14.0 weight:NSFontWeightRegular],
            NSForegroundColorAttributeName: NSColor.secondaryLabelColor,
        };
        NSSize headingSize = [@"Ready to play" sizeWithAttributes:headingAttrs];
        NSSize bodySize = [@"Open a HuCard image to begin." sizeWithAttributes:bodyAttrs];
        CGFloat gap = 8.0;
        CGFloat top = NSMidY(bounds) - (headingSize.height + gap + bodySize.height) / 2.0;
        [@"Ready to play" drawAtPoint:NSMakePoint(NSMidX(bounds) - headingSize.width / 2.0, top) withAttributes:headingAttrs];
        [@"Open a HuCard image to begin." drawAtPoint:NSMakePoint(NSMidX(bounds) - bodySize.width / 2.0,
                                                                   top + headingSize.height + gap)
                                         withAttributes:bodyAttrs];
        return;
    }
    [[NSColor blackColor] setFill];
    NSRectFill(bounds);
    if (_imageWidth == 0u || _imageHeight == 0u) {
        return;
    }
    CGFloat scale = MIN(NSWidth(bounds) / (CGFloat)_imageWidth, NSHeight(bounds) / (CGFloat)_imageHeight);
    CGFloat width = (CGFloat)_imageWidth * scale;
    CGFloat height = (CGFloat)_imageHeight * scale;
    CGRect destination = CGRectMake(NSMinX(bounds) + (NSWidth(bounds) - width) / 2.0,
                                    NSMinY(bounds) + (NSHeight(bounds) - height) / 2.0,
                                    width, height);
    CGContextRef context = NSGraphicsContext.currentContext.CGContext;
    CGContextSetInterpolationQuality(context, kCGInterpolationNone);
    CGContextDrawImage(context, destination, _guestImage);
    _presentationCount++;
}

- (void)dealloc
{
    if (_guestImage != NULL) {
        CGImageRelease(_guestImage);
    }
}

@end

@interface DSAppDelegate : NSObject <NSApplicationDelegate, NSWindowDelegate> {
    NSWindow *_window;
    DSGuestView *_guestView;
    NSButton *_openButton;
    NSButton *_resetButton;
    NSTextField *_statusField;
    NSProgressIndicator *_progress;
    DSAudioOutput *_audioOutput;
    DSMachineSession *_session;
    NSURL *_traceURL;
    DSHostObservation *_traceObservation;
    BOOL _traceMode;
    BOOL _traceFinished;
    BOOL _terminationRequested;
    BOOL _sessionStopped;
    uint64_t _lastGeneration;
    int _exitCode;
}
@end

@implementation DSAppDelegate

- (instancetype)init
{
    self = [super init];
    if (self != nil) {
        NSArray<NSString *> *arguments = NSProcessInfo.processInfo.arguments;
#if defined(DS_HOST_PROOF)
        NSUInteger i;
        for (i = 1u; i + 1u < arguments.count; i++) {
            if ([arguments[i] isEqualToString:@"--trace"]) {
                _traceMode = YES;
                _traceURL = [NSURL fileURLWithPath:arguments[i + 1u]];
                break;
            }
        }
#else
        (void)arguments;
#endif
        _exitCode = 0;
    }
    return self;
}

- (void)applicationDidFinishLaunching:(NSNotification *)notification
{
    (void)notification;
#if defined(DS_HOST_PROOF)
    if (_traceMode) {
        (void)[NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];
    }
#endif
    [self buildWindow];
    [_window orderFrontRegardless];
    _audioOutput = [[DSAudioOutput alloc] init];
    if (_audioOutput == nil) {
#if defined(DS_HOST_PROOF)
        [self failTrace:@"audio_storage" refusal:NO];
#else
        _statusField.stringValue = @"Audio output could not start.";
        _statusField.textColor = NSColor.systemRedColor;
        _openButton.enabled = NO;
#endif
        return;
    }
    __weak DSAppDelegate *weakSelf = self;
    _session = [[DSMachineSession alloc] initWithAudioOutput:_audioOutput updateHandler:^(DSHostObservation *observation) {
        DSAppDelegate *strongSelf = weakSelf;
        if (strongSelf != nil) {
            [strongSelf applyObservation:observation];
        }
    }];
#if defined(DS_HOST_PROOF)
    if (_traceMode) {
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(30 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
            if (!self->_traceFinished) {
                [self failTrace:@"timeout" refusal:NO];
            }
        });
        dispatch_async(dispatch_get_main_queue(), ^{
            if (self->_traceURL == nil) {
                [self failTrace:@"trace_argument" refusal:NO];
            } else {
                [self acceptSelectedURL:self->_traceURL];
            }
        });
    }
#endif
}

- (void)buildWindow
{
    NSRect frame = NSMakeRect(0.0, 0.0, 800.0, 600.0);
    NSUInteger style = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable;
    _window = [[NSWindow alloc] initWithContentRect:frame styleMask:style backing:NSBackingStoreBuffered defer:NO];
    _window.title = @"DuoSpool";
    _window.delegate = self;
    _window.minSize = NSMakeSize(560.0, 420.0);
    _window.releasedWhenClosed = NO;

    NSView *root = [[NSView alloc] initWithFrame:frame];
    root.translatesAutoresizingMaskIntoConstraints = NO;
    _window.contentView = root;

    _openButton = [NSButton buttonWithTitle:@"Open HuCard…" target:self action:@selector(openImage:)];
    _openButton.bezelStyle = NSBezelStyleRounded;
    _openButton.keyEquivalent = @"o";
    _openButton.keyEquivalentModifierMask = NSEventModifierFlagCommand;
    _resetButton = [NSButton buttonWithTitle:@"Reset Guest" target:self action:@selector(resetGuest:)];
    _resetButton.bezelStyle = NSBezelStyleRounded;
    _resetButton.keyEquivalent = @"r";
    _resetButton.keyEquivalentModifierMask = NSEventModifierFlagCommand;
    _resetButton.enabled = NO;
    _progress = [[NSProgressIndicator alloc] initWithFrame:NSZeroRect];
    _progress.style = NSProgressIndicatorStyleSpinning;
    _progress.controlSize = NSControlSizeSmall;
    _progress.hidden = YES;
    NSStackView *commands = [[NSStackView alloc] initWithFrame:NSZeroRect];
    [commands addArrangedSubview:_openButton];
    [commands addArrangedSubview:_resetButton];
    [commands addArrangedSubview:_progress];
    commands.orientation = NSUserInterfaceLayoutOrientationHorizontal;
    commands.alignment = NSLayoutAttributeCenterY;
    commands.spacing = 8.0;
    commands.translatesAutoresizingMaskIntoConstraints = NO;

    _guestView = [[DSGuestView alloc] initWithFrame:NSZeroRect];
    _guestView.translatesAutoresizingMaskIntoConstraints = NO;
    _guestView.wantsLayer = YES;
    _guestView.accessibilityLabel = @"Guest screen";
    __weak DSAppDelegate *weakSelf = self;
    _guestView.inputMaskHandler = ^(uint32_t mask) {
        DSAppDelegate *strongSelf = weakSelf;
        if (strongSelf != nil) {
            [strongSelf->_session enqueueInputMask:mask];
        }
    };
    _statusField = [[NSTextField alloc] initWithFrame:NSZeroRect];
    _statusField.stringValue = @"Ready to play";
    _statusField.editable = NO;
    _statusField.bezeled = NO;
    _statusField.drawsBackground = NO;
    _statusField.selectable = NO;
    _statusField.translatesAutoresizingMaskIntoConstraints = NO;
    _statusField.maximumNumberOfLines = 3;
    _statusField.lineBreakMode = NSLineBreakByWordWrapping;
    _statusField.preferredMaxLayoutWidth = 720.0;
    _statusField.accessibilityRole = NSAccessibilityStaticTextRole;
    NSView *footer = [[NSView alloc] initWithFrame:NSZeroRect];
    footer.translatesAutoresizingMaskIntoConstraints = NO;
    [footer addSubview:_statusField];

    [root addSubview:commands];
    [root addSubview:_guestView];
    [root addSubview:footer];
    [NSLayoutConstraint activateConstraints:@[
        [commands.leadingAnchor constraintEqualToAnchor:root.leadingAnchor constant:16.0],
        [commands.trailingAnchor constraintLessThanOrEqualToAnchor:root.trailingAnchor constant:-16.0],
        [commands.topAnchor constraintEqualToAnchor:root.topAnchor constant:16.0],
        [commands.heightAnchor constraintGreaterThanOrEqualToConstant:28.0],
        [_guestView.leadingAnchor constraintEqualToAnchor:root.leadingAnchor constant:16.0],
        [_guestView.trailingAnchor constraintEqualToAnchor:root.trailingAnchor constant:-16.0],
        [_guestView.topAnchor constraintEqualToAnchor:commands.bottomAnchor constant:24.0],
        [_guestView.bottomAnchor constraintEqualToAnchor:footer.topAnchor constant:-16.0],
        [footer.leadingAnchor constraintEqualToAnchor:root.leadingAnchor constant:16.0],
        [footer.trailingAnchor constraintEqualToAnchor:root.trailingAnchor constant:-16.0],
        [footer.bottomAnchor constraintEqualToAnchor:root.bottomAnchor constant:-16.0],
        [footer.heightAnchor constraintGreaterThanOrEqualToConstant:28.0],
        [_statusField.leadingAnchor constraintEqualToAnchor:footer.leadingAnchor],
        [_statusField.trailingAnchor constraintEqualToAnchor:footer.trailingAnchor],
        [_statusField.topAnchor constraintEqualToAnchor:footer.topAnchor],
        [_statusField.bottomAnchor constraintEqualToAnchor:footer.bottomAnchor],
        [_guestView.heightAnchor constraintGreaterThanOrEqualToConstant:100.0],
    ]];
    [_window center];
    [self buildApplicationMenu];
}

- (void)buildApplicationMenu
{
    NSMenu *mainMenu = [[NSMenu alloc] initWithTitle:@"DuoSpool"];
    NSMenuItem *appItem = [[NSMenuItem alloc] initWithTitle:@"DuoSpool" action:nil keyEquivalent:@""];
    NSMenu *appMenu = [[NSMenu alloc] initWithTitle:@"DuoSpool"];
    NSMenuItem *quitItem = [[NSMenuItem alloc] initWithTitle:@"Quit DuoSpool" action:@selector(terminate:) keyEquivalent:@"q"];
    [appMenu addItem:quitItem];
    appItem.submenu = appMenu;
    [mainMenu addItem:appItem];
    NSApp.mainMenu = mainMenu;
}

- (void)openImage:(id)sender
{
    (void)sender;
    NSOpenPanel *panel = [NSOpenPanel openPanel];
    panel.canChooseFiles = YES;
    panel.canChooseDirectories = NO;
    panel.allowsMultipleSelection = NO;
    panel.canCreateDirectories = NO;
    panel.title = @"Open HuCard Image";
    panel.prompt = @"Open";
    [panel beginWithCompletionHandler:^(NSModalResponse response) {
        if (response == NSModalResponseOK && panel.URL != nil) {
            [self acceptSelectedURL:panel.URL];
        }
    }];
}

- (void)acceptSelectedURL:(NSURL *)url
{
    [_guestView clearGuestImage];
    [_guestView releaseHeldInput];
    [_guestView releaseHeldInput];
    _openButton.enabled = NO;
    _resetButton.enabled = NO;
    _progress.hidden = NO;
    [_progress startAnimation:nil];
    _statusField.stringValue = @"Opening image…";
    _statusField.textColor = NSColor.labelColor;
    [_session openURL:url];
}

- (void)resetGuest:(id)sender
{
    (void)sender;
    [_guestView clearGuestImage];
    [_guestView releaseHeldInput];
    [_guestView clearGuestImage];
    [_guestView releaseHeldInput];
    _openButton.enabled = NO;
    _resetButton.enabled = NO;
    _progress.hidden = NO;
    [_progress startAnimation:nil];
    _statusField.stringValue = @"Restarting guest…";
    [_session reset];
}

- (void)applyObservation:(DSHostObservation *)observation
{
    if (observation.generation < _lastGeneration) {
        return;
    }
    _lastGeneration = observation.generation;
    if (observation.refusal.length != 0u) {
        [_guestView clearGuestImage];
        _statusField.stringValue = observation.refusal;
        _statusField.textColor = NSColor.systemRedColor;
#if defined(DS_HOST_PROOF)
        if (_traceMode && !_traceFinished) {
            [self failTrace:@"load_refused" refusal:YES];
            return;
        }
#endif
        _openButton.enabled = YES;
        _resetButton.enabled = NO;
        _progress.hidden = YES;
        [_progress stopAnimation:nil];
    } else if (observation.running) {
        if (observation.frameRGBA != nil) {
            [_guestView setFrameRGBA:observation.frameRGBA width:observation.frameWidth height:observation.frameHeight];
        }
        _statusField.stringValue = observation.status;
        _statusField.textColor = NSColor.labelColor;
        _openButton.enabled = YES;
        _resetButton.enabled = YES;
        _progress.hidden = YES;
        [_progress stopAnimation:nil];
#if defined(DS_HOST_PROOF)
        if (_traceMode && !_traceFinished && observation.guestReady && observation.rawVideoRecords != 0u &&
            observation.rawPCMFrames != 0u && observation.frameRGBA != nil && observation.machineTime <= UINT64_C(1000000)) {
            [_guestView displayIfNeeded];
            if (_guestView.presentationCount == 0u || [_audioOutput callbackCount] == 0u) {
                return;
            }
            _traceObservation = observation;
            [self finishTracePass];
        }
#endif
    } else {
        _statusField.stringValue = observation.status;
        _statusField.textColor = NSColor.labelColor;
        _openButton.enabled = YES;
        _resetButton.enabled = NO;
        _progress.hidden = YES;
        [_progress stopAnimation:nil];
    }
}

#if defined(DS_HOST_PROOF)
- (void)finishTracePass
{
    if (_traceFinished) {
        return;
    }
    _traceFinished = YES;
    _exitCode = 0;
    [_session stopWithCompletion:^{
        DSHostObservation *observation = self->_traceObservation;
        printf("NATIVE_GUEST_READY mclk=%llu check=pass evidence=E0-repeatability-only\n", (unsigned long long)observation.machineTime);
        printf("NATIVE_RAW_VIDEO records=%llu evidence=E0-repeatability-only\n", (unsigned long long)observation.rawVideoRecords);
        printf("NATIVE_FRAME_PRESENTED frame=%llu width=%u height=%u evidence=E0-repeatability-only\n",
               (unsigned long long)observation.frameNumber, (unsigned)observation.frameWidth, (unsigned)observation.frameHeight);
        printf("NATIVE_RAW_PCM frames=%llu evidence=E0-repeatability-only\n", (unsigned long long)observation.rawPCMFrames);
        printf("NATIVE_AUDIO_CALLBACK count=%llu underflow=%llu overflow=%llu evidence=E0-repeatability-only\n",
               (unsigned long long)[self->_audioOutput callbackCount],
               (unsigned long long)[self->_audioOutput underflowFrameCount],
               (unsigned long long)[self->_audioOutput overflowFrameCount]);
        printf("NATIVE_TEARDOWN worker=joined audio=stopped guest=cleared\n");
        printf("NATIVE_TRACER outcome=pass\n");
        fflush(stdout);
        self->_sessionStopped = YES;
        [NSApp terminate:nil];
    }];
}
#endif

#if defined(DS_HOST_PROOF)
- (void)failTrace:(NSString *)code refusal:(BOOL)refusal
{
    if (_traceFinished) {
        return;
    }
    _traceFinished = YES;
    _exitCode = 2;
    if (_session == nil) {
        [_audioOutput stopAndClear];
        printf("HARNESS_ERROR NATIVE_TRACER reason=%s\n", refusal ? "load_refused" : code.UTF8String);
        printf("NATIVE_TEARDOWN worker=joined audio=stopped guest=cleared\n");
        printf("NATIVE_TRACER outcome=error\n");
        fflush(stdout);
        _sessionStopped = YES;
        [NSApp terminate:nil];
        return;
    }
    [_session stopWithCompletion:^{
        printf("HARNESS_ERROR NATIVE_TRACER reason=%s\n", refusal ? "load_refused" : code.UTF8String);
        printf("NATIVE_TEARDOWN worker=joined audio=stopped guest=cleared\n");
        printf("NATIVE_TRACER outcome=error\n");
        fflush(stdout);
        self->_sessionStopped = YES;
        [NSApp terminate:nil];
    }];
}
#endif

- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication *)sender
{
    (void)sender;
    if (_sessionStopped || _session == nil) {
        return NSTerminateNow;
    }
    if (_terminationRequested) {
        return NSTerminateLater;
    }
    _terminationRequested = YES;
    [_session stopWithCompletion:^{
        self->_sessionStopped = YES;
        [NSApp replyToApplicationShouldTerminate:YES];
    }];
    return NSTerminateLater;
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)sender
{
    (void)sender;
    return YES;
}

- (void)windowDidResignKey:(NSNotification *)notification
{
    (void)notification;
    [_guestView releaseHeldInput];
}

- (int)exitCode
{
    return _exitCode;
}

@end

@interface DSApplication : NSApplication {
    DSAppDelegate *_ownedDelegate;
}
@end

@implementation DSApplication

- (void)finishLaunching
{
    _ownedDelegate = [[DSAppDelegate alloc] init];
    self.delegate = _ownedDelegate;
    [super finishLaunching];
}

@end

int main(int argc, const char *argv[])
{
#if defined(DS_HOST_PROOF)
    const char *traceOutput = NULL;
    const char *tracePIDFile = NULL;
    int traceMode = 0;
    int index;
    for (index = 1; index + 1 < argc; index++) {
        if (strcmp(argv[index], "--trace") == 0) traceMode = 1;
        if (strcmp(argv[index], "--trace-output") == 0) traceOutput = argv[index + 1];
        if (strcmp(argv[index], "--trace-pidfile") == 0) tracePIDFile = argv[index + 1];
    }
    if (traceMode) {
        int outputFD;
        int pidFD;
        char pidText[32];
        int pidLength;
        if (traceOutput == NULL || tracePIDFile == NULL) {
            (void)fprintf(stderr, "HARNESS_ERROR NATIVE_TRACER reason=trace_arguments\n");
            return 2;
        }
        outputFD = open(traceOutput, O_WRONLY | O_CREAT | O_EXCL, 0600);
        if (outputFD < 0 || dup2(outputFD, STDOUT_FILENO) < 0 || dup2(outputFD, STDERR_FILENO) < 0) {
            if (outputFD >= 0) (void)close(outputFD);
            return 2;
        }
        (void)close(outputFD);
        (void)setvbuf(stdout, NULL, _IOLBF, 0);
        pidFD = open(tracePIDFile, O_WRONLY | O_CREAT | O_EXCL, 0600);
        if (pidFD < 0) {
            (void)fprintf(stderr, "HARNESS_ERROR NATIVE_TRACER reason=pidfile\n");
            return 2;
        }
        pidLength = snprintf(pidText, sizeof(pidText), "%ld\n", (long)getpid());
        if (pidLength <= 0 || (size_t)pidLength >= sizeof(pidText) || write(pidFD, pidText, (size_t)pidLength) != (ssize_t)pidLength) {
            (void)close(pidFD);
            (void)fprintf(stderr, "HARNESS_ERROR NATIVE_TRACER reason=pidfile\n");
            return 2;
        }
        (void)close(pidFD);
    }
#else
    (void)argc;
    (void)argv;
#endif
    @autoreleasepool {
        return NSApplicationMain(argc, argv);
    }
}
