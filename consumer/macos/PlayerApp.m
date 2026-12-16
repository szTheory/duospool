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

@interface DSGuestView ()
#if defined(DS_HOST_PROOF)
@property(nonatomic, copy) void (^pacingDrawHandler)(void);
#endif
@end

@interface DSGuestView () {
    NSData *_frameBytes;
    CGImageRef _guestImage;
    uint16_t _imageWidth;
    uint16_t _imageHeight;
    uint64_t _presentationCount;
    uint32_t _heldMask;
    BOOL _showsIdleMessage;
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
    if (self.focusLossHandler != nil) {
        self.focusLossHandler();
    } else if (self.inputMaskHandler != nil) {
        self.inputMaskHandler(0u);
    }
}

- (void)keyDown:(NSEvent *)event
{
    if ((event.modifierFlags & NSEventModifierFlagCommand) != 0u) {
        [super keyDown:event];
        return;
    }
    if (event.isARepeat || (event.modifierFlags & (NSEventModifierFlagShift | NSEventModifierFlagOption | NSEventModifierFlagControl)) != 0u) {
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
    if (bit != 0u && (_heldMask & bit) != 0u) {
        _heldMask &= ~bit;
        if (self.inputMaskHandler != nil) self.inputMaskHandler(_heldMask);
    } else if (bit == 0u) {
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
    _showsIdleMessage = NO;
    self.accessibilityValue = @"Guest image";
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
    _showsIdleMessage = NO;
    self.accessibilityValue = @"";
    if (_guestImage != NULL) {
        CGImageRelease(_guestImage);
        _guestImage = NULL;
    }
    _frameBytes = nil;
    _imageWidth = 0u;
    _imageHeight = 0u;
    [self setNeedsDisplay:YES];
}

- (void)showIdleMessage
{
    [self clearGuestImage];
    _showsIdleMessage = YES;
    self.accessibilityValue = @"Ready to play. Open a HuCard image to begin.";
    [self setNeedsDisplay:YES];
}

- (void)drawRect:(NSRect)dirtyRect
{
    (void)dirtyRect;
    NSRect bounds = self.bounds;
    if (_guestImage == NULL) {
        if (!_showsIdleMessage) {
            [NSColor.blackColor setFill];
            NSRectFill(bounds);
            return;
        }
        [NSColor.windowBackgroundColor setFill];
        NSRectFill(bounds);
        NSMutableParagraphStyle *headingParagraph = [[NSMutableParagraphStyle alloc] init];
        headingParagraph.lineHeightMultiple = 1.2;
        NSDictionary<NSAttributedStringKey, id> *headingAttrs = @{
            NSFontAttributeName: [NSFont systemFontOfSize:18.0 weight:NSFontWeightSemibold],
            NSForegroundColorAttributeName: NSColor.labelColor,
            NSParagraphStyleAttributeName: headingParagraph,
        };
        NSMutableParagraphStyle *bodyParagraph = [[NSMutableParagraphStyle alloc] init];
        bodyParagraph.lineHeightMultiple = 1.5;
        NSDictionary<NSAttributedStringKey, id> *bodyAttrs = @{
            NSFontAttributeName: [NSFont systemFontOfSize:14.0 weight:NSFontWeightRegular],
            NSForegroundColorAttributeName: NSColor.secondaryLabelColor,
            NSParagraphStyleAttributeName: bodyParagraph,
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
#if defined(DS_HOST_PROOF)
    if (_pacingDrawHandler != nil) _pacingDrawHandler();
#endif
}

- (void)dealloc
{
    if (_guestImage != NULL) {
        CGImageRelease(_guestImage);
    }
}

@end

@interface DSAppDelegate : NSObject <NSApplicationDelegate, NSWindowDelegate, NSMenuItemValidation> {
    NSWindow *_window;
    DSGuestView *_guestView;
    NSButton *_openButton;
    NSButton *_resetButton;
    NSMenuItem *_openMenuItem;
    NSMenuItem *_resetMenuItem;
    NSTextField *_statusField;
    NSProgressIndicator *_progress;
    NSOpenPanel *_openPanel;
    DSAudioOutput *_audioOutput;
    DSMachineSession *_session;
    NSURL *_traceURL;
    DSHostObservation *_traceObservation;
    BOOL _traceMode;
    BOOL _traceFinished;
    BOOL _terminationRequested;
    BOOL _sessionStopped;
    BOOL _panelOpen;
    BOOL _operationInFlight;
    BOOL _terminating;
    BOOL _resetInProgress;
    id _deactivationObserver;
    DSHostObservation *_latestObservation;
    uint64_t _lastGeneration;
    uint64_t _panelGeneration;
    int _exitCode;
#if defined(DS_HOST_PROOF)
    NSArray<NSString *> *_proofPickerSequence;
    NSUInteger _proofPickerIndex;
    BOOL _proofPickerEnabled;
    BOOL _paceMode;
    BOOL _traceAudioDiagnosis;
    BOOL _paceScheduled;
    BOOL _paceDrew;
    dispatch_source_t _proofTimer;
    uint64_t _proofOldGenerationDeliveries;
    uint64_t _proofLastPresentedFrame;
#endif
}
@end

@implementation DSAppDelegate

- (instancetype)init
{
    self = [super init];
    if (self != nil) {
        NSArray<NSString *> *arguments = NSProcessInfo.processInfo.arguments;
#if defined(DS_HOST_PROOF)
        NSDictionary<NSString *, NSString *> *environment = NSProcessInfo.processInfo.environment;
        if (DSHostProofPickerEnabled()) {
            NSArray<NSString *> *requested = [environment[@"DUOSPOOL_UI_PROOF_PICKER_SEQUENCE"] componentsSeparatedByString:@","];
            NSSet<NSString *> *allowed = [NSSet setWithArray:@[@"cancel", @"fixture", @"unsupported"]];
            NSMutableArray<NSString *> *validated = [[NSMutableArray alloc] initWithCapacity:requested.count];
            for (NSString *response in requested) {
                if (![allowed containsObject:response]) {
                    [validated removeAllObjects];
                    break;
                }
                [validated addObject:response];
            }
            _proofPickerSequence = [validated copy];
            _proofPickerEnabled = YES;
        }
        NSUInteger i;
        for (i = 1u; i < arguments.count; i++) {
            if ([arguments[i] isEqualToString:@"--trace-audio-diagnosis"]) {
                _traceAudioDiagnosis = YES;
            }
            if (i + 1u < arguments.count &&
                ([arguments[i] isEqualToString:@"--trace"] || [arguments[i] isEqualToString:@"--pacing-app"])) {
                _traceMode = [arguments[i] isEqualToString:@"--trace"];
                _paceMode = !_traceMode;
                _traceURL = [NSURL fileURLWithPath:arguments[i + 1u]];
            }
        }
        if ([environment[@"DUOSPOOL_UI_PROOF_FAIL_AUDIO"] isEqualToString:@"1"]) {
            DSHostProofFailAudioStart = 1;
        }
        _proofLastPresentedFrame = UINT64_MAX;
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
    if (_traceMode || _paceMode) {
        (void)[NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];
    }
#endif
    [self buildWindow];
#if defined(DS_HOST_PROOF)
    if (_paceMode) {
        [_window orderBack:nil];
    } else
#endif
    {
        [_window orderFrontRegardless];
    }
    _window.restorable = NO;
    _deactivationObserver = [NSNotificationCenter.defaultCenter addObserverForName:NSApplicationDidResignActiveNotification
                                                                               object:NSApp queue:NSOperationQueue.mainQueue
                                                                          usingBlock:^(NSNotification *note) {
        (void)note;
        [self->_guestView releaseHeldInput];
    }];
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
    if (_paceMode) {
        if (![_session enablePacing:@"i"] || ![_audioOutput enablePacingAudioLog] ||
            (_traceAudioDiagnosis && ![_audioOutput enableAudioDiagnosis])) {
            [self failTrace:@"pace_setup" refusal:NO];
            return;
        }
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 5 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
            if (!self->_traceFinished) [self finishPacing];
        });
        [self acceptSelectedURL:_traceURL];
    }
    if (_proofPickerEnabled) {
        [self startProofTimer];
    }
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
    _window.restorable = NO;
    _window.identifier = @"duospool-player-window";

    NSView *root = [[NSView alloc] initWithFrame:frame];
    root.translatesAutoresizingMaskIntoConstraints = NO;
    _window.contentView = root;

    _openButton = [NSButton buttonWithTitle:@"Open HuCard…" target:self action:@selector(openImage:)];
    _openButton.bezelStyle = NSBezelStyleRounded;
    _openButton.keyEquivalent = @"o";
    _openButton.keyEquivalentModifierMask = NSEventModifierFlagCommand;
    _openButton.identifier = @"open-hucard";
    _openButton.accessibilityIdentifier = @"open-hucard";
    _openButton.accessibilityLabel = @"Open HuCard";
    _resetButton = [NSButton buttonWithTitle:@"Reset Guest" target:self action:@selector(resetGuest:)];
    _resetButton.bezelStyle = NSBezelStyleRounded;
    _resetButton.keyEquivalent = @"r";
    _resetButton.keyEquivalentModifierMask = NSEventModifierFlagCommand;
    _resetButton.identifier = @"reset-guest";
    _resetButton.accessibilityIdentifier = @"reset-guest";
    _resetButton.accessibilityLabel = @"Reset Guest";
    _resetButton.enabled = NO;
    _progress = [[NSProgressIndicator alloc] initWithFrame:NSZeroRect];
    _progress.style = NSProgressIndicatorStyleSpinning;
    _progress.controlSize = NSControlSizeSmall;
    _progress.indeterminate = YES;
    _progress.hidden = YES;
    _progress.accessibilityLabel = @"Loading image";
    _progress.accessibilityIdentifier = @"host-progress";
    NSStackView *commands = [[NSStackView alloc] initWithFrame:NSZeroRect];
    [commands addArrangedSubview:_openButton];
    [commands addArrangedSubview:_resetButton];
    [commands addArrangedSubview:_progress];
    commands.orientation = NSUserInterfaceLayoutOrientationHorizontal;
    commands.alignment = NSLayoutAttributeCenterY;
    commands.spacing = 8.0;
    commands.edgeInsets = NSEdgeInsetsMake(4.0, 8.0, 4.0, 8.0);
    commands.wantsLayer = YES;
    commands.layer.backgroundColor = NSColor.controlBackgroundColor.CGColor;
    commands.translatesAutoresizingMaskIntoConstraints = NO;

    _guestView = [[DSGuestView alloc] initWithFrame:NSZeroRect];
    _guestView.translatesAutoresizingMaskIntoConstraints = NO;
    _guestView.wantsLayer = YES;
    [_guestView setAccessibilityElement:YES];
    _guestView.accessibilityRole = NSAccessibilityGroupRole;
    _guestView.accessibilityLabel = @"Guest screen";
    _guestView.accessibilityIdentifier = @"guest-screen";
    [_guestView showIdleMessage];
    __weak DSAppDelegate *weakSelf = self;
    _guestView.inputMaskHandler = ^(uint32_t mask) {
        DSAppDelegate *strongSelf = weakSelf;
        if (strongSelf != nil) {
            [strongSelf->_session enqueueInputMask:mask];
        }
    };
    _guestView.focusLossHandler = ^{
        DSAppDelegate *strongSelf = weakSelf;
        if (strongSelf != nil) {
            [strongSelf->_session enqueueFocusLoss];
        }
    };
    _statusField = [[NSTextField alloc] initWithFrame:NSZeroRect];
    _statusField.stringValue = @"Ready to play";
    _statusField.editable = NO;
    _statusField.bezeled = NO;
    _statusField.drawsBackground = NO;
    _statusField.selectable = NO;
    _statusField.translatesAutoresizingMaskIntoConstraints = NO;
    _statusField.font = [NSFont systemFontOfSize:11.0 weight:NSFontWeightRegular];
    _statusField.maximumNumberOfLines = 4;
    _statusField.lineBreakMode = NSLineBreakByWordWrapping;
    _statusField.preferredMaxLayoutWidth = 720.0;
    _statusField.accessibilityRole = NSAccessibilityStaticTextRole;
    _statusField.accessibilityLabel = @"Host status";
    _statusField.accessibilityIdentifier = @"host-status";
    NSView *footer = [[NSView alloc] initWithFrame:NSZeroRect];
    footer.translatesAutoresizingMaskIntoConstraints = NO;
    footer.wantsLayer = YES;
    footer.layer.backgroundColor = NSColor.controlBackgroundColor.CGColor;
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
        [_statusField.leadingAnchor constraintEqualToAnchor:footer.leadingAnchor constant:8.0],
        [_statusField.trailingAnchor constraintEqualToAnchor:footer.trailingAnchor constant:-8.0],
        [_statusField.topAnchor constraintEqualToAnchor:footer.topAnchor constant:4.0],
        [_statusField.bottomAnchor constraintEqualToAnchor:footer.bottomAnchor constant:-4.0],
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

    NSMenuItem *fileItem = [[NSMenuItem alloc] initWithTitle:@"File" action:nil keyEquivalent:@""];
    NSMenu *fileMenu = [[NSMenu alloc] initWithTitle:@"File"];
    _openMenuItem = [[NSMenuItem alloc] initWithTitle:@"Open HuCard…" action:@selector(openImage:) keyEquivalent:@"o"];
    _openMenuItem.keyEquivalentModifierMask = NSEventModifierFlagCommand;
    _openMenuItem.target = self;
    _resetMenuItem = [[NSMenuItem alloc] initWithTitle:@"Reset Guest" action:@selector(resetGuest:) keyEquivalent:@"r"];
    _resetMenuItem.keyEquivalentModifierMask = NSEventModifierFlagCommand;
    _resetMenuItem.target = self;
    [fileMenu addItem:_openMenuItem];
    [fileMenu addItem:_resetMenuItem];
    fileItem.submenu = fileMenu;
    [mainMenu addItem:fileItem];
    NSApp.mainMenu = mainMenu;
}

- (BOOL)validateMenuItem:(NSMenuItem *)menuItem
{
    if (menuItem == _openMenuItem) {
        return _openButton.enabled;
    }
    if (menuItem == _resetMenuItem) {
        return _resetButton.enabled;
    }
    return YES;
}

- (void)openImage:(id)sender
{
    (void)sender;
    if (_terminating || _panelOpen || _operationInFlight) {
        return;
    }
    NSDictionary<NSString *, id> *panelConfiguration = [self openPanelConfiguration];
    _panelOpen = YES;
    _openPanel = nil;
    uint64_t panelGeneration = ++_panelGeneration;
    [self setOperationStatus:@"Opening image…"];
#if defined(DS_HOST_PROOF)
    if (_proofPickerEnabled) {
        if (!DSHostWritePickerConfigurationProof([panelConfiguration[@"canChooseFiles"] boolValue],
                                                 [panelConfiguration[@"canChooseDirectories"] boolValue],
                                                 [panelConfiguration[@"allowsMultipleSelection"] boolValue],
                                                 [panelConfiguration[@"canCreateDirectories"] boolValue],
                                                 panelConfiguration[@"title"], panelConfiguration[@"prompt"])) {
            [self completePanelResponse:NSModalResponseCancel selectedURL:nil generation:panelGeneration];
            return;
        }
        NSString *response = _proofPickerIndex < _proofPickerSequence.count
                                 ? _proofPickerSequence[_proofPickerIndex]
                                 : @"cancel";
        _proofPickerIndex++;
        (void)DSHostWritePickerResponseProof(response, NO);
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(500 * NSEC_PER_MSEC)), dispatch_get_main_queue(), ^{
            if (panelGeneration != self->_panelGeneration || self->_terminating) return;
            (void)DSHostWritePickerResponseProof(response, YES);
            if ([response isEqualToString:@"cancel"]) {
                [self completePanelResponse:NSModalResponseCancel selectedURL:nil generation:panelGeneration];
                return;
            }
            NSString *fixtureDirectory = NSProcessInfo.processInfo.environment[@"DS_UI_FIXTURE_DIR"] ?: @"";
            NSString *filename = [response isEqualToString:@"fixture"] ? @"fixture-unusual.payload" : @"unsupported-196608.pce";
            NSString *path = [fixtureDirectory stringByAppendingPathComponent:filename];
            NSURL *url = [NSURL fileURLWithPath:path];
            if (!DSHostProofPickerURLIsOwned(url)) {
                [self completePanelResponse:NSModalResponseCancel selectedURL:nil generation:panelGeneration];
                return;
            }
            [self completePanelResponse:NSModalResponseOK selectedURL:url generation:panelGeneration];
        });
        return;
    }
#endif
    NSOpenPanel *panel = [self configuredOpenPanelWithConfiguration:panelConfiguration];
    _openPanel = panel;
    [panel beginWithCompletionHandler:^(NSModalResponse response) {
        [self completePanelResponse:response selectedURL:(response == NSModalResponseOK ? panel.URL : nil)
                         generation:panelGeneration];
    }];
}

- (NSDictionary<NSString *, id> *)openPanelConfiguration
{
    return @{
        @"canChooseFiles": @YES,
        @"canChooseDirectories": @NO,
        @"allowsMultipleSelection": @NO,
        @"canCreateDirectories": @NO,
        @"title": @"Open HuCard Image",
        @"prompt": @"Open",
    };
}

- (NSOpenPanel *)configuredOpenPanelWithConfiguration:(NSDictionary<NSString *, id> *)configuration
{
    NSOpenPanel *panel = [NSOpenPanel openPanel];
    panel.canChooseFiles = [configuration[@"canChooseFiles"] boolValue];
    panel.canChooseDirectories = [configuration[@"canChooseDirectories"] boolValue];
    panel.allowsMultipleSelection = [configuration[@"allowsMultipleSelection"] boolValue];
    panel.canCreateDirectories = [configuration[@"canCreateDirectories"] boolValue];
    panel.title = configuration[@"title"];
    panel.prompt = configuration[@"prompt"];
    return panel;
}

- (void)completePanelResponse:(NSModalResponse)response selectedURL:(NSURL *)url generation:(uint64_t)panelGeneration
{
    if (panelGeneration != _panelGeneration || _terminating) return;
    _panelOpen = NO;
    _openPanel = nil;
    if (response == NSModalResponseOK && url != nil) {
        [self acceptSelectedURL:url];
    } else {
        _operationInFlight = NO;
        _resetInProgress = NO;
        if (_latestObservation != nil) {
            [self applyObservation:_latestObservation];
        } else {
            [_guestView showIdleMessage];
            [self setStatusText:@"Ready to play" refusal:NO announce:NO];
            [self updateControlsForIdle];
        }
    }
}

- (void)acceptSelectedURL:(NSURL *)url
{
    _operationInFlight = YES;
    _resetInProgress = NO;
    [_guestView clearGuestImage];
    [_guestView releaseHeldInput];
    /* Do not stop the audio ring here: this thread would race the session
     * worker that is still inside DSAudioPushPCM. The worker stops and clears
     * the ring in runSelectedURL's teardown, after its producer loop ends and
     * before the next session generation's worker starts on the serial queue. */
    _openButton.enabled = NO;
    _resetButton.enabled = NO;
    [self setOperationStatus:@"Opening image…"];
    [_session openURL:url];
}

- (void)resetGuest:(id)sender
{
    (void)sender;
    if (_terminating || _panelOpen || _operationInFlight || !_resetButton.enabled) {
        return;
    }
    _operationInFlight = YES;
    _resetInProgress = YES;
    [_guestView clearGuestImage];
    [_guestView releaseHeldInput];
    /* The session worker stops the ring in its teardown; see acceptSelectedURL:. */
    _openButton.enabled = NO;
    _resetButton.enabled = NO;
    [self setOperationStatus:@"Restarting guest…"];
    [_session reset];
}

- (void)applyObservation:(DSHostObservation *)observation
{
    if (observation.generation < _lastGeneration) {
#if defined(DS_HOST_PROOF)
        _proofOldGenerationDeliveries++;
#endif
        return;
    }
    _lastGeneration = observation.generation;
    _latestObservation = observation;
    if (_panelOpen || _terminating
#if defined(DS_HOST_PROOF)
        || (_paceMode && _traceFinished)
#endif
    ) {
        return;
    }
    if (observation.refusal.length != 0u) {
        _operationInFlight = NO;
        _resetInProgress = NO;
        [_guestView clearGuestImage];
        [self setStatusText:@"This image cannot be opened. Choose a supported HuCard image." refusal:YES announce:YES];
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
#if defined(DS_HOST_PROOF)
        if (_paceMode) [self finishPacing];
#endif
    } else if (observation.running) {
        if (observation.frameRGBA != nil) {
#if defined(DS_HOST_PROOF)
            if (_paceMode) {
                __weak DSAppDelegate *weakSelf = self;
                _guestView.pacingDrawHandler = ^{
                    DSAppDelegate *owner = weakSelf;
                    if (owner != nil && !owner->_traceFinished) {
                        owner->_paceDrew = YES;
                        [owner->_session recordPacingDraw:observation];
                    }
                };
            }
#endif
            [_guestView setFrameRGBA:observation.frameRGBA width:observation.frameWidth height:observation.frameHeight];
#if defined(DS_HOST_PROOF)
            /* Force one draw per complete frame, not per run observation: a
             * draw on every delivery starves the main queue and the proof timer. */
            if (!_paceMode && observation.frameNumber != _proofLastPresentedFrame) {
                _proofLastPresentedFrame = observation.frameNumber;
                [_guestView displayIfNeeded];
            }
#endif
        }
        if (observation.frameRGBA == nil && _operationInFlight) {
            [self setOperationStatus:_resetInProgress ? @"Restarting guest…" : @"Opening image…"];
            return;
        }
        _operationInFlight = NO;
        _resetInProgress = NO;
        [self setStatusText:@"Running" refusal:NO announce:YES];
        _openButton.enabled = YES;
        _resetButton.enabled = YES;
        _progress.hidden = YES;
        [_progress stopAnimation:nil];
#if defined(DS_HOST_PROOF)
        if (_paceMode) {
            if (!_paceScheduled && observation.pacingRGBA == UINT32_C(0x92b6dbff)) {
                _paceScheduled = YES;
                [_session enqueueInputMask:1u];
            }
            if (observation.machineTime >= UINT64_C(10738635)) [self finishPacing];
        }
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
        if (_operationInFlight && ([observation.status isEqualToString:@"Opening image…"] ||
                                   [observation.status isEqualToString:@"Restarting guest…"])) {
            [self setOperationStatus:observation.status];
            return;
        }
        _operationInFlight = NO;
        _resetInProgress = NO;
        if ([observation.status isEqualToString:@"Ready to play"]) {
            [_guestView showIdleMessage];
        }
        [self setStatusText:observation.status refusal:NO announce:YES];
        _openButton.enabled = YES;
        _resetButton.enabled = NO;
        _progress.hidden = YES;
        [_progress stopAnimation:nil];
    }
}

- (void)setStatusText:(NSString *)text refusal:(BOOL)refusal announce:(BOOL)announce
{
    BOOL changed = ![_statusField.stringValue isEqualToString:text];
    NSMutableParagraphStyle *paragraph = [[NSMutableParagraphStyle alloc] init];
    paragraph.lineBreakMode = NSLineBreakByWordWrapping;
    paragraph.lineHeightMultiple = 1.4;
    _statusField.attributedStringValue = [[NSAttributedString alloc] initWithString:text attributes:@{
        NSFontAttributeName: [NSFont systemFontOfSize:11.0 weight:NSFontWeightRegular],
        NSForegroundColorAttributeName: refusal ? NSColor.systemRedColor : NSColor.labelColor,
        NSParagraphStyleAttributeName: paragraph,
    }];
    if (announce && changed) {
        NSAccessibilityPostNotificationWithUserInfo(_statusField, NSAccessibilityAnnouncementRequestedNotification, @{
            NSAccessibilityAnnouncementKey: text,
            NSAccessibilityPriorityKey: @(NSAccessibilityPriorityHigh),
        });
    }
}

- (void)setOperationStatus:(NSString *)status
{
    _operationInFlight = YES;
    _openButton.enabled = NO;
    _resetButton.enabled = NO;
    _progress.hidden = NO;
    [_progress startAnimation:nil];
    [self setStatusText:status refusal:NO announce:YES];
}

- (void)updateControlsForIdle
{
    _openButton.enabled = YES;
    _resetButton.enabled = NO;
    _progress.hidden = YES;
    [_progress stopAnimation:nil];
}

#if defined(DS_HOST_PROOF)
/* The proof timer runs only with a run-owned channel. It consumes one-shot
 * XCTest commands and publishes the current observation as a bounded key=value
 * record. The same record carries the audio callback and ownership counters so
 * a teardown is judged by explicit zeros, not by a process exit. */
- (void)startProofTimer
{
    if (_proofTimer != NULL) {
        return;
    }
    _proofTimer = dispatch_source_create(DISPATCH_SOURCE_TYPE_TIMER, 0, 0, dispatch_get_main_queue());
    if (_proofTimer == NULL) {
        return;
    }
    dispatch_source_set_timer(_proofTimer, dispatch_time(DISPATCH_TIME_NOW, 0),
                              50ull * NSEC_PER_MSEC, 10ull * NSEC_PER_MSEC);
    __weak DSAppDelegate *weakSelf = self;
    dispatch_source_set_event_handler(_proofTimer, ^{
        DSAppDelegate *strongSelf = weakSelf;
        if (strongSelf != nil) {
            [strongSelf proofTimerTick];
        }
    });
    dispatch_resume(_proofTimer);
}

- (void)stopProofTimer
{
    if (_proofTimer != NULL) {
        dispatch_source_cancel(_proofTimer);
        _proofTimer = NULL;
    }
}

- (void)proofTimerTick
{
    if (DSHostProofConsumeCommand(@"proof-cmd-hold-i")) {
        [self proofDispatchKeyCode:6 characters:@"z"];
    }
    if (DSHostProofConsumeCommand(@"proof-cmd-hold-up")) {
        [self proofDispatchKeyCode:126 characters:@""];
    }
    if (DSHostProofConsumeCommand(@"proof-cmd-focus-loss")) {
        [self windowDidResignKey:[NSNotification notificationWithName:NSWindowDidResignKeyNotification object:_window]];
    }
    if (DSHostProofConsumeCommand(@"proof-cmd-fail-audio")) {
        DSHostProofFailAudioStart = 1;
    }
    if (DSHostProofConsumeCommand(@"proof-cmd-quit")) {
        [self proofRequestQuit];
    }
    if (_latestObservation != nil) {
        (void)DSHostWriteNativeUIState([self proofStateRecordForObservation:_latestObservation]);
    }
}

/* Dispatch one real keyDown through the guest responder without a keyUp. */
- (void)proofDispatchKeyCode:(unsigned short)keyCode characters:(NSString *)characters
{
    NSEvent *event = [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0
                                    timestamp:NSProcessInfo.processInfo.systemUptime
                                   windowNumber:_window.windowNumber context:nil
                                     characters:characters charactersIgnoringModifiers:characters
                                     isARepeat:NO keyCode:keyCode];

    [_guestView keyDown:event];
}

/* Stop the session, publish its final zeroed state, then exit. The explicit
 * counters prove the resources were released before the process exit. */
- (void)proofRequestQuit
{
    if (_sessionStopped || _session == nil) {
        exit(0);
    }
    _terminationRequested = YES;
    __weak DSAppDelegate *weakSelf = self;
    [_session stopWithCompletion:^{
        DSAppDelegate *strongSelf = weakSelf;
        if (strongSelf != nil) {
            strongSelf->_sessionStopped = YES;
            if (strongSelf->_latestObservation != nil) {
                (void)DSHostWriteNativeUIState([strongSelf proofStateRecordForObservation:strongSelf->_latestObservation]);
            }
        }
        exit(0);
    }];
}

- (NSString *)proofStateRecordForObservation:(DSHostObservation *)observation
{
    NSString *result = @"idle";

    if (observation.refusal.length != 0u) {
        result = observation.proofRefusalCode.length != 0u ? observation.proofRefusalCode : @"refusal";
    } else if (observation.running) {
        result = @"running";
    } else if (observation.guestReady) {
        result = @"ready";
    }
    return [NSString stringWithFormat:
        @"generation=%llu result=%@ mclk=%llu ready_mclk=%llu running=%u ready=%u machine_active=%u frame_published=%u "
        @"raw_video=%llu raw_pcm=%llu frame_number=%llu frame_w=%u frame_h=%u pcm_queued=%u "
        @"callbacks=%llu consumed=%llu underflow=%llu overflow=%llu core_lost=%llu stale_callbacks=%llu "
        @"in_flight=%llu input_ack_mask=%u input_ack_gen=%llu input_ack_mclk=%llu outcome=%02X pad=%02X dir=%02X "
        @"fixture_read=%u palette=%04X palette_valid=%u pcm_nonzero=%u pcm_peak=%u presented=%llu "
        @"stale_publications=%llu old_deliveries=%llu worker_running=%u temp_buffer=%u scoped_access=%u fd_open=%d acks=%@\n",
        (unsigned long long)observation.generation, result, (unsigned long long)observation.machineTime,
        (unsigned long long)observation.proofReadyMclk,
        observation.running ? 1u : 0u, observation.guestReady ? 1u : 0u,
        observation.proofMachineActive ? 1u : 0u, observation.proofFramePublished ? 1u : 0u,
        (unsigned long long)observation.rawVideoRecords, (unsigned long long)observation.rawPCMFrames,
        (unsigned long long)observation.frameNumber, (unsigned)observation.frameWidth, (unsigned)observation.frameHeight,
        observation.proofQueuedPCMFrames,
        (unsigned long long)[self->_audioOutput callbackCount], (unsigned long long)[self->_audioOutput consumedFrameCount],
        (unsigned long long)[self->_audioOutput underflowFrameCount], (unsigned long long)[self->_audioOutput overflowFrameCount],
        (unsigned long long)[self->_audioOutput coreLostFrameCount], (unsigned long long)[self->_audioOutput staleCallbackCount],
        (unsigned long long)[self->_audioOutput inFlightCallbackCount],
        observation.proofInputAckMask, (unsigned long long)observation.proofInputAckGeneration,
        (unsigned long long)observation.proofInputAckTime, (unsigned)observation.proofOutcomeByte,
        (unsigned)observation.proofPadByte, (unsigned)observation.proofDirectionByte,
        observation.proofFixtureRead ? 1u : 0u, (unsigned)observation.proofRawPalette,
        observation.proofRawPaletteValid ? 1u : 0u, observation.proofRawPCMNonzero ? 1u : 0u,
        observation.proofRawPCMPeak, (unsigned long long)_guestView.presentationCount,
        (unsigned long long)observation.proofStalePublications, (unsigned long long)_proofOldGenerationDeliveries,
        observation.proofWorkerRunning ? 1u : 0u,
        observation.proofTempBufferActive ? 1u : 0u, observation.proofScopedAccessActive ? 1u : 0u,
        (int)observation.proofFDOpen, observation.proofAckLog ?: @""];
}

- (void)finishPacing
{
    if (_traceFinished) return;
    _traceFinished = YES;
    [_session stopWithCompletion:^{
        BOOL observedAudio = [self->_audioOutput callbackCount] != 0u && ![self->_audioOutput proofQuiesceTimedOut] &&
                             [self->_audioOutput inFlightCallbackCount] == 0u;
        NSString *diagnosis = self->_traceAudioDiagnosis ? [self->_audioOutput audioDiagnosisLog] : @"";
        printf("PACE_ENDPOINT draw=%s audio=%s\n%s%s%s", self->_paceDrew ? "ordinary" : "unavailable",
            observedAudio ? "device" : "unavailable",
            self->_session.pacingTrace.UTF8String, self->_audioOutput.pacingAudioLog.UTF8String, diagnosis.UTF8String);
        fflush(stdout);
        self->_sessionStopped = YES;
        [NSApp terminate:nil];
    }];
}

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
        if (_paceMode && _traceAudioDiagnosis) {
            if (_audioOutput != nil) {
                printf("%s", _audioOutput.audioDiagnosisLog.UTF8String);
            } else {
                printf("AUDIO_DIAG_BEGIN version=1 status=refused generation=na timebase_numer=na timebase_denom=na source_rate=na producer_capacity=na callback_capacity=na producer_count=na callback_count=na saturated=na quiesced=0 start_status=unavailable callback_status=unobserved route_start_status=missing route_stop_status=missing furthest_endpoint=audio_storage\nAUDIO_DIAG_FAILURE reason=trace_unavailable\nAUDIO_DIAG_END status=refused producer_rows=na callback_rows=na\n");
            }
        }
        printf("NATIVE_TRACER outcome=error\n");
        fflush(stdout);
        _sessionStopped = YES;
        [NSApp terminate:nil];
        return;
    }
    [_session stopWithCompletion:^{
        printf("HARNESS_ERROR NATIVE_TRACER reason=%s\n", refusal ? "load_refused" : code.UTF8String);
        printf("NATIVE_TEARDOWN worker=joined audio=stopped guest=cleared\n");
        if (self->_paceMode && self->_traceAudioDiagnosis) {
            printf("%s", self->_audioOutput.audioDiagnosisLog.UTF8String);
        }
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
    _terminating = YES;
#if defined(DS_HOST_PROOF)
    [self stopProofTimer];
#endif
    _panelGeneration++;
    if (_panelOpen) {
        [_openPanel cancel:nil];
        _panelOpen = NO;
        _openPanel = nil;
    }
    if (_deactivationObserver != nil) {
        [NSNotificationCenter.defaultCenter removeObserver:_deactivationObserver];
        _deactivationObserver = nil;
    }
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

- (void)applicationWillTerminate:(NSNotification *)notification
{
    (void)notification;
    _terminating = YES;
#if defined(DS_HOST_PROOF)
    [self stopProofTimer];
#endif
    _panelGeneration++;
    if (_openPanel != nil) {
        [_openPanel cancel:nil];
        _openPanel = nil;
    }
    if (_deactivationObserver != nil) {
        [NSNotificationCenter.defaultCenter removeObserver:_deactivationObserver];
        _deactivationObserver = nil;
    }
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
        if (strcmp(argv[index], "--trace") == 0 || strcmp(argv[index], "--pacing-app") == 0) traceMode = 1;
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
