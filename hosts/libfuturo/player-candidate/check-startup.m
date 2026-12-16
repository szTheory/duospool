// SPDX-License-Identifier: MIT OR Apache-2.0
// SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors

#import <AppKit/AppKit.h>
#import <CoreGraphics/CoreGraphics.h>
#include <libproc.h>
#include <signal.h>
#include <stdio.h>

static BOOL picker_visible(pid_t pid) {
  CFArrayRef windows = CGWindowListCopyWindowInfo(
      kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements,
      kCGNullWindowID);
  NSArray<NSDictionary *> *entries = CFBridgingRelease(windows);
  for (NSDictionary *window in entries) {
    NSNumber *owner = window[(__bridge NSString *)kCGWindowOwnerPID];
    NSNumber *layer = window[(__bridge NSString *)kCGWindowLayer];
    NSString *name = window[(__bridge NSString *)kCGWindowName];
    if (owner.intValue == pid && layer.intValue == 0 &&
        ([name isEqualToString:@"Open"] ||
         [name localizedCaseInsensitiveContainsString:@"choose a file"])) {
      return YES;
    }
  }
  return NO;
}

static BOOL wait_for_exit(NSTask *player, NSTimeInterval seconds) {
  const NSTimeInterval deadline = NSProcessInfo.processInfo.systemUptime + seconds;
  while (player.isRunning && NSProcessInfo.processInfo.systemUptime < deadline) {
    [NSThread sleepForTimeInterval:0.05];
  }
  return !player.isRunning;
}

int main(int argc, const char *argv[]) {
  @autoreleasepool {
    if (argc != 2) {
      fputs("usage: check-startup STAGED_EXECUTABLE\n", stderr);
      return 2;
    }
    NSTask *player = [[NSTask alloc] init];
    NSString *path = [NSString stringWithUTF8String:argv[1]];
    player.executableURL = [NSURL fileURLWithPath:path];
    NSError *error = nil;
    if (![player launchAndReturnError:&error]) {
      fprintf(stderr, "local_player_startup: %s\n", error.localizedDescription.UTF8String);
      return 1;
    }

    const pid_t pid = player.processIdentifier;
    const NSTimeInterval deadline = NSProcessInfo.processInfo.systemUptime + 8.0;
    BOOL visible = NO;
    BOOL activated = NO;
    while (player.isRunning && NSProcessInfo.processInfo.systemUptime < deadline) {
      activated = NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier == pid;
      visible = picker_visible(pid);
      if (activated || visible) {
        break;
      }
      [NSThread sleepForTimeInterval:0.05];
    }

    if (player.isRunning) {
      [player terminate];
    }
    if (!wait_for_exit(player, 2.0)) {
      char currentPath[PROC_PIDPATHINFO_MAXSIZE];
      NSString *expectedPath = player.executableURL.URLByResolvingSymlinksInPath.path;
      if (proc_pidpath(pid, currentPath, sizeof(currentPath)) > 0 &&
          [expectedPath isEqualToString:[NSString stringWithUTF8String:currentPath]] &&
          player.isRunning) {
        kill(pid, SIGKILL);
      }
    }
    if (!wait_for_exit(player, 2.0) || !visible || activated) {
      fprintf(stderr, "local_player_startup: picker=%d activated=%d exited=%d result=fail\n",
              visible, activated, !player.isRunning);
      return 1;
    }
    puts("local_player_startup: picker=visible activation=background teardown=confirmed result=pass");
    return 0;
  }
}
