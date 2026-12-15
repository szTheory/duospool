/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * FixtureTests.m - the installed fixture input oracle for the native macOS
 * worker (plan 12-03-02; INPUT-03, HOST-04, EVID-03, RIGHTS-02; T-12-07,
 * T-12-08). It drives the production DSMachineSession worker with the owned
 * 0BSD consumer_io fixture and reads the guest-authored DSV1 readiness block,
 * the raw pad byte at work RAM $0410, the authored outcome byte at $0411 and
 * the complete SEL direction byte at $0412 through the proof-only observation.
 *
 * Evidence is E0 repeatability for one authored fixture: it shows that this
 * host, through the production session and the installed public package,
 * reproduces the fixture's literal guest outcomes. It says nothing about
 * hardware, game support or the quality of the emulation.
 *
 * The audio output is a proof-only counter sink. This test owns input, guest
 * RAM, raw video palette and raw PCM observations; the device render path is
 * plan 12-04's. The production session, bounded FIFO, peeks and frame assembly
 * are the same code the player runs.
 */
#import "PlayerHost.h"

#include <dispatch/dispatch.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    DSFixtureId = 30,
    DSFixtureChecks = 1,
    DSFixtureWaitSeconds = 20
};

static NSCondition *g_condition;
static DSHostObservation *g_latest;
static NSMutableArray<NSNumber *> *g_ackMasks;
static NSMutableArray<NSNumber *> *g_ackTimes;
static NSMutableArray<NSNumber *> *g_ackMachineTimes;
static NSMutableArray<NSNumber *> *g_ackGenerations;
static NSMutableSet<NSNumber *> *g_palettes;
static uint64_t g_lastAckTime;
static uint64_t g_lastAckGeneration;
static BOOL g_stopped;
static int g_failures;
static int g_fixture_cases;

/* Count one logical fixture case and announce it. The increment lives only
 * here so the result line's case count is a measurement, never a literal, and
 * is never bumped by an assertion helper. */
static void ds_fixture_case(const char *name)
{
    g_fixture_cases++;
    printf("NATIVE_FIXTURE_CASE name=%s\n", name);
}

/* A proof-only audio sink: it counts pushed PCM frames and never starts a
 * device. The fixture proof observes the worker, FIFO and guest cues, not the
 * AVAudioSourceNode path. */
@interface DSFixtureAudioOutput : DSAudioOutput
- (uint64_t)pushedFrames;
@end

@implementation DSFixtureAudioOutput {
    uint64_t _pushedFrames;
}
- (BOOL)start:(NSString * _Nullable * _Nullable)error
{
    (void)error;
    return YES;
}
- (void)stopAndClear
{
}
- (BOOL)pushPCMBytes:(const uint8_t *)bytes byteCount:(uint64_t)byteCount frameCount:(uint32_t)count lost:(uint32_t)lost
                 seq:(uint64_t)seq first:(uint64_t)first startMclk:(uint64_t)startMclk endMclk:(uint64_t)endMclk
{
    (void)bytes;
    (void)byteCount;
    (void)lost;
    (void)seq;
    (void)first;
    (void)startMclk;
    (void)endMclk;
    _pushedFrames += (uint64_t)count;
    return YES;
}
- (uint32_t)queuedFrameCount
{
    return 0u;
}
- (uint64_t)pushedFrames
{
    return _pushedFrames;
}
@end

static void ds_assert(const char *caseName, const char *field, uint64_t actual, uint64_t expected)
{
    BOOL ok = actual == expected;
    printf("NATIVE_FIXTURE_ASSERT case=%s field=%s %s actual=%llu expected=%llu\n", caseName, field,
           ok ? "ok" : "FAIL", (unsigned long long)actual, (unsigned long long)expected);
    if (!ok) {
        g_failures++;
    }
}

static BOOL ds_expect_outcome(uint8_t actual, uint8_t expected)
{
    return actual == expected;
}

static DSHostObservation *ds_wait(BOOL (^predicate)(DSHostObservation *), NSTimeInterval seconds)
{
    NSDate *deadline = [NSDate dateWithTimeIntervalSinceNow:seconds];

    for (;;) {
        DSHostObservation *observation = nil;

        [g_condition lock];
        if (g_latest != nil && predicate(g_latest)) {
            observation = g_latest;
        } else {
            [g_condition waitUntilDate:deadline];
            if (g_latest != nil && predicate(g_latest)) {
                observation = g_latest;
            }
        }
        [g_condition unlock];
        if (observation != nil) {
            return observation;
        }
        if ([deadline timeIntervalSinceNow] <= 0) {
            return nil;
        }
    }
}

static NSUInteger ds_ack_count(void)
{
    NSUInteger count;

    [g_condition lock];
    count = g_ackMasks.count;
    [g_condition unlock];
    return count;
}

static uint32_t ds_ack_mask_at(NSUInteger index)
{
    uint32_t mask = 0u;

    [g_condition lock];
    if (index < g_ackMasks.count) {
        mask = g_ackMasks[index].unsignedIntValue;
    }
    [g_condition unlock];
    return mask;
}

static uint64_t ds_ack_time_at(NSUInteger index)
{
    uint64_t time = 0u;

    [g_condition lock];
    if (index < g_ackTimes.count) {
        time = g_ackTimes[index].unsignedLongLongValue;
    }
    [g_condition unlock];
    return time;
}

static uint64_t ds_ack_machine_time_at(NSUInteger index)
{
    uint64_t time = 0u;

    [g_condition lock];
    if (index < g_ackMachineTimes.count) {
        time = g_ackMachineTimes[index].unsignedLongLongValue;
    }
    [g_condition unlock];
    return time;
}

static uint64_t ds_ack_generation_at(NSUInteger index)
{
    uint64_t generation = 0u;

    [g_condition lock];
    if (index < g_ackGenerations.count) {
        generation = g_ackGenerations[index].unsignedLongLongValue;
    }
    [g_condition unlock];
    return generation;
}

static DSHostObservation *ds_wait_outcome(uint8_t outcome)
{
    return ds_wait(^BOOL(DSHostObservation *observation) {
        return observation.proofFixtureRead && observation.proofOutcomeByte == outcome;
    }, DSFixtureWaitSeconds);
}

static DSHostObservation *ds_wait_ack_mask(uint32_t mask)
{
    return ds_wait(^BOOL(DSHostObservation *observation) {
        return observation.proofInputAckMask == mask;
    }, DSFixtureWaitSeconds);
}

static void ds_report_input(const char *name, DSHostObservation *observation, uint8_t outcome, uint8_t pad, uint8_t direction)
{
    if (observation == nil) {
        printf("NATIVE_FIXTURE_INPUT name=%s FAIL reason=timeout\n", name);
        g_failures++;
        return;
    }
    printf("NATIVE_FIXTURE_INPUT name=%s outcome=%02X pad=%02X dir=%02X ack_mask=%u ack_gen=%llu ack_mclk=%llu\n",
           name, (unsigned)observation.proofOutcomeByte, (unsigned)observation.proofPadByte,
           (unsigned)observation.proofDirectionByte, observation.proofInputAckMask,
           (unsigned long long)observation.proofInputAckGeneration,
           (unsigned long long)observation.proofInputAckTime);
    ds_assert(name, "outcome", observation.proofOutcomeByte, outcome);
    ds_assert(name, "pad", observation.proofPadByte, pad);
    ds_assert(name, "direction", observation.proofDirectionByte, direction);
}

static void ds_record_observation(DSHostObservation *observation)
{
    if (observation.proofInputAckTime != g_lastAckTime || observation.proofInputAckGeneration != g_lastAckGeneration) {
        g_lastAckTime = observation.proofInputAckTime;
        g_lastAckGeneration = observation.proofInputAckGeneration;
        [g_ackMasks addObject:@(observation.proofInputAckMask)];
        [g_ackTimes addObject:@(observation.proofInputAckTime)];
        [g_ackMachineTimes addObject:@(observation.machineTime)];
        [g_ackGenerations addObject:@(observation.proofInputAckGeneration)];
    }
    if (observation.proofRawPaletteValid) {
        [g_palettes addObject:@(observation.proofRawPalette)];
    }
}

static int ds_run_cases(DSMachineSession *session, NSURL *url)
{
    DSHostObservation *ready;

    /* Fail-first control: the oracle must reject a deliberately wrong outcome
     * before the clean oracle is trusted. */
    ds_fixture_case("wrong-expected");
    if (ds_expect_outcome(0x10u, 0x11u)) {
        printf("NATIVE_FIXTURE_CONTROL wrong-expected BROKEN\n");
        g_failures++;
    } else {
        printf("NATIVE_FIXTURE_CONTROL wrong-expected ok\n");
    }

    [session openURL:url];
    ready = ds_wait(^BOOL(DSHostObservation *observation) {
        return observation.guestReady && observation.proofFixtureRead;
    }, DSFixtureWaitSeconds);
    if (ready == nil) {
        printf("NATIVE_FIXTURE_READY FAIL reason=timeout\n");
        g_failures++;
        return 1;
    }
    printf("NATIVE_FIXTURE_READY generation=%llu mclk=%llu outcome=%02X evidence=E0-repeatability-only\n",
           (unsigned long long)ready.generation, (unsigned long long)ready.machineTime,
           (unsigned)ready.proofOutcomeByte);

    /* neutral: the authored no-input state */
    ds_fixture_case("neutral");
    ds_report_input("neutral", ds_wait_outcome((uint8_t)0x10u), (uint8_t)0x10u, (uint8_t)0xFFu, (uint8_t)0xFFu);

    /* the neutral palette cue must be observed before any state change */
    ds_fixture_case("palette-neutral");
    {
        DSHostObservation *palette = ds_wait(^BOOL(DSHostObservation *observation) {
            return observation.proofRawPaletteValid && observation.proofRawPalette == 0x0166u;
        }, DSFixtureWaitSeconds);

        if (palette == nil) {
            printf("NATIVE_FIXTURE_PALETTE_NEUTRAL FAIL reason=timeout\n");
            g_failures++;
        } else {
            ds_assert("palette", "neutral", palette.proofRawPalette, 0x0166u);
            printf("NATIVE_FIXTURE_PALETTE_NEUTRAL ok value=%04X\n", (unsigned)palette.proofRawPalette);
        }
    }

    /* correct I: one mapped key produces its documented single bit */
    ds_fixture_case("i-only");
    [session enqueueInputMask:1u];
    ds_report_input("i-only", ds_wait_outcome((uint8_t)0x11u), (uint8_t)0x11u, (uint8_t)0xFEu, (uint8_t)0xFFu);

    /* wrong button II: a different nonzero logical mask */
    ds_fixture_case("ii-other");
    [session enqueueInputMask:2u];
    ds_report_input("ii-other", ds_wait_outcome((uint8_t)0x12u), (uint8_t)0x12u, (uint8_t)0xFDu, (uint8_t)0xFFu);

    /* release after a held state: the distinct released outcome */
    ds_fixture_case("released");
    [session enqueueInputMask:0u];
    ds_report_input("released", ds_wait_outcome((uint8_t)0x13u), (uint8_t)0x13u, (uint8_t)0xFFu, (uint8_t)0xFFu);

    /* chord: two held buttons combine in one mask */
    ds_fixture_case("chord");
    [session enqueueInputMask:(1u | (1u << 4u))];
    ds_report_input("chord", ds_wait_outcome((uint8_t)0x12u), (uint8_t)0x12u, (uint8_t)0xFEu, (uint8_t)0xFEu);

    /* unknown key / empty batch: a repeated level is a no-op */
    ds_fixture_case("empty-batch");
    {
        NSUInteger before = ds_ack_count();

        [session enqueueInputMask:(1u | (1u << 4u))];
        [NSThread sleepForTimeInterval:0.05];
        ds_assert("empty-batch", "no-new-ack", ds_ack_count(), before);
        printf("NATIVE_FIXTURE_EMPTY_BATCH ok ack_count=%lu\n", (unsigned long)before);
    }

    /* rapid same-boundary changes: arrival order is preserved and each mask is
     * applied at the run's actual returned machine time */
    ds_fixture_case("order");
    {
        NSUInteger before = ds_ack_count();
        DSHostObservation *observation;

        [session enqueueInputMask:1u];
        [session enqueueInputMask:2u];
        observation = ds_wait_ack_mask(2u);
        if (observation == nil) {
            printf("NATIVE_FIXTURE_ORDER FAIL reason=timeout\n");
            g_failures++;
        } else {
            NSUInteger after = ds_ack_count();

            ds_assert("order", "two-acks", after >= before + 2u ? 1u : 0u, 1u);
            ds_assert("order", "first", ds_ack_mask_at(before), 1u);
            ds_assert("order", "second", ds_ack_mask_at(before + 1u), 2u);
            ds_assert("order", "times-increase", ds_ack_time_at(before + 1u) > ds_ack_time_at(before) ? 1u : 0u, 1u);
            for (NSUInteger i = before; i < after; i++) {
                ds_assert("order", "time-is-machine-time", ds_ack_time_at(i), ds_ack_machine_time_at(i));
            }
            printf("NATIVE_FIXTURE_ORDER ok first=%u second=%u first_mclk=%llu second_mclk=%llu\n",
                   ds_ack_mask_at(before), ds_ack_mask_at(before + 1u),
                   (unsigned long long)ds_ack_time_at(before), (unsigned long long)ds_ack_time_at(before + 1u));
        }
    }

    /* queue pressure: saturate the 64-entry FIFO and reconcile the newest
     * authoritative level after the queue drains */
    ds_fixture_case("queue");
    {
        uint32_t i;
        DSHostObservation *observation;

        for (i = 0u; i < 200u; i++) {
            [session enqueueInputMask:(i & 1u) == 0u ? 1u : 2u];
        }
        [session enqueueInputMask:4u];
        observation = ds_wait_ack_mask(4u);
        if (observation == nil) {
            printf("NATIVE_FIXTURE_QUEUE FAIL reason=timeout\n");
            g_failures++;
        } else {
            ds_assert("queue", "final", observation.proofInputAckMask, 4u);
            ds_assert("queue", "lost", observation.proofInputLostTransitions > 0u ? 1u : 0u, 1u);
            printf("NATIVE_FIXTURE_QUEUE ok lost=%llu queued=%llu applied=%llu final=%u\n",
                   (unsigned long long)observation.proofInputLostTransitions,
                   (unsigned long long)observation.proofInputQueuedTransitions,
                   (unsigned long long)observation.proofInputAppliedTransitions,
                   observation.proofInputAckMask);
        }
    }

    /* focus loss: abandoned queued masks are discarded and a zero is applied
     * at the next boundary even when the FIFO was full */
    ds_fixture_case("focus-loss");
    {
        uint32_t i;
        DSHostObservation *observation;

        for (i = 0u; i < 64u; i++) {
            [session enqueueInputMask:(i & 1u) == 0u ? 1u : 2u];
        }
        [session enqueueFocusLoss];
        observation = ds_wait_ack_mask(0u);
        if (observation == nil) {
            printf("NATIVE_FIXTURE_FOCUS FAIL reason=timeout\n");
            g_failures++;
        } else {
            ds_assert("focus-loss", "zero", observation.proofInputAckMask, 0u);
            printf("NATIVE_FIXTURE_FOCUS ok ack_mask=0 ack_gen=%llu\n",
                   (unsigned long long)observation.proofInputAckGeneration);
        }
    }

    /* generation reset: fresh neutral guest and a neutral ack for the new
     * generation, with the old queued masks gone */
    ds_fixture_case("reset");
    {
        uint64_t oldGeneration = ready.generation;
        NSUInteger before = ds_ack_count();
        DSHostObservation *observation;

        [session reset];
        observation = ds_wait(^BOOL(DSHostObservation *candidate) {
            return candidate.generation > oldGeneration && candidate.guestReady && candidate.proofFixtureRead &&
                   candidate.proofOutcomeByte == 0x10u;
        }, DSFixtureWaitSeconds);
        if (observation == nil) {
            printf("NATIVE_FIXTURE_RESET FAIL reason=timeout\n");
            g_failures++;
        } else {
            NSUInteger after = ds_ack_count();
            BOOL sawNeutralAck = NO;

            for (NSUInteger i = before; i < after; i++) {
                if (ds_ack_mask_at(i) == 0u && ds_ack_generation_at(i) == observation.generation) {
                    sawNeutralAck = YES;
                }
            }
            ds_assert("reset", "generation", observation.generation > oldGeneration ? 1u : 0u, 1u);
            ds_assert("reset", "outcome", observation.proofOutcomeByte, 0x10u);
            ds_assert("reset", "pad", observation.proofPadByte, 0xFFu);
            ds_assert("reset", "neutral-ack", sawNeutralAck ? 1u : 0u, 1u);
            printf("NATIVE_FIXTURE_RESET ok generation=%llu mclk=%llu outcome=%02X\n",
                   (unsigned long long)observation.generation, (unsigned long long)observation.machineTime,
                   (unsigned)observation.proofOutcomeByte);
        }
    }

    /* raw palette and raw PCM: separate named observations, never a frame hash */
    ds_fixture_case("raw-observations");
    {
        DSHostObservation *observation = ds_wait(^BOOL(DSHostObservation *candidate) {
            return candidate.proofRawPaletteValid && candidate.proofRawPCMNonzero;
        }, DSFixtureWaitSeconds);
        BOOL sawNeutralPalette = [g_palettes containsObject:@(0x0166)];
        BOOL sawChangedPalette = [g_palettes containsObject:@(0x0038)] || [g_palettes containsObject:@(0x0007)] ||
                                 [g_palettes containsObject:@(0x01C0)];

        if (observation == nil) {
            printf("NATIVE_FIXTURE_PALETTE FAIL reason=timeout\n");
            printf("NATIVE_FIXTURE_PCM FAIL reason=timeout\n");
            g_failures++;
        } else {
            printf("NATIVE_FIXTURE_PALETTE ok neutral=%d changed=%d values=%lu evidence=E0-repeatability-only\n",
                   sawNeutralPalette ? 1 : 0, sawChangedPalette ? 1 : 0, (unsigned long)g_palettes.count);
            printf("NATIVE_FIXTURE_PCM ok frames=%llu nonzero=1 peak=%u evidence=E0-repeatability-only\n",
                   (unsigned long long)observation.rawPCMFrames, observation.proofRawPCMPeak);
            ds_assert("palette", "neutral", sawNeutralPalette ? 1u : 0u, 1u);
            ds_assert("palette", "changed", sawChangedPalette ? 1u : 0u, 1u);
            ds_assert("pcm", "nonzero", observation.proofRawPCMNonzero ? 1u : 0u, 1u);
            ds_assert("pcm", "peak", observation.proofRawPCMPeak > 0u ? 1u : 0u, 1u);
        }
    }

    return g_failures == 0 ? 0 : 1;
}

static void ds_pacing_fixture(NSURL *url, NSString *scenario)
{
    DSFixtureAudioOutput *audio = [[DSFixtureAudioOutput alloc] init];
    __block BOOL scheduled = NO;
    __block BOOL finishing = NO;
    __block __weak DSMachineSession *weakSession;
    DSMachineSession *session = [[DSMachineSession alloc] initWithAudioOutput:audio
        updateHandler:^(DSHostObservation *observation) {
            DSMachineSession *active = weakSession;
            if (finishing) return;
            if (!scheduled && observation.pacingRGBA == UINT32_C(0x92b6dbff)) {
                scheduled = YES;
                if (![scenario isEqualToString:@"neutral"]) {
                    [active enqueueInputMask:[scenario isEqualToString:@"ii"] ? 2u : 1u];
                }
            }
            if (observation.machineTime >= UINT64_C(10738635) || observation.refusal.length != 0u) {
                finishing = YES;
                [active stopWithCompletion:^{
                    printf("PACE_ENDPOINT draw=unavailable audio=synthetic\n%s", active.pacingTrace.UTF8String);
                    fflush(stdout);
                    exit(observation.refusal.length == 0u ? 0 : 2);
                }];
            }
        }];
    /* A small late wake must leave the cadence anchored. Older pacing
     * rebased on every overrun. A whole extra period exhausts catch-up. */
    if (DSHostAdvanceDeadline(1000u, 100u, 1040u) != 1100u ||
        DSHostAdvanceDeadline(1000u, 100u, 1110u) != 1100u ||
        DSHostAdvanceDeadline(1000u, 100u, 1210u) != 1210u ||
        DSHostAdvanceDeadline(UINT64_MAX - 10u, 100u, UINT64_MAX - 4u) != 0u) {
        fprintf(stderr, "PACE_ERROR deadline_policy\n");
        exit(1);
    }
    if (![session enablePacing:scenario]) exit(2);
    weakSession = session;
    [session openURL:url];
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 5 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
        (void)session;
        fprintf(stderr, "PACE_ERROR timeout\n");
        exit(2);
    });
    dispatch_main();
}

int main(int argc, char **argv)
{
    const char *fixturePath = NULL;
    const char *fixtureName = NULL;
    unsigned fixtureId = 0u;
    unsigned fixtureChecks = 0u;
    int i;

    const char *pace = NULL;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--pace") == 0 && i + 1 < argc) {
            pace = argv[++i];
        } else if (strcmp(argv[i], "--rom") == 0 && i + 1 < argc) {
            fixturePath = argv[++i];
        } else if (strcmp(argv[i], "--fixture") == 0 && i + 1 < argc) {
            fixtureName = argv[++i];
        } else if (strcmp(argv[i], "--id") == 0 && i + 1 < argc) {
            fixtureId = (unsigned)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--checks") == 0 && i + 1 < argc) {
            fixtureChecks = (unsigned)strtoul(argv[++i], NULL, 10);
        }
    }
    if (fixturePath == NULL || fixtureName == NULL || fixtureId != DSFixtureId || fixtureChecks != DSFixtureChecks) {
        fprintf(stderr, "HARNESS_ERROR FIXTURE_TEST reason=arguments\n");
        return 2;
    }
    if (strcmp(fixtureName, "consumer_io") != 0) {
        fprintf(stderr, "HARNESS_ERROR FIXTURE_TEST reason=fixture_name\n");
        return 2;
    }

    @autoreleasepool {
        if (pace != NULL) {
            ds_pacing_fixture([NSURL fileURLWithPath:[NSString stringWithUTF8String:fixturePath]],
                              [NSString stringWithUTF8String:pace]);
        }
        g_condition = [[NSCondition alloc] init];
        g_ackMasks = [NSMutableArray array];
        g_ackTimes = [NSMutableArray array];
        g_ackMachineTimes = [NSMutableArray array];
        g_ackGenerations = [NSMutableArray array];
        g_palettes = [NSMutableSet set];
        DSFixtureAudioOutput *audio = [[DSFixtureAudioOutput alloc] init];
        NSURL *url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:fixturePath]];
        DSMachineSession *session = [[DSMachineSession alloc] initWithAudioOutput:audio updateHandler:^(DSHostObservation *observation) {
            [g_condition lock];
            g_latest = observation;
            ds_record_observation(observation);
            [g_condition broadcast];
            [g_condition unlock];
        }];

        dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
            int code = ds_run_cases(session, url);

            [session stopWithCompletion:^{
                [g_condition lock];
                g_stopped = YES;
                [g_condition broadcast];
                [g_condition unlock];
            }];
            [g_condition lock];
            while (!g_stopped) {
                [g_condition waitUntilDate:[NSDate dateWithTimeIntervalSinceNow:5.0]];
            }
            [g_condition unlock];
            printf("NATIVE_FIXTURE_RESULT %s cases=%d evidence=E0-repeatability-only\n", code == 0 ? "ok" : "FAIL",
                   g_fixture_cases);
            fflush(stdout);
            exit(code);
        });
        dispatch_main();
    }
    return 2;
}
