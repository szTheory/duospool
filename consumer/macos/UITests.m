/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
#import <XCTest/XCTest.h>
#import <XCUIAutomation/XCUIAutomation.h>
#import <AppKit/AppKit.h>

#include <errno.h>
#include <math.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>

@interface NativeHostUITests : XCTestCase
@property (nonatomic, strong) XCUIApplication *diagnosticApp;
@property (nonatomic) pid_t lastAppPID;
- (XCUIElement *)button:(NSString *)identifier app:(XCUIApplication *)app;
- (XCUIElement *)statusField:(XCUIApplication *)app;
@end

@implementation NativeHostUITests

- (uint64_t)monotonicNanoseconds
{
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0 || now.tv_sec < 0) return 0u;
    return (uint64_t)now.tv_sec * UINT64_C(1000000000) + (uint64_t)now.tv_nsec;
}

- (NSString *)channelPath
{
    return NSProcessInfo.processInfo.environment[@"DUOSPOOL_UI_PROOF_CHANNEL"] ?: @"";
}

- (NSString *)proofPath:(NSString *)name
{
    return [[self channelPath] stringByAppendingPathComponent:name];
}

- (void)writeProofFile:(NSString *)name contents:(NSString *)contents
{
    if ([self channelPath].length == 0u) return;
    NSData *bytes = [contents dataUsingEncoding:NSUTF8StringEncoding];
    (void)[bytes writeToFile:[self proofPath:name] options:NSDataWritingAtomic error:nil];
}

- (NSString *)readProofFile:(NSString *)name
{
    return [NSString stringWithContentsOfFile:[self proofPath:name] encoding:NSUTF8StringEncoding error:nil] ?: @"";
}

- (BOOL)waitForProofFile:(NSString *)name timeout:(NSTimeInterval)timeout
{
    uint64_t start = [self monotonicNanoseconds];
    uint64_t duration = (uint64_t)(timeout * 1000000000.0);
    while (start != 0u && [self monotonicNanoseconds] - start < duration) {
        if ([NSFileManager.defaultManager fileExistsAtPath:[self proofPath:name]]) return YES;
        struct timespec pause = {.tv_sec = 0, .tv_nsec = 20000000L};
        (void)nanosleep(&pause, NULL);
    }
    return NO;
}

- (BOOL)require:(BOOL)condition caseName:(NSString *)caseName
{
    if (!condition) {
        if (![NSFileManager.defaultManager fileExistsAtPath:[self proofPath:@"assertion-failed"]]) {
            [self writeProofFile:@"assertion-failed" contents:[NSString stringWithFormat:@"case=%@\n", caseName]];
        }
        if (([caseName hasPrefix:@"lifecycle_"] || [caseName hasPrefix:@"cycle_"]) &&
            ![NSFileManager.defaultManager fileExistsAtPath:[self proofPath:@"lifecycle-diagnostic"]]) {
            [self writeProofFile:@"lifecycle-diagnostic" contents:[self readProofFile:@"native-ui-state"]];
        }
        if ([caseName hasPrefix:@"seam_"] && self.diagnosticApp != nil &&
            ![NSFileManager.defaultManager fileExistsAtPath:[self proofPath:@"app-picker-diagnostic"]]) {
            XCUIApplication *app = self.diagnosticApp;
            NSString *statusValue = [[self statusField:app].value description] ?: @"";
            NSArray<NSString *> *knownStatuses = @[
                @"Ready to play", @"Opening image…", @"Running", @"Restarting guest…",
                @"This image cannot be opened. Choose a supported HuCard image."
            ];
            NSString *status = [knownStatuses containsObject:statusValue] ? statusValue : @"other";
            NSString *configValue = [self readProofFile:@"picker-configuration"];
            NSString *responseValue = [self readProofFile:@"picker-response"];
            NSString *observationValue = [self readProofFile:@"native-ui-observation"];
            NSString *fixtureDirectory = NSProcessInfo.processInfo.environment[@"DS_UI_FIXTURE_DIR"] ?: @"";
            NSString *fixturePath = [fixtureDirectory stringByAppendingPathComponent:@"fixture-unusual.payload"];
            NSDictionary<NSFileAttributeKey, id> *fixtureAttributes =
                [NSFileManager.defaultManager attributesOfItemAtPath:fixturePath error:nil];
            unsigned long long fixtureByteCount = [fixtureAttributes[NSFileSize] unsignedLongLongValue];
            NSArray<NSString *> *knownResponses = @[
                @"response=cancel stage=scheduled\n", @"response=cancel stage=completed\n",
                @"response=fixture stage=scheduled\n", @"response=fixture stage=completed\n",
                @"response=unsupported stage=scheduled\n", @"response=unsupported stage=completed\n"
            ];
            NSString *configuration = configValue.length == 0u ? @"missing" : configValue;
            if ([configuration length] > 120u) configuration = @"other";
            NSString *response = responseValue.length == 0u ? @"missing" :
                ([knownResponses containsObject:responseValue] ? responseValue : @"other");
            NSCharacterSet *observationAlphabet = [NSCharacterSet characterSetWithCharactersInString:
                @"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_ =\n"];
            NSString *observation = observationValue.length == 0u ? @"missing" :
                (observationValue.length <= 160u &&
                 [observationValue rangeOfCharacterFromSet:observationAlphabet.invertedSet].location == NSNotFound
                     ? observationValue : @"other");
            NSString *fixtureSize = fixtureAttributes == nil ? @"missing" :
                (fixtureByteCount <= 1048576u ? [NSString stringWithFormat:@"%llu", fixtureByteCount] : @"other");
            NSString *diagnostic = [NSString stringWithFormat:
                @"case=%@ status=%@ open_enabled=%u reset_enabled=%u config=%@ response=%@ observation=%@ fixture_size=%@\n",
                caseName, status,
                [self button:@"open-hucard" app:app].isEnabled ? 1u : 0u,
                [self button:@"reset-guest" app:app].isEnabled ? 1u : 0u,
                configuration, response, observation, fixtureSize];
            [self writeProofFile:@"app-picker-diagnostic" contents:diagnostic];
        }
        XCTFail(@"native UI assertion failed: %@", caseName);
    }
    return condition;
}

- (void)markCasePassed:(NSString *)caseName
{
    [self writeProofFile:caseName contents:@"pass\n"];
}

- (void)clearProofStateFiles
{
    for (NSString *name in @[@"native-ui-state", @"native-ui-observation", @"lifecycle-diagnostic",
                             @"app-picker-diagnostic", @"panel-accessibility.txt"]) {
        (void)[NSFileManager.defaultManager removeItemAtPath:[self proofPath:name] error:nil];
    }
}

- (XCUIApplication *)launchPlayer
{
    return [self launchPlayerWithPickerSequence:nil];
}

- (XCUIApplication *)launchPlayerWithPickerSequence:(NSString *)sequence
{
    return [self launchPlayerWithPickerSequence:sequence failAudio:NO];
}

- (XCUIApplication *)launchPlayerWithPickerSequence:(NSString *)sequence failAudio:(BOOL)failAudio
{
    NSDictionary<NSString *, NSString *> *environment = NSProcessInfo.processInfo.environment;
    NSString *appPath = environment[@"DS_UI_APP_PATH"] ?: @"";
    NSString *fixtureDirectory = environment[@"DS_UI_FIXTURE_DIR"] ?: @"";
    if (appPath.length == 0u || fixtureDirectory.length == 0u || [self channelPath].length == 0u) {
        [self writeProofFile:@"harness-error" contents:@"reason=missing_environment\n"];
        XCTFail(@"native UI proof environment is unavailable");
        return nil;
    }
    [self clearProofStateFiles];
    NSURL *appURL = [NSURL fileURLWithPath:appPath isDirectory:YES];
    XCUIApplication *app = [[XCUIApplication alloc] initWithURL:appURL];
    self.diagnosticApp = app;
    NSMutableDictionary<NSString *, NSString *> *launchEnvironment = [@{
        @"DUOSPOOL_UI_PROOF_CHANNEL": [self channelPath],
    } mutableCopy];
    if (sequence != nil) {
        launchEnvironment[@"DUOSPOOL_UI_PROOF_PICKER"] = @"1";
        launchEnvironment[@"DUOSPOOL_UI_PROOF_PICKER_SEQUENCE"] = sequence;
        launchEnvironment[@"DS_UI_FIXTURE_DIR"] = fixtureDirectory;
    }
    if (failAudio) {
        launchEnvironment[@"DUOSPOOL_UI_PROOF_FAIL_AUDIO"] = @"1";
    }
    app.launchEnvironment = launchEnvironment;
    @try {
        [app launch];
    } @catch (NSException *exception) {
        (void)exception;
        [self writeProofFile:@"harness-error" contents:@"reason=app_launch_failed\n"];
        XCTFail(@"native UI proof could not launch its scratch app");
        return nil;
    }
    [app activate];
    NSString *bundleIdentifier = [NSBundle bundleWithURL:appURL].bundleIdentifier ?: @"";
    NSString *expectedExecutable = [appPath stringByAppendingPathComponent:@"Contents/MacOS/DuoSpool"];
    pid_t appPID = 0;
    uint64_t processLookupStart = [self monotonicNanoseconds];
    while (processLookupStart != 0u && [self monotonicNanoseconds] - processLookupStart < UINT64_C(5000000000)) {
        for (NSRunningApplication *runningApp in [NSRunningApplication runningApplicationsWithBundleIdentifier:bundleIdentifier]) {
            if ([runningApp.executableURL.path isEqualToString:expectedExecutable]) {
                appPID = runningApp.processIdentifier;
                break;
            }
        }
        if (appPID > 0) break;
        struct timespec pause = {.tv_sec = 0, .tv_nsec = 20000000L};
        (void)nanosleep(&pause, NULL);
    }
    if (appPID <= 0) {
        [self writeProofFile:@"harness-error" contents:@"reason=app_process_unavailable\n"];
        XCTFail(@"native UI proof could not identify the scratch app process");
        return app;
    }
    NSString *pid = [NSString stringWithFormat:@"%d\n", (int)appPID];
    NSString *pidFile = [NSString stringWithFormat:@"app-%d.pid", (int)appPID];
    self.lastAppPID = appPID;
    [self writeProofFile:pidFile contents:pid];
    if (![self waitForProofFile:pidFile timeout:1.0]) {
        [self writeProofFile:@"harness-error" contents:@"reason=pid_channel_write_failed\n"];
        [app terminate];
        XCTFail(@"native UI proof could not record its scratch app process");
        return app;
    }
    if (![app.windows.firstMatch waitForExistenceWithTimeout:15.0]) {
        [self writeProofFile:@"harness-error" contents:@"reason=window_unavailable\n"];
        XCTFail(@"native UI proof could not observe the scratch app window");
        return app;
    }
    (void)fixtureDirectory;
    return app;
}

- (XCUIElement *)button:(NSString *)identifier app:(XCUIApplication *)app
{
    return [[app.buttons matchingIdentifier:identifier] firstMatch];
}

- (XCUIElement *)statusField:(XCUIApplication *)app
{
    return [[app.staticTexts matchingIdentifier:@"host-status"] firstMatch];
}

- (XCUIElement *)guestScreen:(XCUIApplication *)app
{
    return [[[app descendantsMatchingType:XCUIElementTypeAny] matchingIdentifier:@"guest-screen"] firstMatch];
}

- (BOOL)waitForStatus:(NSString *)expected app:(XCUIApplication *)app timeout:(NSTimeInterval)timeout
{
    uint64_t start = [self monotonicNanoseconds];
    uint64_t duration = (uint64_t)(timeout * 1000000000.0);
    XCUIElement *status = [self statusField:app];
    while (start != 0u && [self monotonicNanoseconds] - start < duration) {
        if (status.exists && [[status.value description] isEqualToString:expected]) return YES;
        struct timespec pause = {.tv_sec = 0, .tv_nsec = 20000000L};
        (void)nanosleep(&pause, NULL);
    }
    return NO;
}

- (BOOL)waitForCancelButton:(XCUIApplication *)app timeout:(NSTimeInterval)timeout
{
    return [self waitForPanelButton:@"Cancel" app:app timeout:timeout] != nil;
}

- (XCUIElement *)waitForPanelButton:(NSString *)label app:(XCUIApplication *)app timeout:(NSTimeInterval)timeout
{
    uint64_t start = [self monotonicNanoseconds];
    uint64_t duration = (uint64_t)(timeout * 1000000000.0);
    while (start != 0u && [self monotonicNanoseconds] - start < duration) {
        XCUIElement *button = [self panelButton:label app:app];
        if (button != nil) return button;
        struct timespec pause = {.tv_sec = 0, .tv_nsec = 20000000L};
        (void)nanosleep(&pause, NULL);
    }
    return [self panelButton:label app:app];
}

- (NSArray<XCUIElementQuery *> *)panelContainers:(XCUIApplication *)app
{
    return @[app.sheets, app.dialogs];
}

- (XCUIElement *)openPanelWindow:(XCUIApplication *)app
{
    XCUIElement *panel = [[app.windows matchingIdentifier:@"open-panel"] firstMatch];
    if (panel.exists) return panel;
    panel = [[app.windows matchingPredicate:[NSPredicate predicateWithFormat:@"label == %@", @"Open HuCard Image"]] firstMatch];
    if (panel.exists) return panel;
    return nil;
}

- (XCUIElement *)panelButton:(NSString *)label app:(XCUIApplication *)app
{
    NSPredicate *predicate = [NSPredicate predicateWithFormat:@"label == %@", label];
    XCUIElement *panel = [self openPanelWindow:app];
    if (panel != nil) {
        XCUIElement *button = [[panel descendantsMatchingType:XCUIElementTypeButton] matchingPredicate:predicate].firstMatch;
        if (button.exists) return button;
    }
    for (XCUIElementQuery *container in [self panelContainers:app]) {
        XCUIElement *button = [[container.buttons matchingPredicate:predicate] firstMatch];
        if (button.exists) return button;
    }
    return nil;
}

- (XCUIElement *)waitForPanelTextField:(XCUIApplication *)app timeout:(NSTimeInterval)timeout
{
    uint64_t start = [self monotonicNanoseconds];
    uint64_t duration = (uint64_t)(timeout * 1000000000.0);
    while (start != 0u && [self monotonicNanoseconds] - start < duration) {
        XCUIElement *panel = [self openPanelWindow:app];
        if (panel != nil) {
            XCUIElement *field = [panel descendantsMatchingType:XCUIElementTypeTextField].firstMatch;
            if (field.exists) return field;
        }
        for (XCUIElementQuery *container in [self panelContainers:app]) {
            XCUIElement *field = container.textFields.firstMatch;
            if (field.exists) return field;
        }
        struct timespec pause = {.tv_sec = 0, .tv_nsec = 20000000L};
        (void)nanosleep(&pause, NULL);
    }
    XCUIElement *panel = [self openPanelWindow:app];
    if (panel != nil) {
        XCUIElement *field = [panel descendantsMatchingType:XCUIElementTypeTextField].firstMatch;
        if (field.exists) return field;
    }
    for (XCUIElementQuery *container in [self panelContainers:app]) {
        XCUIElement *field = container.textFields.firstMatch;
        if (field.exists) return field;
    }
    return nil;
}

- (void)capturePanelAccessibilityForApp:(XCUIApplication *)app
{
    XCUIElement *panel = [self openPanelWindow:app];
    NSString *snapshot = @"";
    if (panel != nil) {
        snapshot = [NSString stringWithFormat:@"PANEL_WINDOW\n%@\nPANEL_DESCENDANTS\n%@\n",
            panel.debugDescription, [panel descendantsMatchingType:XCUIElementTypeAny].debugDescription];
    } else {
        snapshot = [NSString stringWithFormat:@"SHEETS\n%@\nDIALOGS\n%@\n", app.sheets.debugDescription, app.dialogs.debugDescription];
    }
    if (snapshot.length > 8192u) snapshot = [snapshot substringToIndex:8192u];
    [self writeProofFile:@"panel-accessibility.txt" contents:snapshot];
}

- (BOOL)openPanelWithKeyboard:(XCUIApplication *)app
{
    [app activate];
    [app typeKey:@"o" modifierFlags:XCUIKeyModifierCommand];
    if (![self waitForStatus:@"Opening image…" app:app timeout:5.0]) {
        [self capturePanelAccessibilityForApp:app];
        return NO;
    }
    if ([self waitForCancelButton:app timeout:8.0]) return YES;
    if ([self waitForStatus:@"Opening image…" app:app timeout:0.2]) {
        [self writeProofFile:@"harness-error" contents:@"reason=system_panel_not_accessible\n"];
    }
    [self capturePanelAccessibilityForApp:app];
    return NO;
}

- (BOOL)openAppPickerSeamWithKeyboard:(XCUIApplication *)app
{
    [app activate];
    [app typeKey:@"o" modifierFlags:XCUIKeyModifierCommand];
    return [self waitForStatus:@"Opening image…" app:app timeout:3.0];
}

- (BOOL)cancelPanel:(XCUIApplication *)app
{
    XCUIElement *cancel = [self waitForPanelButton:@"Cancel" app:app timeout:5.0];
    if (cancel == nil) return NO;
    [cancel click];
    return YES;
}

- (BOOL)selectFileNamed:(NSString *)filename app:(XCUIApplication *)app
{
    NSString *fixtureDirectory = NSProcessInfo.processInfo.environment[@"DS_UI_FIXTURE_DIR"] ?: @"";
    NSString *filePath = [fixtureDirectory stringByAppendingPathComponent:filename];
    [app typeKey:@"g" modifierFlags:(XCUIKeyModifierCommand | XCUIKeyModifierShift)];
    XCUIElement *field = [self waitForPanelTextField:app timeout:5.0];
    if (field == nil) {
        [self writeProofFile:@"harness-error" contents:@"reason=go_to_folder_field_unavailable\n"];
        [self capturePanelAccessibilityForApp:app];
        return NO;
    }
    [field click];
    [field typeText:filePath];
    [app typeKey:XCUIKeyboardKeyReturn modifierFlags:0];
    XCUIElement *open = [self waitForPanelButton:@"Open" app:app timeout:3.0];
    if (open != nil) {
        [open click];
        return YES;
    }
    if (![self waitForCancelButton:app timeout:0.2]) return YES;
    return NO;
}

- (void)prepareCompletionBarrier
{
    for (NSString *name in @[@"completion.hold", @"completion.release", @"completion.entered", @"native-ui-observation"]) {
        (void)[NSFileManager.defaultManager removeItemAtPath:[self proofPath:name] error:nil];
    }
    [self writeProofFile:@"completion.hold" contents:@"hold\n"];
}

- (BOOL)waitForCompletionBarrier
{
    return [self waitForProofFile:@"completion.entered" timeout:6.0];
}

- (void)releaseCompletionBarrier
{
    [self writeProofFile:@"completion.release" contents:@"release\n"];
}

- (NSString *)observationValue:(NSString *)key fromRecord:(NSString *)record
{
    for (NSString *part in [record componentsSeparatedByCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet]) {
        NSString *prefix = [key stringByAppendingString:@"="];
        if ([part hasPrefix:prefix]) return [part substringFromIndex:prefix.length];
    }
    return @"";
}

/* The single idle acceptance rule: a fresh idle app publishes no state record,
 * so an empty record is idle; otherwise the record must show a stopped session.
 * A running record (running=1 or result=running) is never idle. */
- (BOOL)stateRecordIsIdle:(NSString *)record
{
    if (record.length == 0u) return YES;
    return [[self observationValue:@"running" fromRecord:record] isEqualToString:@"0"] &&
           [[self observationValue:@"machine_active" fromRecord:record] isEqualToString:@"0"] &&
           [[self observationValue:@"result" fromRecord:record] isEqualToString:@"idle"];
}

/* Wait for the post-launch idle state deterministically: clear a stale non-idle
 * state record once (no picker command has run in this launch, so the new app
 * cannot be running), then require both the UI status and an idle-or-absent
 * live state record within the caller's existing bound. */
- (NSString *)waitForFreshIdleState:(XCUIApplication *)app timeout:(NSTimeInterval)timeout
{
    NSString *staleRecord = [self readProofFile:@"native-ui-state"];
    if (staleRecord.length != 0u && ![self stateRecordIsIdle:staleRecord]) {
        [self writeProofFile:@"lifecycle-diagnostic"
                    contents:[NSString stringWithFormat:@"stale=%@", staleRecord]];
        (void)[NSFileManager.defaultManager removeItemAtPath:[self proofPath:@"native-ui-state"] error:nil];
    }
    uint64_t start = [self monotonicNanoseconds];
    uint64_t duration = (uint64_t)(timeout * 1000000000.0);
    XCUIElement *status = [self statusField:app];
    NSString *lastStatus = @"";
    NSString *lastRecord = @"";
    while (start != 0u && [self monotonicNanoseconds] - start < duration) {
        lastStatus = status.exists ? ([[status value] description] ?: @"") : @"";
        lastRecord = [self readProofFile:@"native-ui-state"];
        if ([lastStatus isEqualToString:@"Ready to play"] &&
            (lastRecord.length == 0u || [self stateRecordIsIdle:lastRecord])) return @"idle";
        struct timespec pause = {.tv_sec = 0, .tv_nsec = 20000000L};
        (void)nanosleep(&pause, NULL);
    }
    lastStatus = status.exists ? ([[status value] description] ?: @"") : @"";
    lastRecord = [self readProofFile:@"native-ui-state"];
    [self writeProofFile:@"lifecycle-diagnostic"
                contents:[NSString stringWithFormat:@"reason=idle_status_timeout status=%@\nrecord=%@\n",
                          lastStatus, lastRecord]];
    return @"";
}

/* Prove the idle predicate can fail on every gate UI run: a running record is
 * rejected while idle and absent records are accepted. Deterministic, no file
 * or clock dependency. */
- (BOOL)requireIdlePredicateLive:(NSString *)caseName
{
    NSString *runningRecord = @"generation=1 result=running running=1 machine_active=1 frame_published=1";
    NSString *idleRecord = @"generation=0 result=idle running=0 machine_active=0 frame_published=0";
    BOOL rejectsRunning = ![self stateRecordIsIdle:runningRecord];
    BOOL acceptsIdle = [self stateRecordIsIdle:idleRecord];
    BOOL acceptsAbsent = [self stateRecordIsIdle:@""];
    return [self require:(rejectsRunning && acceptsIdle && acceptsAbsent) caseName:caseName];
}

- (NSString *)waitForObservationResult:(NSString *)result
                     generationGreater:(uint64_t)minimumGeneration
                               timeout:(NSTimeInterval)timeout
{
    uint64_t start = [self monotonicNanoseconds];
    uint64_t duration = (uint64_t)(timeout * 1000000000.0);
    while (start != 0u && [self monotonicNanoseconds] - start < duration) {
        NSString *record = [self readProofFile:@"native-ui-observation"];
        NSString *observedResult = [self observationValue:@"result" fromRecord:record];
        NSString *generationText = [self observationValue:@"generation" fromRecord:record];
        uint64_t generation = (uint64_t)generationText.longLongValue;
        if ([observedResult isEqualToString:result] && generation > minimumGeneration) return record;
        struct timespec pause = {.tv_sec = 0, .tv_nsec = 20000000L};
        (void)nanosleep(&pause, NULL);
    }
    return @"";
}

- (BOOL)resizeWindowToMinimum:(XCUIApplication *)app
{
    XCUIElement *window = app.windows.firstMatch;
    if (!window.exists) return NO;
    XCUICoordinate *start = [window coordinateWithNormalizedOffset:CGVectorMake(1.0, 1.0)];
    XCUICoordinate *end = [start coordinateWithOffset:CGVectorMake(-240.0, -180.0)];
    [start pressForDuration:0.1 thenDragToCoordinate:end];
    uint64_t startTime = [self monotonicNanoseconds];
    while (startTime != 0u && [self monotonicNanoseconds] - startTime < UINT64_C(3000000000)) {
        CGRect frame = window.frame;
        if (frame.size.width <= 580.0 && frame.size.height <= 470.0) return YES;
        struct timespec pause = {.tv_sec = 0, .tv_nsec = 20000000L};
        (void)nanosleep(&pause, NULL);
    }
    return NO;
}

- (BOOL)statusFitsWindow:(XCUIApplication *)app
{
    CGRect windowFrame = app.windows.firstMatch.frame;
    CGRect statusFrame = [self statusField:app].frame;
    return CGRectContainsRect(windowFrame, statusFrame) && statusFrame.size.width > 0.0 && statusFrame.size.height > 0.0;
}

/* Mirror the production status attributes exactly (PlayerApp.m setStatusText:,
 * lines 736-743): [NSFont systemFontOfSize:11.0 weight:NSFontWeightRegular] with
 * an NSMutableParagraphStyle that wraps by word and uses a 1.4 line-height
 * multiple. The field itself keeps maximumNumberOfLines = 4 and
 * NSLineBreakByWordWrapping (PlayerApp.m lines 446-449). A change to that code
 * must change this measurement too or review will catch the drift. */
- (NSDictionary<NSAttributedStringKey, id> *)statusTextAttributes
{
    NSMutableParagraphStyle *paragraph = [[NSMutableParagraphStyle alloc] init];
    paragraph.lineBreakMode = NSLineBreakByWordWrapping;
    paragraph.lineHeightMultiple = 1.4;
    return @{
        NSFontAttributeName: [NSFont systemFontOfSize:11.0 weight:NSFontWeightRegular],
        NSParagraphStyleAttributeName: paragraph,
    };
}

- (CGRect)measureStatusText:(NSString *)text width:(CGFloat)width
{
    NSAttributedString *attributed = [[NSAttributedString alloc] initWithString:text
                                                                     attributes:[self statusTextAttributes]];
    return [attributed boundingRectWithSize:CGSizeMake(width, CGFLOAT_MAX)
                                    options:(NSStringDrawingUsesLineFragmentOrigin | NSStringDrawingUsesFontLeading)];
}

/* Frame containment is only the precondition; the production copy must also
 * render unclipped. The live accessibility value must be the full string, the
 * wrapped bounding rect measured at the live field width with the production
 * attributes must fit the field height (1.0 pt rounding tolerance), and the
 * wrapped line count must stay within the field's four-line maximum so the text
 * is neither vertically clipped nor ellipsis-truncated. */
- (BOOL)statusCopyRendersUnclipped:(NSString *)expectedText caseName:(NSString *)caseName app:(XCUIApplication *)app
{
    if (![self statusFitsWindow:app]) return [self require:NO caseName:caseName];
    CGRect statusFrame = [self statusField:app].frame;
    NSString *liveValue = [[self statusField:app].value description] ?: @"";
    NSFont *font = [NSFont systemFontOfSize:11.0 weight:NSFontWeightRegular];
    CGRect textRect = [self measureStatusText:expectedText width:statusFrame.size.width];
    CGFloat lineHeight = (font.ascender - font.descender + font.leading) * 1.4;
    NSUInteger lineCount = lineHeight > 0.0 ? (NSUInteger)ceil(textRect.size.height / lineHeight) : 0u;
    BOOL valueMatches = [liveValue isEqualToString:expectedText];
    BOOL heightFits = textRect.size.height <= statusFrame.size.height + 1.0;
    BOOL linesFit = lineCount <= 4u;
    return [self require:(valueMatches && heightFits && linesFit) caseName:caseName];
}

- (BOOL)waitForAppToQuit:(XCUIApplication *)app
{
    pid_t pid = self.lastAppPID;
    uint64_t start = [self monotonicNanoseconds];
    while (start != 0u && [self monotonicNanoseconds] - start < UINT64_C(15000000000)) {
        if (app.state == XCUIApplicationStateNotRunning) return YES;
        if (pid > 0 && kill(pid, 0) != 0 && errno == ESRCH) return YES;
        struct timespec pause = {.tv_sec = 0, .tv_nsec = 20000000L};
        (void)nanosleep(&pause, NULL);
    }
    if (app.state == XCUIApplicationStateNotRunning) return YES;
    return pid > 0 && kill(pid, 0) != 0 && errno == ESRCH;
}

- (BOOL)refuseFile:(NSString *)filename app:(XCUIApplication *)app
{
    if (![self openPanelWithKeyboard:app] || ![self selectFileNamed:filename app:app]) return NO;
    NSString *refusal = @"This image cannot be opened. Choose a supported HuCard image.";
    return [self waitForStatus:refusal app:app timeout:8.0] &&
           [self button:@"open-hucard" app:app].isEnabled &&
           ![self button:@"reset-guest" app:app].isEnabled &&
           [[[self guestScreen:app].value description] isEqualToString:@""];
}

- (BOOL)recoverWithFixture:(XCUIApplication *)app
{
    return [self openPanelWithKeyboard:app] && [self selectFileNamed:@"fixture-unusual.payload" app:app] &&
           [self waitForStatus:@"Running" app:app timeout:8.0];
}

- (NSString *)fixturePath:(NSString *)name
{
    NSString *fixtureDirectory = NSProcessInfo.processInfo.environment[@"DS_UI_FIXTURE_DIR"] ?: @"";
    return [fixtureDirectory stringByAppendingPathComponent:name];
}

- (NSString *)waitForStatePredicate:(BOOL (^)(NSString *state))predicate timeout:(NSTimeInterval)timeout
{
    uint64_t start = [self monotonicNanoseconds];
    uint64_t duration = (uint64_t)(timeout * 1000000000.0);
    while (start != 0u && [self monotonicNanoseconds] - start < duration) {
        NSString *state = [self readProofFile:@"native-ui-state"];
        if (state.length != 0u && predicate(state)) return state;
        struct timespec pause = {.tv_sec = 0, .tv_nsec = 20000000L};
        (void)nanosleep(&pause, NULL);
    }
    return @"";
}

- (NSString *)waitForStateField:(NSString *)key equals:(NSString *)expected timeout:(NSTimeInterval)timeout
{
    return [self waitForStatePredicate:^BOOL(NSString *state) {
        return [[self observationValue:key fromRecord:state] isEqualToString:expected];
    } timeout:timeout];
}

- (BOOL)ackLog:(NSString *)log containsMask:(uint32_t)mask
{
    NSString *prefix = [NSString stringWithFormat:@"%u:", mask];
    for (NSString *entry in [log componentsSeparatedByString:@";"]) {
        if ([entry hasPrefix:prefix]) return YES;
    }
    return NO;
}

- (NSString *)waitForAckMask:(uint32_t)mask timeout:(NSTimeInterval)timeout
{
    return [self waitForStatePredicate:^BOOL(NSString *state) {
        return [self ackLog:[self observationValue:@"acks" fromRecord:state] containsMask:mask];
    } timeout:timeout];
}

- (void)clickGuestScreen:(XCUIApplication *)app
{
    XCUIElement *guest = [self guestScreen:app];
    if (guest.exists) {
        [guest click];
    }
}

- (BOOL)typeGuestKey:(NSString *)key app:(XCUIApplication *)app
{
    @try {
        [app typeKey:key modifierFlags:0];
        return YES;
    } @catch (NSException *exception) {
        (void)exception;
        return NO;
    }
}

- (BOOL)waitForRunningState:(XCUIApplication *)app timeout:(NSTimeInterval)timeout
{
    return [self waitForStatus:@"Running" app:app timeout:timeout] &&
           [self waitForStateField:@"running" equals:@"1" timeout:timeout].length != 0u;
}

- (void)requestQuit
{
    [self writeProofFile:@"proof-cmd-quit" contents:@"1\n"];
}

- (BOOL)requireQuitState:(NSString *)caseName
{
    NSString *state = [self readProofFile:@"native-ui-state"];
    return [self require:state.length != 0u &&
                         [[self observationValue:@"machine_active" fromRecord:state] isEqualToString:@"0"] &&
                         [[self observationValue:@"worker_running" fromRecord:state] isEqualToString:@"0"] &&
                         [[self observationValue:@"frame_published" fromRecord:state] isEqualToString:@"0"] &&
                         [[self observationValue:@"pcm_queued" fromRecord:state] isEqualToString:@"0"] &&
                         [[self observationValue:@"temp_buffer" fromRecord:state] isEqualToString:@"0"] &&
                         [[self observationValue:@"scoped_access" fromRecord:state] isEqualToString:@"0"] &&
                         [[self observationValue:@"fd_open" fromRecord:state] isEqualToString:@"0"]
                 caseName:caseName];
}

- (void)testNativeLocalPlayLifecycle
{
    if (![self requireIdlePredicateLive:@"lifecycle_idle_control"]) return;
    NSString *refusal = @"This image cannot be opened. Choose a supported HuCard image.";
    NSString *sequence = @"fixture,fixture,fixture,fixture,fixture,fixture,fixture,fixture,fixture,fixture";
    XCUIApplication *app = [self launchPlayerWithPickerSequence:sequence];
    if (app == nil) return;
    XCUIElement *openButton = [self button:@"open-hucard" app:app];
    XCUIElement *resetButton = [self button:@"reset-guest" app:app];

    if (![self require:[self waitForFreshIdleState:app timeout:8.0].length != 0u caseName:@"lifecycle_idle"] ||
        ![self require:[self openAppPickerSeamWithKeyboard:app] caseName:@"lifecycle_open"] ||
        ![self require:[self waitForRunningState:app timeout:15.0] caseName:@"lifecycle_running"] ||
        ![self require:resetButton.isEnabled caseName:@"lifecycle_reset_enabled"]) return;

    NSString *bootState = [self waitForStatePredicate:^BOOL(NSString *state) {
        return [[self observationValue:@"running" fromRecord:state] isEqualToString:@"1"] &&
               [[self observationValue:@"frame_published" fromRecord:state] isEqualToString:@"1"] &&
               [[self observationValue:@"presented" fromRecord:state] longLongValue] > 0;
    } timeout:15.0];
    if (![self require:bootState.length != 0u caseName:@"lifecycle_boot_state"]) return;
    /* The first device audio callback can arrive one proof tick after the frame is
     * published, so poll the live native-ui-state record on a monotonic clock and
     * fail only on a bounded timeout, never on a same-snapshot race. */
    NSString *callbackState = [self waitForStatePredicate:^BOOL(NSString *state) {
        return [[self observationValue:@"callbacks" fromRecord:state] longLongValue] > 0;
    } timeout:15.0];
    if (![self require:callbackState.length != 0u caseName:@"lifecycle_device_callback"]) return;
    uint64_t readyMclk = (uint64_t)[[self observationValue:@"ready_mclk" fromRecord:bootState] longLongValue];
    uint64_t rawVideo = (uint64_t)[[self observationValue:@"raw_video" fromRecord:bootState] longLongValue];
    uint64_t rawPcm = (uint64_t)[[self observationValue:@"raw_pcm" fromRecord:bootState] longLongValue];
    uint64_t presented = (uint64_t)[[self observationValue:@"presented" fromRecord:bootState] longLongValue];
    uint64_t generationBefore = (uint64_t)[[self observationValue:@"generation" fromRecord:bootState] longLongValue];
    if (![self require:readyMclk > 0u && readyMclk <= 1000000u caseName:@"lifecycle_readiness_bound"] ||
        ![self require:rawVideo > 0u caseName:@"lifecycle_raw_video"] ||
        ![self require:rawPcm > 0u caseName:@"lifecycle_raw_pcm"] ||
        ![self require:[[self observationValue:@"frame_published" fromRecord:bootState] isEqualToString:@"1"]
                caseName:@"lifecycle_frame_published"] ||
        ![self require:presented > 0u caseName:@"lifecycle_actual_draw"] ||
        ![self require:[[self observationValue:@"machine_active" fromRecord:bootState] isEqualToString:@"1"]
                caseName:@"lifecycle_machine_active"] ||
        ![self require:[[self observationValue:@"temp_buffer" fromRecord:bootState] isEqualToString:@"0"]
                caseName:@"lifecycle_temp_released"] ||
        ![self require:[[self observationValue:@"scoped_access" fromRecord:bootState] isEqualToString:@"0"]
                caseName:@"lifecycle_scope_released"] ||
        ![self require:[[self observationValue:@"fd_open" fromRecord:bootState] isEqualToString:@"0"]
                caseName:@"lifecycle_fd_released"]) return;
    [self markCasePassed:@"case-lifecycle-boot"];

    /* Ordinary keyboard commands arrive through XCUIAutomation. The cumulative
     * acknowledgement log proves each public logical mask reached the guest. */
    [self clickGuestScreen:app];
    if (![self require:[self typeGuestKey:@"z" app:app] caseName:@"lifecycle_key_i_sent"] ||
        ![self require:[self waitForAckMask:1u timeout:5.0].length != 0u caseName:@"lifecycle_key_i"]) return;
    if (![self require:[self typeGuestKey:@"x" app:app] caseName:@"lifecycle_key_ii_sent"] ||
        ![self require:[self waitForAckMask:2u timeout:5.0].length != 0u caseName:@"lifecycle_key_ii"]) return;
    if (![self require:[self typeGuestKey:XCUIKeyboardKeyUpArrow app:app] caseName:@"lifecycle_key_up_sent"] ||
        ![self require:[self waitForAckMask:(1u << 4u) timeout:5.0].length != 0u caseName:@"lifecycle_key_up"]) return;
    if (![self require:[self typeGuestKey:XCUIKeyboardKeyRightArrow app:app] caseName:@"lifecycle_key_right_sent"] ||
        ![self require:[self waitForAckMask:(1u << 5u) timeout:5.0].length != 0u caseName:@"lifecycle_key_right"]) return;
    if (![self require:[self typeGuestKey:XCUIKeyboardKeyDownArrow app:app] caseName:@"lifecycle_key_down_sent"] ||
        ![self require:[self waitForAckMask:(1u << 6u) timeout:5.0].length != 0u caseName:@"lifecycle_key_down"]) return;
    if (![self require:[self typeGuestKey:XCUIKeyboardKeyLeftArrow app:app] caseName:@"lifecycle_key_left_sent"] ||
        ![self require:[self waitForAckMask:(1u << 7u) timeout:5.0].length != 0u caseName:@"lifecycle_key_left"]) return;
    [self markCasePassed:@"case-lifecycle-keyboard"];

    /* A proof-only hook dispatches one real keyDown with no keyUp; window focus
     * loss must clear the held mask and release the guest. */
    [self writeProofFile:@"proof-cmd-hold-i" contents:@"1\n"];
    if (![self require:[self waitForStateField:@"outcome" equals:@"11" timeout:5.0].length != 0u
            caseName:@"lifecycle_held_i"]) return;
    [self writeProofFile:@"proof-cmd-focus-loss" contents:@"1\n"];
    if (![self require:[self waitForStateField:@"outcome" equals:@"13" timeout:5.0].length != 0u
            caseName:@"lifecycle_focus_release"] ||
        ![self require:[self waitForStateField:@"input_ack_mask" equals:@"0" timeout:5.0].length != 0u
            caseName:@"lifecycle_focus_zero"]) return;
    [self markCasePassed:@"case-lifecycle-held-focus"];

    /* Reset rereads the same selected scratch URL into a fresh generation with
     * neutral input and no stale publication or callback. */
    NSString *preResetState = [self readProofFile:@"native-ui-state"];
    uint64_t preResetMclk = (uint64_t)[[self observationValue:@"mclk" fromRecord:preResetState] longLongValue];
    [app typeKey:@"r" modifierFlags:XCUIKeyModifierCommand];
    if (![self require:[self waitForRunningState:app timeout:15.0] caseName:@"lifecycle_reset_running"]) return;
    NSString *resetState = [self waitForStatePredicate:^BOOL(NSString *state) {
        uint64_t generation = (uint64_t)[[self observationValue:@"generation" fromRecord:state] longLongValue];
        return generation > generationBefore && [[self observationValue:@"outcome" fromRecord:state] isEqualToString:@"10"];
    } timeout:15.0];
    if (![self require:resetState.length != 0u caseName:@"lifecycle_reset_generation"] ||
        ![self require:[[self observationValue:@"fixture_read" fromRecord:resetState] isEqualToString:@"1"]
                caseName:@"lifecycle_reset_reread"] ||
        ![self require:[[self observationValue:@"mclk" fromRecord:resetState] longLongValue] < (long long)preResetMclk
                caseName:@"lifecycle_reset_machine_time"] ||
        ![self require:[[self observationValue:@"old_deliveries" fromRecord:resetState] isEqualToString:@"0"]
                caseName:@"lifecycle_reset_no_old_delivery"] ||
        ![self require:[[self observationValue:@"stale_callbacks" fromRecord:resetState] isEqualToString:@"0"]
                caseName:@"lifecycle_reset_no_stale_callback"]) return;
    [self markCasePassed:@"case-lifecycle-reset"];

    /* A deleted scratch selection refuses the reset with no residual guest, and
     * the same picker recovers from a fresh copy. */
    NSString *fixturePath = [self fixturePath:@"fixture-unusual.payload"];
    NSString *backupPath = [self fixturePath:@"fixture-backup.payload"];
    (void)[NSFileManager.defaultManager removeItemAtPath:backupPath error:nil];
    if (![self require:[NSFileManager.defaultManager copyItemAtPath:fixturePath toPath:backupPath error:nil]
            caseName:@"lifecycle_fixture_backup"]) return;
    (void)[NSFileManager.defaultManager removeItemAtPath:fixturePath error:nil];
    [app typeKey:@"r" modifierFlags:XCUIKeyModifierCommand];
    if (![self require:[self waitForStatus:refusal app:app timeout:15.0] caseName:@"lifecycle_reset_refusal"]) return;
    /* This is the gate's only exercised refusal-display point. At the 560x420
     * minimum the full refusal copy must render unclipped with the production
     * attributes, not merely fit its frame. The narrow-width measurement is a
     * negative control: if it does not exceed the live field height, the
     * detector is vacuous. */
    if (![self require:[self resizeWindowToMinimum:app] caseName:@"lifecycle_refusal_minimum_window"] ||
        ![self statusCopyRendersUnclipped:refusal caseName:@"lifecycle_refusal_unclipped" app:app]) return;
    CGRect refusalStatusFrame = [self statusField:app].frame;
    CGRect narrowRefusalRect = [self measureStatusText:refusal width:200.0];
    if (![self require:narrowRefusalRect.size.height > refusalStatusFrame.size.height
            caseName:@"lifecycle_refusal_clipping_detector"]) return;
    NSString *refusalState = [self waitForStateField:@"result" equals:@"file_open_failed" timeout:5.0];
    if (![self require:refusalState.length != 0u caseName:@"lifecycle_reset_refusal_state"] ||
        ![self require:[[self observationValue:@"machine_active" fromRecord:refusalState] isEqualToString:@"0"]
                caseName:@"lifecycle_reset_refusal_no_machine"] ||
        ![self require:[[self observationValue:@"frame_published" fromRecord:refusalState] isEqualToString:@"0"]
                caseName:@"lifecycle_reset_refusal_no_frame"] ||
        ![self require:[[self observationValue:@"pcm_queued" fromRecord:refusalState] isEqualToString:@"0"]
                caseName:@"lifecycle_reset_refusal_no_audio"] ||
        ![self require:openButton.isEnabled && !resetButton.isEnabled caseName:@"lifecycle_reset_refusal_controls"]) return;
    if (![self require:[NSFileManager.defaultManager copyItemAtPath:backupPath toPath:fixturePath error:nil]
            caseName:@"lifecycle_fixture_restore"] ||
        ![self require:[self openAppPickerSeamWithKeyboard:app] caseName:@"lifecycle_recovery_open"] ||
        ![self require:[self waitForRunningState:app timeout:15.0] caseName:@"lifecycle_recovery_running"]) return;
    [self markCasePassed:@"case-lifecycle-reset-refusal"];

    /* Quit while running ends the volatile session and releases the app. */
    [self requestQuit];
    if (![self require:[self waitForAppToQuit:app] caseName:@"lifecycle_quit_running"] ||
        ![self requireQuitState:@"lifecycle_quit_running_state"]) return;
    [self markCasePassed:@"case-lifecycle-quit-running"];

    /* A proof-only audio-start failure traverses the real cleanup path. */
    XCUIApplication *failedApp = [self launchPlayerWithPickerSequence:@"fixture" failAudio:YES];
    if (failedApp == nil) return;
    if (![self require:[self waitForFreshIdleState:failedApp timeout:8.0].length != 0u caseName:@"lifecycle_fail_idle"] ||
        ![self require:[self openAppPickerSeamWithKeyboard:failedApp] caseName:@"lifecycle_fail_open"] ||
        ![self require:[self waitForStatus:refusal app:failedApp timeout:15.0] caseName:@"lifecycle_fail_refusal"]) return;
    NSString *failedState = [self waitForStateField:@"result" equals:@"audio_start_failed" timeout:5.0];
    if (![self require:failedState.length != 0u caseName:@"lifecycle_fail_state"] ||
        ![self require:[[self observationValue:@"machine_active" fromRecord:failedState] isEqualToString:@"0"]
                caseName:@"lifecycle_fail_no_machine"] ||
        ![self require:[[self observationValue:@"frame_published" fromRecord:failedState] isEqualToString:@"0"]
                caseName:@"lifecycle_fail_no_frame"] ||
        ![self require:[[self observationValue:@"pcm_queued" fromRecord:failedState] isEqualToString:@"0"]
                caseName:@"lifecycle_fail_no_audio"]) return;
    [failedApp terminate];
    [self markCasePassed:@"case-lifecycle-startup-failure"];

    /* Quit during selection, during the proof-build load barrier and during a
     * reset reread. Each ends the volatile session without a stale completion. */
    XCUIApplication *quitApp = [self launchPlayerWithPickerSequence:@"fixture,fixture,fixture"];
    if (quitApp == nil) return;
    if (![self require:[self waitForFreshIdleState:quitApp timeout:8.0].length != 0u caseName:@"quit_idle"] ||
        ![self require:[self openAppPickerSeamWithKeyboard:quitApp] caseName:@"quit_during_selection_open"]) return;
    [self requestQuit];
    if (![self require:[self waitForAppToQuit:quitApp] caseName:@"lifecycle_quit_selection"] ||
        ![self requireQuitState:@"lifecycle_quit_selection_state"]) return;

    quitApp = [self launchPlayerWithPickerSequence:@"fixture,fixture,fixture"];
    if (quitApp == nil) return;
    [self prepareCompletionBarrier];
    if (![self require:[self waitForFreshIdleState:quitApp timeout:8.0].length != 0u caseName:@"quit_barrier_idle"] ||
        ![self require:[self openAppPickerSeamWithKeyboard:quitApp] caseName:@"quit_barrier_open"] ||
        ![self require:[self waitForCompletionBarrier] caseName:@"quit_barrier_entered"]) return;
    [self requestQuit];
    if (![self require:[self waitForAppToQuit:quitApp] caseName:@"lifecycle_quit_boot"] ||
        ![self requireQuitState:@"lifecycle_quit_boot_state"]) return;
    [self releaseCompletionBarrier];

    quitApp = [self launchPlayerWithPickerSequence:@"fixture,fixture,fixture"];
    if (quitApp == nil) return;
    if (![self require:[self waitForFreshIdleState:quitApp timeout:8.0].length != 0u caseName:@"quit_reset_idle"] ||
        ![self require:[self openAppPickerSeamWithKeyboard:quitApp] caseName:@"quit_reset_open"] ||
        ![self require:[self waitForRunningState:quitApp timeout:15.0] caseName:@"quit_reset_running"]) return;
    [self prepareCompletionBarrier];
    [quitApp typeKey:@"r" modifierFlags:XCUIKeyModifierCommand];
    if (![self require:[self waitForCompletionBarrier] caseName:@"quit_reset_barrier"]) return;
    [self requestQuit];
    if (![self require:[self waitForAppToQuit:quitApp] caseName:@"lifecycle_quit_reset"] ||
        ![self requireQuitState:@"lifecycle_quit_reset_state"]) return;
    [self releaseCompletionBarrier];
    [self markCasePassed:@"case-lifecycle-quit-phases"];

    /* Three clean launch/open/reset/quit cycles with held input and queued
     * output. Each reset advances the generation with no stale publication or
     * callback from the old session. */
    for (NSUInteger cycle = 0u; cycle < 3u; cycle++) {
        XCUIApplication *cycleApp = [self launchPlayerWithPickerSequence:@"fixture"];
        if (cycleApp == nil) return;
        if (![self require:[self waitForFreshIdleState:cycleApp timeout:8.0].length != 0u caseName:@"cycle_idle"] ||
            ![self require:[self openAppPickerSeamWithKeyboard:cycleApp] caseName:@"cycle_open"] ||
            ![self require:[self waitForRunningState:cycleApp timeout:15.0] caseName:@"cycle_running"]) return;
        NSString *cycleState = [self readProofFile:@"native-ui-state"];
        uint64_t cycleGeneration = (uint64_t)[[self observationValue:@"generation" fromRecord:cycleState] longLongValue];
        [self writeProofFile:@"proof-cmd-hold-i" contents:@"1\n"];
        (void)[self waitForAckMask:1u timeout:5.0];
        [cycleApp typeKey:@"r" modifierFlags:XCUIKeyModifierCommand];
        if (![self require:[self waitForRunningState:cycleApp timeout:15.0] caseName:@"cycle_reset_running"]) return;
        NSString *cycleReset = [self waitForStatePredicate:^BOOL(NSString *state) {
            uint64_t generation = (uint64_t)[[self observationValue:@"generation" fromRecord:state] longLongValue];
            return generation > cycleGeneration;
        } timeout:15.0];
        if (![self require:cycleReset.length != 0u caseName:@"cycle_reset_generation"] ||
            ![self require:[[self observationValue:@"old_deliveries" fromRecord:cycleReset] isEqualToString:@"0"]
                    caseName:@"cycle_no_old_delivery"] ||
            ![self require:[[self observationValue:@"stale_callbacks" fromRecord:cycleReset] isEqualToString:@"0"]
                    caseName:@"cycle_no_stale_callback"]) return;
        [self requestQuit];
        if (![self require:[self waitForAppToQuit:cycleApp] caseName:@"cycle_quit"] ||
            ![self requireQuitState:@"cycle_quit_state"]) return;
    }
    [self markCasePassed:@"case-lifecycle-repeat-cycles"];
}

- (void)testPickerStatusRefusalAndUnsupportedRecovery
{
    XCUIApplication *app = [self launchPlayer];
    if (app == nil) return;
    NSString *refusal = @"This image cannot be opened. Choose a supported HuCard image.";
    XCUIElement *openButton = [self button:@"open-hucard" app:app];
    XCUIElement *resetButton = [self button:@"reset-guest" app:app];
    if (![self require:[self waitForStatus:@"Ready to play" app:app timeout:8.0] caseName:@"idle_status"] ||
        ![self require:[openButton.label isEqualToString:@"Open HuCard"] caseName:@"open_accessibility_label"] ||
        ![self require:[resetButton.label isEqualToString:@"Reset Guest"] caseName:@"reset_accessibility_label"] ||
        ![self require:[[self guestScreen:app].label isEqualToString:@"Guest screen"] caseName:@"guest_accessibility_label"] ||
        ![self require:[[self statusField:app].label isEqualToString:@"Host status"] caseName:@"status_accessibility_label"] ||
        ![self require:[[[self guestScreen:app].value description] isEqualToString:@"Ready to play. Open a HuCard image to begin."] caseName:@"idle_guest_accessibility"] ||
        ![self require:openButton.isEnabled && !resetButton.isEnabled caseName:@"idle_controls"] ||
        ![self require:[self openPanelWithKeyboard:app] caseName:@"open_shortcut_panel"] ||
        ![self require:[self waitForStatus:@"Opening image…" app:app timeout:4.0] caseName:@"panel_opening_status"] ||
        ![self require:!openButton.isEnabled && !resetButton.isEnabled caseName:@"panel_content_actions_disabled"] ||
        ![self require:[self cancelPanel:app] caseName:@"cancel_idle_panel"] ||
        ![self require:[self waitForStatus:@"Ready to play" app:app timeout:5.0] caseName:@"cancel_restores_idle"]) return;

    [self prepareCompletionBarrier];
    if (![self require:[self openPanelWithKeyboard:app] caseName:@"open_fixture_panel"] ||
        ![self require:[self selectFileNamed:@"fixture-unusual.payload" app:app] caseName:@"select_fixture_with_unusual_extension"] ||
        ![self require:[self waitForCompletionBarrier] caseName:@"fixture_completion_barrier"] ||
        ![self require:[self waitForStatus:@"Opening image…" app:app timeout:2.0] caseName:@"fixture_loading_visible"] ||
        ![self require:!openButton.isEnabled && !resetButton.isEnabled caseName:@"fixture_loading_controls_disabled"] ||
        ![self require:[self resizeWindowToMinimum:app] caseName:@"minimum_window_resize_responsive"] ||
        ![self statusCopyRendersUnclipped:@"Opening image…" caseName:@"minimum_window_loading_layout" app:app]) return;
    [app typeKey:@"o" modifierFlags:XCUIKeyModifierCommand];
    if (![self require:![[app.buttons matchingPredicate:[NSPredicate predicateWithFormat:@"label == %@", @"Cancel"]] firstMatch].exists
            caseName:@"no_second_picker_while_loading"]) return;
    [self releaseCompletionBarrier];
    if (![self require:[self waitForStatus:@"Running" app:app timeout:8.0] caseName:@"fixture_running_status"] ||
        ![self require:resetButton.isEnabled caseName:@"reset_enabled_after_frame"]) return;
    NSString *runningObservation = [self waitForObservationResult:@"guest_running" generationGreater:0u timeout:5.0];
    if (![self require:runningObservation.length != 0u caseName:@"running_proof_observation"]) return;
    uint64_t runningGeneration = (uint64_t)[[self observationValue:@"generation" fromRecord:runningObservation] longLongValue];

    [self prepareCompletionBarrier];
    [app typeKey:@"r" modifierFlags:XCUIKeyModifierCommand];
    if (![self require:[self waitForCompletionBarrier] caseName:@"reset_completion_barrier"] ||
        ![self require:[self waitForStatus:@"Restarting guest…" app:app timeout:3.0] caseName:@"resetting_status"] ||
        ![self require:!openButton.isEnabled && !resetButton.isEnabled caseName:@"resetting_controls_disabled"]) return;
    [self releaseCompletionBarrier];
    if (![self require:[self waitForStatus:@"Running" app:app timeout:8.0] caseName:@"reset_recovered_running"]) return;
    [self markCasePassed:@"case-open-cancel"];

    if (![self require:[self openPanelWithKeyboard:app] caseName:@"cancel_running_open"] ||
        ![self require:[self cancelPanel:app] caseName:@"cancel_running_panel"] ||
        ![self require:[self waitForStatus:@"Running" app:app timeout:5.0] caseName:@"cancel_preserves_active_guest"] ||
        ![self require:[[[self guestScreen:app].value description] isEqualToString:@"Guest image"] caseName:@"cancel_preserves_frame"]) return;

    if (![self require:[self refuseFile:@"malformed-empty.bin" app:app] caseName:@"empty_content_refused"] ||
        ![self statusCopyRendersUnclipped:refusal caseName:@"refusal_copy_fits_minimum_window" app:app] ||
        ![self require:[self recoverWithFixture:app] caseName:@"recover_after_empty_content"] ||
        ![self require:[self refuseFile:@"malformed-short.bin" app:app] caseName:@"short_content_refused"] ||
        ![self require:[self recoverWithFixture:app] caseName:@"recover_after_short_content"] ||
        ![self require:[self refuseFile:@"copier-prefixed.pce" app:app] caseName:@"copier_header_refused"] ||
        ![self require:[self recoverWithFixture:app] caseName:@"recover_after_copier_header"] ||
        ![self require:[self refuseFile:@"oversized.pce" app:app] caseName:@"oversized_content_refused"] ||
        ![self require:[self recoverWithFixture:app] caseName:@"recover_after_oversized_content"]) return;
    [self markCasePassed:@"case-refusal-recovery"];

    [self prepareCompletionBarrier];
    if (![self require:[self openPanelWithKeyboard:app] caseName:@"open_unsupported_panel"] ||
        ![self require:[self selectFileNamed:@"unsupported-196608.pce" app:app] caseName:@"select_independent_unsupported_image"] ||
        ![self require:[self waitForCompletionBarrier] caseName:@"unsupported_completion_barrier"] ||
        ![self require:[self waitForStatus:@"Opening image…" app:app timeout:3.0] caseName:@"unsupported_loading_responsive"] ||
        ![self require:!openButton.isEnabled && !resetButton.isEnabled caseName:@"unsupported_loading_controls_disabled"] ||
        ![self statusCopyRendersUnclipped:@"Opening image…" caseName:@"unsupported_loading_minimum_layout" app:app]) return;
    [self releaseCompletionBarrier];
    if (![self require:[self waitForStatus:refusal app:app timeout:8.0] caseName:@"unsupported_bounded_refusal"] ||
        ![self require:openButton.isEnabled && !resetButton.isEnabled caseName:@"unsupported_recovery_controls"] ||
        ![self require:[[[self guestScreen:app].value description] isEqualToString:@""] caseName:@"unsupported_guest_cleared"] ||
        ![self statusCopyRendersUnclipped:refusal caseName:@"unsupported_refusal_layout" app:app]) return;
    NSString *unsupportedObservation = [self waitForObservationResult:@"load.size_unsupported"
                                                    generationGreater:runningGeneration timeout:5.0];
    if (![self require:unsupportedObservation.length != 0u caseName:@"installed_boot_refusal_observed"] ||
        ![self require:[[self observationValue:@"machine_active" fromRecord:unsupportedObservation] isEqualToString:@"0"] caseName:@"unsupported_machine_torn_down"] ||
        ![self require:[[self observationValue:@"frame_published" fromRecord:unsupportedObservation] isEqualToString:@"0"] caseName:@"unsupported_frame_cleared"] ||
        ![self require:[[self observationValue:@"pcm_queued" fromRecord:unsupportedObservation] isEqualToString:@"0"] caseName:@"unsupported_audio_queue_cleared"] ||
        ![self require:(uint64_t)[[self observationValue:@"generation" fromRecord:unsupportedObservation] longLongValue] > runningGeneration
                caseName:@"unsupported_generation_advanced"] ||
        ![self require:[self recoverWithFixture:app] caseName:@"unsupported_panel_recovery"]) return;
    NSString *recoveredObservation = [self waitForObservationResult:@"guest_running"
                                                  generationGreater:(uint64_t)[[self observationValue:@"generation" fromRecord:unsupportedObservation] longLongValue]
                                                            timeout:5.0];
    if (![self require:recoveredObservation.length != 0u caseName:@"recovered_new_generation"] ||
        ![self require:[[self observationValue:@"machine_active" fromRecord:recoveredObservation] isEqualToString:@"1"] caseName:@"recovery_machine_active"] ||
        ![self require:[[self observationValue:@"frame_published" fromRecord:recoveredObservation] isEqualToString:@"1"] caseName:@"recovery_complete_frame"]) return;
    [self markCasePassed:@"case-unsupported-recovery"];
    [app terminate];
}

- (void)testAppSidePickerProofSeam
{
    XCUIApplication *app = [self launchPlayerWithPickerSequence:@"cancel,fixture,cancel,unsupported,fixture"];
    if (app == nil) return;
    XCUIElement *openButton = [self button:@"open-hucard" app:app];
    XCUIElement *resetButton = [self button:@"reset-guest" app:app];
    NSString *configuration = @"files=1 directories=0 multiple=0 create=0 title=Open HuCard Image prompt=Open\n";
    NSString *cancelled = @"response=cancel stage=completed\n";
    NSString *selectedFixture = @"response=fixture stage=completed\n";
    NSString *selectedUnsupported = @"response=unsupported stage=completed\n";

    if (![self require:[self waitForFreshIdleState:app timeout:8.0].length != 0u caseName:@"seam_idle_status"] ||
        ![self require:[self openAppPickerSeamWithKeyboard:app] caseName:@"seam_cancel_idle_open"] ||
        ![self require:!openButton.isEnabled && !resetButton.isEnabled caseName:@"seam_cancel_idle_pending_controls"]) return;
    if (![self require:[self waitForStatus:@"Ready to play" app:app timeout:5.0]
              caseName:@"seam_cancel_idle_restores_status"] ||
        ![self require:openButton.isEnabled && !resetButton.isEnabled caseName:@"seam_cancel_idle_restores_controls"] ||
        ![self require:[[[self guestScreen:app].value description] isEqualToString:@"Ready to play. Open a HuCard image to begin."]
                caseName:@"seam_cancel_idle_preserves_guest"] ||
        ![self require:[[self readProofFile:@"picker-configuration"] isEqualToString:configuration]
                caseName:@"seam_production_panel_configuration"] ||
        ![self require:[[self readProofFile:@"picker-response"] isEqualToString:cancelled]
                caseName:@"seam_cancel_idle_response"]) return;
    [self markCasePassed:@"case-app-picker-config"];
    [self markCasePassed:@"case-app-picker-cancel-idle"];

    if (![self require:[self openAppPickerSeamWithKeyboard:app] caseName:@"seam_fixture_open"] ||
        ![self require:!openButton.isEnabled && !resetButton.isEnabled caseName:@"seam_fixture_pending_controls"] ||
        ![self require:[self waitForStatus:@"Running" app:app timeout:10.0] caseName:@"seam_fixture_running"] ||
        ![self require:resetButton.isEnabled caseName:@"seam_fixture_reset_enabled"] ||
        ![self require:[[[self guestScreen:app].value description] isEqualToString:@"Guest image"] caseName:@"seam_fixture_guest"] ||
        ![self require:[[self readProofFile:@"picker-response"] isEqualToString:selectedFixture]
                caseName:@"seam_fixture_response"])
        return;
    NSString *runningObservation = [self waitForObservationResult:@"guest_running" generationGreater:0u timeout:5.0];
    if (![self require:runningObservation.length != 0u caseName:@"seam_fixture_observation"]) return;
    uint64_t runningGeneration = (uint64_t)[[self observationValue:@"generation" fromRecord:runningObservation] longLongValue];
    [self markCasePassed:@"case-app-picker-selection"];

    if (![self require:[self openAppPickerSeamWithKeyboard:app] caseName:@"seam_cancel_running_open"] ||
        ![self require:!openButton.isEnabled && !resetButton.isEnabled caseName:@"seam_cancel_running_pending_controls"] ||
        ![self require:[self waitForStatus:@"Running" app:app timeout:5.0] caseName:@"seam_cancel_running_status"] ||
        ![self require:openButton.isEnabled && resetButton.isEnabled caseName:@"seam_cancel_running_controls"] ||
        ![self require:[[[self guestScreen:app].value description] isEqualToString:@"Guest image"]
                caseName:@"seam_cancel_running_preserves_guest"] ||
        ![self require:[[self readProofFile:@"picker-response"] isEqualToString:cancelled]
                caseName:@"seam_cancel_running_response"]) return;
    [self markCasePassed:@"case-app-picker-cancel-running"];

    NSString *refusal = @"This image cannot be opened. Choose a supported HuCard image.";
    if (![self require:[self openAppPickerSeamWithKeyboard:app] caseName:@"seam_unsupported_open"] ||
        ![self require:!openButton.isEnabled && !resetButton.isEnabled caseName:@"seam_unsupported_pending_controls"] ||
        ![self require:[self waitForStatus:refusal app:app timeout:10.0] caseName:@"seam_unsupported_refusal"] ||
        ![self require:openButton.isEnabled && !resetButton.isEnabled caseName:@"seam_unsupported_controls"] ||
        ![self require:[[[self guestScreen:app].value description] isEqualToString:@""] caseName:@"seam_unsupported_guest_cleared"] ||
        ![self require:[[self readProofFile:@"picker-response"] isEqualToString:selectedUnsupported]
                caseName:@"seam_unsupported_response"])
        return;
    NSString *unsupportedObservation = [self waitForObservationResult:@"load.size_unsupported"
                                                    generationGreater:runningGeneration timeout:5.0];
    if (![self require:unsupportedObservation.length != 0u caseName:@"seam_unsupported_observation"] ||
        ![self require:[[self observationValue:@"machine_active" fromRecord:unsupportedObservation] isEqualToString:@"0"]
                caseName:@"seam_unsupported_machine_stopped"] ||
        ![self require:[[self observationValue:@"frame_published" fromRecord:unsupportedObservation] isEqualToString:@"0"]
                caseName:@"seam_unsupported_frame_cleared"] ||
        ![self require:[[self observationValue:@"pcm_queued" fromRecord:unsupportedObservation] isEqualToString:@"0"]
                caseName:@"seam_unsupported_audio_cleared"]) return;

    if (![self require:[self openAppPickerSeamWithKeyboard:app] caseName:@"seam_recovery_open"] ||
        ![self require:[self waitForStatus:@"Running" app:app timeout:10.0] caseName:@"seam_recovery_running"] ||
        ![self require:[[[self guestScreen:app].value description] isEqualToString:@"Guest image"]
                caseName:@"seam_recovery_guest"] ||
        ![self require:[[self readProofFile:@"picker-response"] isEqualToString:selectedFixture]
                caseName:@"seam_recovery_response"]) return;
    [self markCasePassed:@"case-app-picker-refusal-recovery"];
    [app terminate];
}

- (void)testQuitInvalidatesPanelAndPendingLoad
{
    XCUIApplication *app = [self launchPlayer];
    if (app == nil) return;
    if (![self require:[self openPanelWithKeyboard:app] caseName:@"quit_panel_open"] ||
        ![self require:[self waitForCancelButton:app timeout:5.0] caseName:@"quit_panel_visible"]) return;
    [app typeKey:@"q" modifierFlags:XCUIKeyModifierCommand];
    if (![self require:[self waitForAppToQuit:app] caseName:@"quit_during_panel"]) return;

    (void)[NSFileManager.defaultManager removeItemAtPath:[self proofPath:@"native-ui-observation"] error:nil];
    app = [self launchPlayer];
    if (app == nil) return;
    [self prepareCompletionBarrier];
    if (![self require:[self openPanelWithKeyboard:app] caseName:@"quit_load_open_panel"] ||
        ![self require:[self selectFileNamed:@"fixture-unusual.payload" app:app] caseName:@"quit_load_select_fixture"] ||
        ![self require:[self waitForCompletionBarrier] caseName:@"quit_load_barrier"]) return;
    [app typeKey:@"q" modifierFlags:XCUIKeyModifierCommand];
    if (![self require:[self waitForAppToQuit:app] caseName:@"quit_during_boot"] ||
        ![self require:![NSFileManager.defaultManager fileExistsAtPath:[self proofPath:@"native-ui-observation"]]
                caseName:@"quit_suppresses_stale_completion"]) return;
    [self markCasePassed:@"case-quit-invalidation"];
}

- (void)tearDown
{
    if (self.testRun.totalFailureCount != 0u && ![NSFileManager.defaultManager fileExistsAtPath:[self proofPath:@"assertion-failed"]]) {
        [self writeProofFile:@"assertion-failed" contents:@"case=unclassified_xctest_failure\n"];
    }
    [super tearDown];
}

@end
