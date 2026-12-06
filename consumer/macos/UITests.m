/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
#import <XCTest/XCTest.h>
#import <XCUIAutomation/XCUIAutomation.h>
#import <AppKit/AppKit.h>

#include <time.h>
#include <unistd.h>

@interface NativeHostUITests : XCTestCase
@property (nonatomic, strong) XCUIApplication *diagnosticApp;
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

- (XCUIApplication *)launchPlayer
{
    return [self launchPlayerWithPickerSequence:nil];
}

- (XCUIApplication *)launchPlayerWithPickerSequence:(NSString *)sequence
{
    NSDictionary<NSString *, NSString *> *environment = NSProcessInfo.processInfo.environment;
    NSString *appPath = environment[@"DS_UI_APP_PATH"] ?: @"";
    NSString *fixtureDirectory = environment[@"DS_UI_FIXTURE_DIR"] ?: @"";
    if (appPath.length == 0u || fixtureDirectory.length == 0u || [self channelPath].length == 0u) {
        [self writeProofFile:@"harness-error" contents:@"reason=missing_environment\n"];
        XCTFail(@"native UI proof environment is unavailable");
        return nil;
    }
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

- (BOOL)waitForAppToQuit:(XCUIApplication *)app
{
    uint64_t start = [self monotonicNanoseconds];
    while (start != 0u && [self monotonicNanoseconds] - start < UINT64_C(15000000000)) {
        if (app.state == XCUIApplicationStateNotRunning) return YES;
        struct timespec pause = {.tv_sec = 0, .tv_nsec = 20000000L};
        (void)nanosleep(&pause, NULL);
    }
    return app.state == XCUIApplicationStateNotRunning;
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
        ![self require:[self statusFitsWindow:app] caseName:@"minimum_window_loading_layout"]) return;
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
        ![self require:[self statusFitsWindow:app] caseName:@"refusal_copy_fits_minimum_window"] ||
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
        ![self require:[self statusFitsWindow:app] caseName:@"unsupported_loading_minimum_layout"]) return;
    [self releaseCompletionBarrier];
    if (![self require:[self waitForStatus:refusal app:app timeout:8.0] caseName:@"unsupported_bounded_refusal"] ||
        ![self require:openButton.isEnabled && !resetButton.isEnabled caseName:@"unsupported_recovery_controls"] ||
        ![self require:[[[self guestScreen:app].value description] isEqualToString:@""] caseName:@"unsupported_guest_cleared"] ||
        ![self require:[self statusFitsWindow:app] caseName:@"unsupported_refusal_layout"]) return;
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

    if (![self require:[self waitForStatus:@"Ready to play" app:app timeout:8.0] caseName:@"seam_idle_status"] ||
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
