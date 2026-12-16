// SPDX-License-Identifier: MIT OR Apache-2.0
// SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors

#import <AppKit/AppKit.h>
#import <objc/runtime.h>
#include <stdio.h>
#include <unistd.h>

@protocol SmokeSurface
@property(nonatomic, readonly) NSUInteger width;
@property(nonatomic, readonly) NSUInteger height;
@property(nonatomic, readonly) NSData *rgbaBytes;
@end

@protocol SmokeFrame
@property(nonatomic, readonly) uint64_t generation;
@property(nonatomic, readonly) uint64_t sequence;
@property(nonatomic, readonly) NSData *rawIndices;
@property(nonatomic, readonly) id<SmokeSurface> displaySurface;
@end

typedef void (^SmokePresentation)(id<SmokeFrame> frame);

@interface NSView (DuoSpoolSmokePresentation)
@property(nonatomic, copy) SmokePresentation presentationHandler;
@end

static NSString *mode;
static NSURL *fixture;
static NSOpenPanel *openPanel;
static NSView *gameView;
static SmokePresentation originalPresentation;
static Method panelURLMethod;
static NSURL *(*originalPanelURL)(id, SEL);
static BOOL suppliedURL;
static uint64_t generation;
static uint64_t sequence;
static NSUInteger completeFrames;
static BOOL finished;

static BOOL in_background(void) {
  return !NSApp.isActive &&
      NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier != getpid();
}

static NSURL *fixture_for_panel(id panel, SEL selector) {
  if ([NSThread isMainThread] && panel == openPanel) {
    suppliedURL = YES;
    return fixture;
  }
  return originalPanelURL(panel, selector);
}

static void restore_observers(void) {
  if (panelURLMethod != NULL) {
    method_setImplementation(panelURLMethod, (IMP)originalPanelURL);
    panelURLMethod = NULL;
  }
  if (gameView != nil) {
    gameView.presentationHandler = originalPresentation;
    gameView = nil;
  }
}

static void fail(const char *reason) {
  restore_observers();
  fprintf(stderr, "local_player_boot: result=fail reason=%s\n", reason);
  exit(EXIT_FAILURE);
}

static void observe_frame(id<SmokeFrame> frame) {
  if (finished || !suppliedURL || gameView.window.attachedSheet == openPanel) {
    return;
  }
  if (!in_background()) {
    fail("Player became frontmost");
  }

  const NSUInteger width = 256U;
  const NSUInteger height = 240U;
  const NSUInteger pixels = width * height;
  id<SmokeSurface> surface = frame.displaySurface;
  NSData *rgb = frame.rawIndices;
  NSData *rgba = surface.rgbaBytes;
  if (surface.width != width || surface.height != height ||
      rgb.length != pixels * 3U || rgba.length != pixels * 4U ||
      frame.generation == 0U || frame.sequence <= sequence ||
      (generation != 0U && frame.generation != generation)) {
    fail("incomplete frame or unordered presentation");
  }
  generation = frame.generation;
  sequence = frame.sequence;

  const uint8_t *raw = rgb.bytes;
  const uint8_t *display = rgba.bytes;
  NSUInteger nonblack = 0;
  for (NSUInteger pixel = 0; pixel < pixels; ++pixel) {
    const uint8_t *source = raw + pixel * 3U;
    const uint8_t *output = display + pixel * 4U;
    if (source[0] != output[0] || source[1] != output[1] ||
        source[2] != output[2] || output[3] != UINT8_MAX) {
      fail("RGB24 and opaque RGBA did not match");
    }
    nonblack += (source[0] | source[1] | source[2]) != 0U;
  }

  ++completeFrames;
  const BOOL pcEngine = [mode isEqualToString:@"pce"];
  if (pcEngine && nonblack != 0U) {
    fail("PC Engine frame was not black");
  }
  if (pcEngine ? completeFrames < 8U : nonblack == 0U) {
    return;
  }
  if (!pcEngine && nonblack != 256U) {
    fail("TurboGrafx-16 cue did not match");
  }

  finished = YES;
  dispatch_async(dispatch_get_main_queue(), ^{
    if (!in_background()) {
      fail("Player became frontmost");
    }
    NSWindow *window = gameView.window;
    restore_observers();
    [window orderOut:nil];
    printf("local_player_boot: mode=%s picker=completed activation=background width=%lu height=%lu "
           "generation=%llu sequence=%llu complete_frames=%lu nonblack=%lu result=pass\n",
           mode.UTF8String, (unsigned long)width, (unsigned long)height,
           (unsigned long long)generation, (unsigned long long)sequence,
           (unsigned long)completeFrames, (unsigned long)nonblack);
    fflush(stdout);
    exit(EXIT_SUCCESS);
  });
}

static void find_picker(void) {
  if (!in_background()) {
    fail("Player became frontmost at startup");
  }

  for (NSWindow *window in NSApp.windows) {
    NSWindow *sheet = window.attachedSheet;
    if (![sheet isKindOfClass:NSOpenPanel.class]) {
      continue;
    }
    openPanel = (NSOpenPanel *)sheet;
    window.title = @"DuoSpool";
    NSMenu *console = [NSApp.mainMenu itemWithTitle:@"Console"].submenu;
    NSMenuItem *selected = [console itemWithTitle:[mode isEqualToString:@"pce"]
        ? @"PC Engine" : @"TurboGrafx-16"];
    if (selected == nil || selected.target == nil || selected.action == NULL ||
        ![NSApp sendAction:selected.action to:selected.target from:selected] ||
        selected.state != NSControlStateValueOn) {
      fail("ordinary Console menu action did not select the mode");
    }

    for (NSView *view in window.contentView.subviews) {
      if ([view respondsToSelector:@selector(presentationHandler)] &&
          [view respondsToSelector:@selector(setPresentationHandler:)] &&
          view.presentationHandler != nil) {
        gameView = view;
        originalPresentation = view.presentationHandler;
        break;
      }
    }
    if (gameView == nil) {
      fail("ordinary presentation handler is missing");
    }
    gameView.presentationHandler = ^(id<SmokeFrame> frame) {
      originalPresentation(frame);
      observe_frame(frame);
    };

    panelURLMethod = class_getInstanceMethod(openPanel.class, @selector(URL));
    if (panelURLMethod == NULL) {
      fail("ordinary picker URL getter is missing");
    }
    originalPanelURL = (NSURL *(*)(id, SEL))method_setImplementation(
        panelURLMethod, (IMP)fixture_for_panel);
    [window endSheet:openPanel returnCode:NSModalResponseOK];
    return;
  }

  dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 50 * NSEC_PER_MSEC),
                 dispatch_get_main_queue(), ^{ find_picker(); });
}

__attribute__((constructor)) static void begin_smoke(void) {
  dispatch_async(dispatch_get_main_queue(), ^{
    NSDictionary<NSString *, NSString *> *environment = NSProcessInfo.processInfo.environment;
    mode = environment[@"DUOSPOOL_SMOKE_MODE"];
    NSString *path = environment[@"DUOSPOOL_SMOKE_FIXTURE"];
    if ((![mode isEqualToString:@"tg16"] && ![mode isEqualToString:@"pce"]) ||
        !path.isAbsolutePath || ![path.lastPathComponent isEqualToString:@"io-probe.pce"]) {
      fail("expected smoke mode and checked fixture path");
    }
    fixture = [NSURL fileURLWithPath:path isDirectory:NO];
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 20 * NSEC_PER_SEC),
                   dispatch_get_main_queue(), ^{ fail("bounded production smoke timed out"); });
    find_picker();
  });
}
