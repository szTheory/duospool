#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
"""Matched-scene E4 differential: capture, anchor, reduce to derived features, classify.

One logical event list (tests/reference/inputs/<scene>.toml) is rendered two ways and
run through one pinned RetroArch with one recorder, once per core. Each capture is
decoded to RGB24 frames and s16le stereo PCM, anchored on the first complete non-black
frame (or on the first sustained audio when the video has no complete non-black frame),
re-anchored at a scene change, and reduced to derived features (non-black fraction, a
32x30 luminance grid, RMS dBFS, DC mean, zero crossings and balance) over a 120-frame
window. A pure
classifier maps the feature deltas to exactly one token: `none`, one of the ten
pre-registered known divergences, or `unlisted` (a lead). No pixel, hash or frame index
is compared; no percentage or match rate is ever printed. Every line is E4 triage.

Modes:
  run (default)                    --scene NAME ... capture both cores and print a report
  --selftest classify --row FILE --expect CLASS
  --selftest config   --a FILE --b FILE
  --selftest align    --a FILE --b FILE --expect aligned|misaligned
  --selftest anchor   --seq FILE [--expect-anchor N] [--expect-scene N|none]
  --selftest audio-anchor --rate R --silent N --tone M --tail K [--dc D] --expect INDEX
  --selftest window   --anchor N --scene N|none --expect N
  --selftest audio-window --a RATE --b RATE --seconds S --rule native|fixed --expect ok|mismatch
  --selftest audio-slice --available N --start S --take T --expect ok|short
  --selftest balance  --l N --r N --expect DB
  --selftest frame-rate --rate TEXT --expect ok|mismatch
  --selftest grid     --a H --b H --expect same|differ
  --selftest paint    --seq FILE --expect white|black
  --selftest guard    --spec FILE --expect CODE
  --selftest vacuity  --a FILE --b FILE --audio-a N --audio-b N --expect CODE
  --selftest render   --events FILE --out DIR

exit: 0 complete report or a met --expect | 1 an --expect mismatch | 2 a refusal or a harness error
"""

import hashlib
import json
import math
import shutil
import struct
import subprocess
import sys
import tomllib
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.dont_write_bytecode = True  # keep scripts/lib free of __pycache__ (licence-check scans it)
sys.path.insert(0, str(HERE / "lib"))
import retroarch_capture as rc  # noqa: E402

# The pinned identities. The frontend short hash is the first eight hex of the pin;
# the Beetle short hash is the first seven, matching the recorded header contract.
FRONTEND_SHORT = "69a4f0ea"
BEETLE_COMMIT = "2e08e70fdb558ad865b738d48ffab5b03c4716e7"
BEETLE_SHORT = "2e08e70"
MCLK_PER_FRAME = 358995
WINDOW = 120
AUDIO_ONSET_SECONDS = 0.010
# A stereo sample counts as audio only above this magnitude, so the small DC offset the
# delivered streams carry is not mistaken for a tone. 768 sits above the observed DC floor
# (about 528) and below the scenes' tones, so the anchor still lands in the first frame.
AUDIO_ACTIVE_FLOOR = 768
COMMON_HEIGHT = 240  # the common active row space of both captures
EVIDENCE = "E4-triage-only"

DUOSPOOL_GEOMETRY = rc.Geometry(width=256, height=240, sample_rate=111862, frame_rate=59.826)
BEETLE_GEOMETRY = rc.Geometry(width=256, height=243, sample_rate=44100, frame_rate=59.826)

# The first-run probe scenes (plan 60-04). Each authored scene is a bootable probe whose
# painted field is a single derived feature: VCE entry 0 white when the read byte equals
# the expected file byte, black otherwise. The name is the report's ledger label, the
# class is the pre-registered divergence (never a lead). The 256K scene is the default
# 32-bank image; the 128K and 768K scenes are its size variants.
PROBE_SCENES = {
    "bank-probe-128k": ("128k", "mapper_above_file"),
    "bank-probe": ("256k", "mapper_above_file"),
    "bank-probe-768k": ("768k", "mapper_768k"),
}
# The io-probe scene: its fixture paints no field a capture can read, so the bit-6 value
# on each core carries its own provenance. DuoSpool's value is observed natively; the
# pinned Beetle source derives its value. Never present the citation as an observation.
IO_PROBE_SCENE = "io-probe"
IO_PROBE_ID = 33
IO_PROBE_CHECKS = 4

# The closed vocabulary: agreement, the ten pre-registered known divergences, and the
# explicit unlisted lead. Only `unlisted` is a triage lead.
KNOWN_CLASSES = [
    "mapper_512k", "mapper_768k", "mapper_above_file", "console_value",
    "frame_length", "audio_rate_synthesis", "recorded_geometry",
    "hires_blind_spot", "input_mapping", "header_handling",
]
VOCAB = ["none"] + KNOWN_CLASSES + ["unlisted"]

# The feature that reveals each known class, and the establishing source (research Pattern 4).
FEATURE_CLASS = {
    "bank_read_512k": "mapper_512k",        # src/core/mapper.c; beetle 0x80000 branch
    "bank_read_768k": "mapper_768k",        # src/core/mapper.c; beetle generic else
    "bank_read_above_file": "mapper_above_file",  # src/core/mapper.c; beetle generic else
    "console_value": "console_value",       # io-probe; beetle input.c never sets 0x40
    "frame_period": "frame_length",         # src/core/beam.c; beetle vdc.c
    "audio_rate": "audio_rate_synthesis",   # hosts/libretro/libretro.c; beetle libretro.c
    "recorded_geometry": "recorded_geometry",  # libretro.c base_height
    "active_width": "hires_blind_spot",     # hosts/libretro/libretro.c; beetle vdc.c
    "press_response": "input_mapping",      # hosts/libretro/libretro.c; beetle libretro.c
    "reset_vector": "header_handling",      # sweep-library; beetle libretro.c
}

# Per-feature tolerances. Known-class features are exact; the unlisted features are
# generous so a static agreeing scene reads `none` (measured: bg-basic agrees closely).
#
# Palette/colour decision (settled before the first comparison): the measured
# consumer-io colour difference (DuoSpool renders $0166 as (146,182,219), Beetle as
# (0,0,248)) is an `unlisted` triage lead, not a known class. bg-basic agrees closely,
# so it is not a systematic palette-LUT divergence and no source-level reason for the
# fixture-specific case is established. Promoting an unexplained difference to a known
# class would suppress a real potential divergence. `grid_mean_abs_delta` and
# `nonblack_fraction` are therefore unlisted features: only `unlisted` is a lead.
TOLERANCE = {
    "nonblack_fraction": 0.15,
    "grid_mean_abs_delta": 40.0,
    "rms_db": 6.0,
    "dc_mean": 50.0,
    "crossings": 0.5,
    "balance_db": 6.0,
    "bank_read_512k": 0.0,
    "bank_read_768k": 0.0,
    "bank_read_above_file": 0.0,
    "console_value": 0.0,
    "frame_period": 0.5,
    "audio_rate": 0.0,
    "recorded_geometry": 0.0,
    "active_width": 0.0,
    "press_response": 0.0,
    "reset_vector": 0.0,
}

# Logical button -> RetroPad physical id. DuoSpool maps I to B (id 0) and II to A (id 8);
# Beetle swaps them, so one logical event renders to opposite buttons per core.
PHYSICAL = {
    "duospool": {"i": 0, "ii": 8, "select": 2, "run": 3, "up": 4, "down": 5, "left": 6, "right": 7},
    "beetle": {"i": 8, "ii": 0, "select": 2, "run": 3, "up": 4, "down": 5, "left": 6, "right": 7},
}
DSIN_BUTTONS = {"i": "i", "ii": "ii", "select": "select", "run": "run",
                "up": "up", "down": "down", "left": "left", "right": "right"}


class Refusal(RuntimeError):
    pass


def emit(line):
    print(line, flush=True)


def refuse(reason):
    raise Refusal(reason)


def parse_kv(line):
    fields = {}
    for token in line.split():
        if "=" in token:
            key, value = token.split("=", 1)
            fields[key] = value
    return fields


# ---- event rendering (one logical event list, two renderings) ----

def load_events(path):
    record = tomllib.loads(Path(path).read_text(encoding="utf-8"))
    events = record.get("events", [])
    for event in events:
        if "frame" not in event or not isinstance(event["frame"], int):
            refuse("event_missing_frame")
        buttons = event.get("buttons", [])
        if not buttons:
            refuse("event_missing_buttons")
        for name in buttons:
            if name not in DSIN_BUTTONS:
                refuse("event_unknown_button")
        hold = event.get("hold", 1)
        if not isinstance(hold, int) or hold < 1:
            refuse("event_bad_hold")
    return record.get("scene", ""), events


def render_dsin(events):
    lines = ["duospool-input 1"]
    for event in events:
        at = event["frame"] * MCLK_PER_FRAME
        release = (event["frame"] + event.get("hold", 1)) * MCLK_PER_FRAME
        tokens = " ".join(DSIN_BUTTONS[name] for name in event["buttons"])
        lines.append(f"{at} 1 {tokens}")
        lines.append(f"{release} 1 none")
    lines.append("end")
    return "\n".join(lines) + "\n"


def render_joypad(events, core):
    table = PHYSICAL[core]
    rows = []
    for event in events:
        frame = event["frame"]
        release = frame + event.get("hold", 1)
        for name in event["buttons"]:
            physical = table[name]
            rows.append({"frame": frame, "action": 16, "param_num": physical})
            rows.append({"frame": release, "action": 32, "param_num": physical})
    return rows


# ---- anchor and features ----

def anchor_from_counts(counts):
    """Return (anchor, scene_change). Anchor is the first complete (maximum) non-black
    frame; a partial first frame cannot anchor, and an all-black capture has no anchor
    (-1). A material step after the anchor is reported as a scene change and re-anchors
    the comparison window (see window_start)."""
    if not counts:
        return -1, None
    maximum = max(counts)
    if maximum == 0:          # every frame is black: nothing to anchor on
        return -1, None
    anchor = next((i for i, c in enumerate(counts) if c == maximum), -1)
    scene_change = None
    for i in range(anchor + 1, len(counts)):
        previous = counts[i - 1]
        if previous > 0 and (counts[i] < previous * 0.6 or counts[i] > previous * 1.6):
            scene_change = i
            break
    return anchor, scene_change


def nonblack_rows(frame, geometry):
    width3 = geometry.width * 3
    rows = 0
    for y in range(geometry.height):
        if frame[y * width3:(y + 1) * width3].strip(b"\x00"):
            rows += 1
    return rows


def scene_kind(scene):
    """Classify a scene: a bootable bank probe, the io-probe, or the generic feature path."""
    if scene in PROBE_SCENES:
        return "probe"
    if scene == IO_PROBE_SCENE:
        return "io-probe"
    return "generic"


def paint_of(frames, geometry):
    """The painted field's outcome: white when the field is non-black, black otherwise.

    The probe paints one solid field and then holds it, so the outcome is read from the
    steady state (the median of the last frames), not the best frame over the capture.
    This matters on the pinned reference, whose VCE power-on palette sets entry 0 to
    white: its first frame is the default white before the guest paints black, so a
    max-over-frames rule would misread a black field as white. A white field (DuoSpool's
    mirrored file byte) is almost all non-black rows; a black field (the pinned
    reference's 0xFF above the file) has none.
    """
    counts = sorted(nonblack_rows(frame, geometry) for frame in frames[-8:])
    best = counts[len(counts) // 2] if counts else 0
    fraction = best / float(geometry.height)
    return ("white" if best > geometry.height // 2 else "black"), fraction


def frame_features(frame, geometry):
    """Return (non-black fraction, 30x32 luminance grid) for one RGB24 frame.

    Both captures are read in the same COMMON_HEIGHT-row active space: DuoSpool records
    exactly that many rows, and the pinned reference records three trailing rows, which
    are cropped. The recorded 240-vs-243 geometry difference therefore cannot move
    content across a 30-band boundary and contaminate the grid.
    """
    width = geometry.width
    active = min(geometry.height, COMMON_HEIGHT)
    view = memoryview(frame)
    nonblack = 0
    sums = [[0] * 32 for _ in range(30)]
    counts = [[0] * 32 for _ in range(30)]
    for y in range(active):
        band = (y * 30) // active
        base = y * width * 3
        for col in range(32):
            x0 = (col * width) // 32
            x1 = ((col + 1) * width) // 32
            total = 0
            for x in range(x0, x1):
                o = base + x * 3
                r, g, b = view[o], view[o + 1], view[o + 2]
                if r or g or b:
                    nonblack += 1
                total += (r * 299 + g * 587 + b * 114) // 1000
            sums[band][col] += total
            counts[band][col] += (x1 - x0)
    grid = [[(sums[r][c] // counts[r][c]) if counts[r][c] else 0 for c in range(32)]
            for r in range(30)]
    return nonblack / float(width * active), grid


def window_features(frames, geometry, start, window):
    """Return (mean 30x32 luminance grid, mean non-black fraction) over the window.

    A capture shorter than the anchored window is a typed refusal: two sides must
    compare over the same number of frames, never silently over different ones.
    """
    if start + window > len(frames):
        refuse(f"video_window_short need={start + window} have={len(frames)}")
    total = [[0.0] * 32 for _ in range(30)]
    fractions = []
    for frame in frames[start:start + window]:
        fraction, grid = frame_features(frame, geometry)
        fractions.append(fraction)
        for r in range(30):
            for c in range(32):
                total[r][c] += grid[r][c]
    count = len(fractions)
    if count == 0:
        return total, 0.0
    grid = [[total[r][c] / count for c in range(32)] for r in range(30)]
    return grid, sum(fractions) / count


def grid_delta(a, b):
    total = 0.0
    for r in range(30):
        for c in range(32):
            total += abs(a[r][c] - b[r][c])
    return total / (30 * 32)


def db(value):
    if value <= 0:
        return -120.0
    return max(-120.0, 20.0 * math.log10(value / 32768.0))


def side_metrics(values):
    n = len(values)
    if n == 0:
        return {"mean": 0.0, "rms_db": -120.0, "crossings": 0, "ac_rms": 0.0}
    mean = sum(values) / n
    raw = math.sqrt(sum(v * v for v in values) / n)
    ac = math.sqrt(sum((v - mean) ** 2 for v in values) / n)
    cross = sum(1 for i in range(1, n) if (values[i - 1] < 0) != (values[i] < 0))
    return {"mean": mean, "rms_db": db(raw), "crossings": cross, "ac_rms": ac}


def audio_window_samples(sample_rate, window_seconds):
    """The number of stereo samples that covers window_seconds at a native rate.

    The window is a duration, never a fixed sample count: each capture is decoded at
    its core's own native rate (DuoSpool 111862 Hz, Beetle 44100 Hz), so a fixed
    44,100-sample slice would cover 0.79 s on one side and 2.006 s on the other. The
    two sides must compare over the same duration, so the slice is rate-derived.
    """
    return max(1, int(window_seconds * sample_rate))


def audio_anchor(pcm, sample_rate):
    """Return the first sample index of sustained audible audio, or -1.

    A sample is active when either channel's magnitude reaches AUDIO_ACTIVE_FLOOR, so a
    small DC offset is not mistaken for audio. Sustained means a window of
    AUDIO_ONSET_SECONDS in which at least three quarters of the stereo samples are active;
    a single click does not anchor. This anchors a scene whose video has no complete
    non-black frame (a black field with a tone), so the comparison point is the first
    sustained audio.
    """
    run = max(1, int(sample_rate * AUDIO_ONSET_SECONDS))
    needed = max(1, (run * 3) // 4)
    active = [1 if abs(left) >= AUDIO_ACTIVE_FLOOR or abs(right) >= AUDIO_ACTIVE_FLOOR
              else 0 for left, right in struct.iter_unpack("<hh", pcm)]
    running = 0
    for i, flag in enumerate(active):
        running += flag
        if i >= run:
            running -= active[i - run]
        if i + 1 >= run and running >= needed:
            for j in range(i + 1 - run, i + 1):
                if active[j]:
                    return j
            return i + 1 - run
    return -1


def frame_of_sample(index, geometry):
    """The frame index that covers a sample index at the capture's native rate."""
    return max(0, int(index * geometry.frame_rate / geometry.sample_rate))


def window_start(anchor, scene_change):
    """The frame the comparison window starts at: a scene change re-anchors it."""
    return scene_change if scene_change is not None else anchor


def audio_start_sample(anchor_frame, geometry):
    """The capture sample where the anchored window starts, at the native rate."""
    return max(0, int(anchor_frame * geometry.sample_rate / geometry.frame_rate))


def refuse_short_slice(available, start, take):
    """A capture shorter than the anchored window is a typed refusal, never a short slice."""
    if start + take > available:
        refuse(f"audio_window_short need={start + take} have={available}")


def audio_features(pcm, geometry, window_seconds, anchor_frame=0):
    samples = [l for l, _r in struct.iter_unpack("<hh", pcm)]
    right = [r for _l, r in struct.iter_unpack("<hh", pcm)]
    start = audio_start_sample(anchor_frame, geometry)
    take = audio_window_samples(geometry.sample_rate, window_seconds)
    refuse_short_slice(len(samples), start, take)
    lm = side_metrics(samples[start:start + take])
    rm = side_metrics(right[start:start + take])
    # A one-sided signal is a full-scale imbalance, never a balanced 0.0: reporting 0.0
    # when one channel is silent would hide a core that outputs only one channel.
    if lm["ac_rms"] > 0 and rm["ac_rms"] > 0:
        balance = 20.0 * math.log10(lm["ac_rms"] / rm["ac_rms"])
    elif lm["ac_rms"] > 0:
        balance = 120.0
    elif rm["ac_rms"] > 0:
        balance = -120.0
    else:
        balance = 0.0
    return {"mean": (lm["mean"] + rm["mean"]) / 2.0,
            "rms_db": max(lm["rms_db"], rm["rms_db"]),
            "crossings": lm["crossings"] + rm["crossings"],
            "balance_db": balance,
            "start": start, "samples": take}


# ---- the pure classifier ----

def classify(features):
    """Map feature deltas to one token: none, one known class, or unlisted.

    A known class may be returned only when every divergent feature maps to that same
    class. A divergent feature with no known class makes the whole row `unlisted`, so a
    co-occurring known class can never absorb a genuine divergence.
    """
    divergent = []
    for name, (a, b) in features.items():
        if abs(a - b) > TOLERANCE.get(name, 0.0):
            divergent.append(name)
    if not divergent:
        return "none"
    classes = {FEATURE_CLASS.get(name) for name in divergent}
    if len(classes) == 1 and None not in classes:
        return classes.pop()
    return "unlisted"


def is_known(token):
    return 1 if token in KNOWN_CLASSES or token == "none" else 0


def parse_row(path):
    features = {}
    scene = ""
    for line in Path(path).read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        fields = parse_kv(line)
        if line.startswith("scene="):
            scene = fields.get("scene", "")
        elif line.startswith("feature="):
            name = fields.get("feature", "")
            if not name:
                refuse("row_missing_feature")
            a = float(fields.get("a", "0"))
            b = float(fields.get("b", "0"))
            features[name] = (a, b)
    if not features:
        refuse("row_empty")
    return scene, features


# ---- selftests ----

def expect_class(row_path, expected):
    if expected not in VOCAB:
        print("HARNESS_EMPTY_EXPECT --expect names no class", file=sys.stderr)
        return 2
    _scene, features = parse_row(row_path)
    token = classify(features)
    emit(f"CLASS={token} known={is_known(token)}")
    if token == expected:
        emit("EXPECT_OK")
        return 0
    emit(f"EXPECT_MISMATCH wanted {expected} got {token}")
    return 1


def parse_header(path):
    for line in Path(path).read_text(encoding="utf-8").splitlines():
        if line.startswith("REFDIFF "):
            return parse_kv(line)
    refuse("header_missing")


CONFIG_KEYS = ("console", "duospool", "beetle", "options")


def expect_config(a_path, b_path):
    a = parse_header(a_path)
    b = parse_header(b_path)
    for key in CONFIG_KEYS:
        if a.get(key) != b.get(key):
            emit(f"REFDIFF_REFUSED reason=binding_mismatch evidence={EVIDENCE}")
            return 2
    emit("EXPECT_OK")
    return 0


def parse_seq(path):
    counts = []
    for line in Path(path).read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#") or line.startswith("H="):
            continue
        counts.append(int(line))
    if not counts:
        refuse("seq_empty")
    return counts


def expect_audio_window(a_rate, b_rate, seconds, rule, expected):
    """Prove the audio slice compares over one duration at two native rates.

    rule=native slices each side by its own rate (the fix); rule=fixed reproduces the
    old bug (44,100 samples for both) so the control can go red. A result of `ok`
    means the two slice durations differ by at most one sample of the slower rate.
    """
    if rule == "fixed":
        a_samples = audio_window_samples(44100, seconds)
        b_samples = audio_window_samples(44100, seconds)
    else:
        a_samples = audio_window_samples(a_rate, seconds)
        b_samples = audio_window_samples(b_rate, seconds)
    a_seconds = a_samples / float(a_rate)
    b_seconds = b_samples / float(b_rate)
    tolerance = 1.0 / float(min(a_rate, b_rate))
    result = "ok" if abs(a_seconds - b_seconds) <= tolerance + 1e-9 else "mismatch"
    emit(f"AUDIO_WINDOW rule={rule} a_rate={a_rate} a_samples={a_samples} "
         f"a_seconds={a_seconds:.6f} b_rate={b_rate} b_samples={b_samples} "
         f"b_seconds={b_seconds:.6f} tolerance={tolerance:.9f} result={result}")
    if expected not in ("ok", "mismatch"):
        print("HARNESS_EMPTY_EXPECT --expect names no result", file=sys.stderr)
        return 2
    if result == expected:
        emit("EXPECT_OK")
        return 0
    emit(f"EXPECT_MISMATCH wanted {expected} got {result}")
    return 1


def expect_align(a_path, b_path, expected):
    a_anchor, _ = anchor_from_counts(parse_seq(a_path))
    b_anchor, _ = anchor_from_counts(parse_seq(b_path))
    delta = abs(a_anchor - b_anchor)
    result = "aligned" if delta <= 1 else "misaligned"
    emit(f"ALIGN delta={delta} tolerance=1 result={result}")
    if expected not in ("aligned", "misaligned"):
        print("HARNESS_EMPTY_EXPECT --expect names no result", file=sys.stderr)
        return 2
    if result == expected:
        emit("EXPECT_OK")
        return 0
    emit(f"EXPECT_MISMATCH wanted {expected} got {result}")
    return 1


def expect_anchor(seq_path, want_anchor, want_scene):
    anchor, scene_change = anchor_from_counts(parse_seq(seq_path))
    scene_text = "none" if scene_change is None else str(scene_change)
    emit(f"ANCHOR anchor={anchor} scene_change={scene_text}")
    if want_anchor is None and want_scene is None:
        emit("EXPECT_OK")
        return 0
    ok = True
    if want_anchor is not None and int(want_anchor) != anchor:
        ok = False
    if want_scene is not None:
        if want_scene == "none":
            ok = ok and scene_change is None
        else:
            ok = ok and scene_change is not None and int(want_scene) == scene_change
    if ok:
        emit("EXPECT_OK")
        return 0
    emit(f"EXPECT_MISMATCH wanted anchor={want_anchor} scene={want_scene} got anchor={anchor} scene={scene_text}")
    return 1


def vacuity_code(frames, nonblack_a, nonblack_b, audio_a, audio_b, same_module=False):
    """The one vacuity decision, shared by the guard selftest and the real run path.

    Vacuous means nothing to compare on either axis: an empty pair, or a pair that is
    black on both sides and silent on both sides. A visible/silent pair (`bg-basic`) is a
    valid video comparison and a black/audible pair is a valid audio comparison, so
    neither is vacuous. The run path calls this with the real counts before it prints any
    feature row.
    """
    if same_module:
        return "REFDIFF_SAME_MODULE"
    if frames == 0:
        return "REFDIFF_VACUOUS"
    if nonblack_a == 0 and nonblack_b == 0 and audio_a == 0 and audio_b == 0:
        return "REFDIFF_VACUOUS"
    return "ok"


def synth_pcm(silent, tone, tail, amplitude=1000, dc=0):
    """A stereo s16le buffer: a DC-prefixed silence, then a square tone, then silence."""
    pcm = bytearray()
    for _ in range(silent):
        pcm += struct.pack("<hh", dc, dc)
    for i in range(tone):
        value = amplitude if i % 2 == 0 else -amplitude
        pcm += struct.pack("<hh", value, value)
    for _ in range(tail):
        pcm += struct.pack("<hh", 0, 0)
    return bytes(pcm)


def expect_audio_anchor(rate, silent, tone, tail, expected, dc=0):
    index = audio_anchor(synth_pcm(silent, tone, tail, dc=dc), rate)
    emit(f"AUDIO_ANCHOR index={index}")
    if index == expected:
        emit("EXPECT_OK")
        return 0
    emit(f"EXPECT_MISMATCH wanted {expected} got {index}")
    return 1


def expect_window(anchor, scene, expected):
    start = window_start(anchor, scene)
    emit(f"WINDOW start={start}")
    if start == expected:
        emit("EXPECT_OK")
        return 0
    emit(f"EXPECT_MISMATCH wanted {expected} got {start}")
    return 1


def synth_stereo(left, right, count):
    """A stereo s16le square wave with independent left and right amplitudes."""
    pcm = bytearray()
    for i in range(count):
        sign = 1 if i % 2 == 0 else -1
        pcm += struct.pack("<hh", sign * left, sign * right)
    return bytes(pcm)


def expect_balance(left, right, expected):
    geometry = rc.Geometry(width=256, height=240, sample_rate=1000, frame_rate=60.0)
    metrics = audio_features(synth_stereo(left, right, 1000), geometry, 1.0, 0)
    emit(f"BALANCE value={metrics['balance_db']:.3f}")
    if abs(metrics["balance_db"] - expected) < 0.001:
        emit("EXPECT_OK")
        return 0
    emit(f"EXPECT_MISMATCH wanted {expected} got {metrics['balance_db']:.3f}")
    return 1


def expect_audio_slice(available, start, take, expected):
    try:
        refuse_short_slice(available, start, take)
        result = "ok"
    except Refusal:
        result = "short"
    emit(f"AUDIO_SLICE result={result} need={start + take} have={available}")
    if expected not in ("ok", "short"):
        print("HARNESS_EMPTY_EXPECT --expect names no result", file=sys.stderr)
        return 2
    if result == expected:
        emit("EXPECT_OK")
        return 0
    emit(f"EXPECT_MISMATCH wanted {expected} got {result}")
    return 1


def expect_frame_rate(rate_text, expected):
    """Prove the decoded frame-rate assertion goes both ways."""
    ok = rc.frame_rate_ok(rate_text, DUOSPOOL_GEOMETRY.frame_rate)
    result = "ok" if ok else "mismatch"
    emit(f"FRAME_RATE rate={rate_text} result={result}")
    if expected not in ("ok", "mismatch"):
        print("HARNESS_EMPTY_EXPECT --expect names no result", file=sys.stderr)
        return 2
    if result == expected:
        emit("EXPECT_OK")
        return 0
    emit(f"EXPECT_MISMATCH wanted {expected} got {result}")
    return 1


def synthetic_frame(width, height):
    """A vertical gradient in the common rows; any trailing recorded rows are white."""
    frame = bytearray(width * height * 3)
    for y in range(height):
        level = (y * 37) % 256 if y < COMMON_HEIGHT else 255
        base = y * width * 3
        for x in range(width):
            o = base + x * 3
            frame[o] = frame[o + 1] = frame[o + 2] = level
    return bytes(frame)


def expect_grid(height_a, height_b, expected):
    """Prove the same content at 240 and 243 recorded rows reads the same grid."""
    width = 256
    geometry_a = rc.Geometry(width=width, height=height_a, sample_rate=1, frame_rate=1.0)
    geometry_b = rc.Geometry(width=width, height=height_b, sample_rate=1, frame_rate=1.0)
    _fa, grid_a = frame_features(synthetic_frame(width, height_a), geometry_a)
    _fb, grid_b = frame_features(synthetic_frame(width, height_b), geometry_b)
    delta = grid_delta(grid_a, grid_b)
    result = "same" if delta <= 1e-9 else "differ"
    emit(f"GRID delta={delta:.6f} result={result}")
    if expected not in ("same", "differ"):
        print("HARNESS_EMPTY_EXPECT --expect names no result", file=sys.stderr)
        return 2
    if result == expected:
        emit("EXPECT_OK")
        return 0
    emit(f"EXPECT_MISMATCH wanted {expected} got {result}")
    return 1


def expect_paint(seq_path, expected):
    """Prove the steady-state paint read: the median of the last frames, not the max.

    The pinned reference's power-on palette sets entry 0 white, so a black field's first
    frame is white; a max-over-frames rule would misread it. The control feeds synthetic
    row-count sequences: a white first frame then black frames must read black.
    """
    counts = parse_seq(seq_path)
    geometry = rc.Geometry(width=256, height=240, sample_rate=1, frame_rate=1.0)
    row = b"\xff" * (geometry.width * 3)
    frames = []
    for count in counts:
        frame = bytearray(geometry.width * geometry.height * 3)
        for y in range(min(count, geometry.height)):
            base = y * geometry.width * 3
            frame[base:base + len(row)] = row
        frames.append(bytes(frame))
    paint, fraction = paint_of(frames, geometry)
    emit(f"PAINT outcome={paint} fraction={fraction:.6f}")
    if expected not in ("white", "black"):
        print("HARNESS_EMPTY_EXPECT --expect names no paint outcome", file=sys.stderr)
        return 2
    if paint == expected:
        emit("EXPECT_OK")
        return 0
    emit(f"EXPECT_MISMATCH wanted {expected} got {paint}")
    return 1


def guard_code(spec):
    return vacuity_code(
        int(spec.get("frames", "0")),
        int(spec.get("nonblack_a", "0")),
        int(spec.get("nonblack_b", "0")),
        int(spec.get("audio_a", "0")),
        int(spec.get("audio_b", "0")),
        same_module=spec.get("same_module", "no") == "yes")


def expect_guard(spec_path, expected):
    spec = {}
    for line in Path(spec_path).read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if line and not line.startswith("#"):
            fields = parse_kv(line)
            spec.update(fields)
    code = guard_code(spec)
    emit(f"GUARD {code}")
    if code == expected:
        emit("EXPECT_OK")
        return 0
    emit(f"EXPECT_MISMATCH wanted {expected} got {code}")
    return 1


def expect_vacuity(a_path, b_path, audio_a, audio_b, expected):
    """Exercise the vacuity decision the real run path calls, on synthetic frame counts.

    An all-black pair that is also silent, or an empty pair, is REFDIFF_VACUOUS; a
    visible/silent pair, a black/audible pair and a visible, audible pair are ok. The run
    path calls vacuity_code with the real counts before it prints anything, so this control
    covers the wired path, not only the guard function.
    """
    a = parse_seq(a_path)
    b = parse_seq(b_path)
    code = vacuity_code(min(len(a), len(b)), max(a, default=0), max(b, default=0),
                        audio_a, audio_b)
    emit(f"VACUITY {code}")
    if expected not in ("ok", "REFDIFF_VACUOUS", "REFDIFF_SAME_MODULE"):
        print("HARNESS_EMPTY_EXPECT --expect names no vacuity code", file=sys.stderr)
        return 2
    if code == expected:
        emit("EXPECT_OK")
        return 0
    emit(f"EXPECT_MISMATCH wanted {expected} got {code}")
    return 1


def render_mode(events_path, out_dir):
    _scene, events = load_events(events_path)
    out = Path(out_dir)
    out.mkdir(parents=True, exist_ok=True)
    (out / "events.dsin").write_text(render_dsin(events), encoding="utf-8")
    (out / "events.duospool.json").write_text(
        json.dumps(render_joypad(events, "duospool")) + "\n", encoding="utf-8")
    (out / "events.beetle.json").write_text(
        json.dumps(render_joypad(events, "beetle")) + "\n", encoding="utf-8")
    emit(f"RENDER events={len(events)} apply=frame quantization=mclk_per_frame={MCLK_PER_FRAME}")
    return 0


def selftest_main(argv):
    index = argv.index("--selftest")
    mode = argv[index + 1] if index + 1 < len(argv) else ""
    rest = argv[index + 2:]

    def opt(name):
        if name not in rest:
            return None
        position = rest.index(name)
        if position + 1 >= len(rest):
            refuse(f"option_missing_value_{name.lstrip('-')}")
        return rest[position + 1]

    try:
        if mode == "classify":
            row, want = opt("--row"), opt("--expect")
            if not row or want is None:
                print("HARNESS_EMPTY_EXPECT classify needs --row and --expect", file=sys.stderr)
                return 2
            return expect_class(row, want)
        if mode == "config":
            a, b = opt("--a"), opt("--b")
            if not a or not b:
                refuse("config_needs_two_headers")
            return expect_config(a, b)
        if mode == "align":
            a, b, want = opt("--a"), opt("--b"), opt("--expect")
            if not a or not b or want is None:
                print("HARNESS_EMPTY_EXPECT align needs --a --b --expect", file=sys.stderr)
                return 2
            return expect_align(a, b, want)
        if mode == "anchor":
            seq = opt("--seq")
            if not seq:
                refuse("anchor_needs_seq")
            return expect_anchor(seq, opt("--expect-anchor"), opt("--expect-scene"))
        if mode == "audio-anchor":
            rate, silent = opt("--rate"), opt("--silent")
            tone, tail, want = opt("--tone"), opt("--tail"), opt("--expect")
            dc = opt("--dc") or "0"
            if None in (rate, silent, tone, tail, want):
                print("HARNESS_EMPTY_EXPECT audio-anchor needs --rate --silent --tone --tail --expect",
                      file=sys.stderr)
                return 2
            return expect_audio_anchor(int(rate), int(silent), int(tone), int(tail), int(want),
                                       dc=int(dc))
        if mode == "window":
            anchor, scene, want = opt("--anchor"), opt("--scene"), opt("--expect")
            if anchor is None or scene is None or want is None:
                print("HARNESS_EMPTY_EXPECT window needs --anchor --scene --expect", file=sys.stderr)
                return 2
            scene_change = None if scene == "none" else int(scene)
            return expect_window(int(anchor), scene_change, int(want))
        if mode == "balance":
            left, right, want = opt("--l"), opt("--r"), opt("--expect")
            if left is None or right is None or want is None:
                print("HARNESS_EMPTY_EXPECT balance needs --l --r --expect", file=sys.stderr)
                return 2
            return expect_balance(int(left), int(right), float(want))
        if mode == "audio-slice":
            available, start = opt("--available"), opt("--start")
            take, want = opt("--take"), opt("--expect")
            if None in (available, start, take, want):
                print("HARNESS_EMPTY_EXPECT audio-slice needs --available --start --take --expect",
                      file=sys.stderr)
                return 2
            return expect_audio_slice(int(available), int(start), int(take), want)
        if mode == "frame-rate":
            rate, want = opt("--rate"), opt("--expect")
            if rate is None or want is None:
                print("HARNESS_EMPTY_EXPECT frame-rate needs --rate --expect", file=sys.stderr)
                return 2
            return expect_frame_rate(rate, want)
        if mode == "grid":
            a, b, want = opt("--a"), opt("--b"), opt("--expect")
            if a is None or b is None or want is None:
                print("HARNESS_EMPTY_EXPECT grid needs --a --b --expect", file=sys.stderr)
                return 2
            return expect_grid(int(a), int(b), want)
        if mode == "paint":
            seq, want = opt("--seq"), opt("--expect")
            if seq is None or want is None:
                print("HARNESS_EMPTY_EXPECT paint needs --seq --expect", file=sys.stderr)
                return 2
            return expect_paint(seq, want)
        if mode == "audio-window":
            a_rate, b_rate = opt("--a"), opt("--b")
            seconds, rule, want = opt("--seconds"), opt("--rule"), opt("--expect")
            if not a_rate or not b_rate or not seconds or not rule or want is None:
                print("HARNESS_EMPTY_EXPECT audio-window needs --a --b --seconds --rule --expect",
                      file=sys.stderr)
                return 2
            return expect_audio_window(int(a_rate), int(b_rate), float(seconds), rule, want)
        if mode == "guard":
            spec, want = opt("--spec"), opt("--expect")
            if not spec or want is None:
                print("HARNESS_EMPTY_EXPECT guard needs --spec --expect", file=sys.stderr)
                return 2
            return expect_guard(spec, want)
        if mode == "vacuity":
            a, b = opt("--a"), opt("--b")
            audio_a, audio_b, want = opt("--audio-a"), opt("--audio-b"), opt("--expect")
            if not a or not b or audio_a is None or audio_b is None or want is None:
                print("HARNESS_EMPTY_EXPECT vacuity needs --a --b --audio-a --audio-b --expect",
                      file=sys.stderr)
                return 2
            return expect_vacuity(a, b, int(audio_a), int(audio_b), want)
        if mode == "render":
            events, out = opt("--events"), opt("--out")
            if not events or not out:
                refuse("render_needs_events_and_out")
            return render_mode(events, out)
        print(f"HARNESS_ERROR unknown --selftest mode: {mode}", file=sys.stderr)
        return 2
    except (Refusal, rc.CaptureError, OSError, ValueError, IndexError, KeyError) as error:
        print(f"REFDIFF_REFUSED reason={error} evidence={EVIDENCE}", file=sys.stderr)
        return 2


# ---- report lint ----

def lint_report(text):
    """Run the closed-vocabulary linter over the assembled report before printing it.

    Task 3 supplies scripts/lib/reference-diff-lint.awk. Until it exists this falls back
    to the one rule the tracer must already hold: no percent sign on any report line.
    """
    linter = HERE / "lib" / "reference-diff-lint.awk"
    if linter.is_file():
        result = subprocess.run(["awk", "-f", str(linter)], input=text.encode(),
                                capture_output=True, check=False)
        if result.returncode != 0:
            return result.stdout.decode(errors="replace") + result.stderr.decode(errors="replace")
        return ""
    for line in text.splitlines():
        if "%" in line:
            return "REFDIFF_PERCENTAGE\n"
    return ""


# ---- the real run ----

def git_commit(root):
    try:
        out = subprocess.run(["git", "-C", str(root), "rev-parse", "HEAD"],
                             capture_output=True, check=False)
        text = out.stdout.decode().strip()
        if out.returncode == 0 and len(text) == 40:
            return text
    except OSError:
        pass
    return "0" * 40


def option_text(core_options):
    tokens = []
    for key in sorted(core_options):
        value = str(core_options[key]).replace(" ", "_").replace("/", "_").replace('"', "")
        tokens.append(f"{key}={value}")
    tokens.append("beetle=default")
    return tokens


def int_arg(args, key, default):
    """Read an integer CLI argument, or refuse with a typed reason."""
    try:
        return int(args.get(key, default))
    except (TypeError, ValueError):
        refuse(f"{key}_not_integer")


def run_main(argv):
    args = {}
    i = 0
    while i < len(argv):
        token = argv[i]
        if token.startswith("--"):
            key = token[2:]
            value = argv[i + 1] if i + 1 < len(argv) else ""
            args[key] = value
            i += 2
        else:
            i += 1
    root = HERE.parent
    scene = args.get("scene", "bg-basic")
    console = args.get("console", "tg16")
    window = int_arg(args, "window", str(WINDOW))
    # The capture must hold the anchor plus the whole comparison window on both sides.
    # 150 frames leaves margin for an anchor up to about 28 frames at the 120-frame window.
    max_frames = int_arg(args, "max-frames", "150")
    for key in ("retroarch", "duospool-core", "beetle-core", "runner"):
        if not args.get(key):
            refuse(f"missing_{key}")
    out = Path(args.get("out", "")).expanduser().resolve()
    fixtures = Path(args.get("fixtures", "")).expanduser().resolve()
    retroarch = rc.file_arg(args["retroarch"], "RetroArch", executable=True)
    duospool_core = rc.file_arg(args["duospool-core"], "DuoSpool core")
    beetle_core = rc.file_arg(args["beetle-core"], "Beetle core")
    runner = rc.file_arg(args["runner"], "native runner", executable=True)
    ffmpeg = rc.file_arg(shutil.which("ffmpeg") or "", "ffmpeg", executable=True)
    ffprobe = rc.file_arg(shutil.which("ffprobe") or "", "ffprobe", executable=True)
    duospool_commit = args.get("duospool-commit") or git_commit(root)

    events_path = root / "tests" / "reference" / "inputs" / f"{scene}.toml"
    _scene_name, events = load_events(events_path)
    content = fixtures / f"{scene}.pce"
    # --content is the private on-demand override (owner content, never committed): the scene's
    # event list stays the committed generic one, only the ROM path comes from the caller.
    if args.get("content"):
        content = Path(args["content"]).expanduser().resolve()
    rc.need(content.is_file(), f"fixture for scene {scene} is missing: {content.name}")

    # the pinned identities must match before any feature row is printed
    if console != "tg16":
        refuse("console_value")
    if duospool_commit == "0" * 40:
        refuse("duospool_commit")
    core_options = {"duospool_console": "TurboGrafx-16"}
    if args.get("beetle-commit", BEETLE_COMMIT) != BEETLE_COMMIT:
        refuse("beetle_commit")

    out.mkdir(parents=False, exist_ok=True)
    cores = out / "cores"
    info = out / "info"
    cores.mkdir()
    info.mkdir()
    duo_so = cores / "duospool_libretro.so"
    beetle_so = cores / "mednafen_pce_fast_libretro.so"
    shutil.copyfile(duospool_core, duo_so)
    shutil.copyfile(beetle_core, beetle_so)
    beetle_info = args.get("info")
    if beetle_info:
        shutil.copyfile(rc.file_arg(beetle_info, "Beetle .info"), info / "mednafen_pce_fast_libretro.info")

    # one logical event list, rendered two ways
    duo_controller = render_joypad(events, "duospool")
    beetle_controller = render_joypad(events, "beetle")

    duo_log = rc.run_record(out / "duospool", core_options, content, max_frames,
                            retroarch, duo_so, ffmpeg, ffprobe, duo_controller, info_dir=info)
    rc.verify_binding(duo_log, "turbografx16", "0")
    duo_frames, duo_pcm, duo_details = rc.capture(out / "duospool" / "capture.mkv",
                                                  ffmpeg, ffprobe, DUOSPOOL_GEOMETRY)
    beetle_log = rc.run_record(out / "beetle", {}, content, max_frames,
                               retroarch, beetle_so, ffmpeg, ffprobe, beetle_controller,
                               info_dir=info)
    beetle_frames, beetle_pcm, beetle_details = rc.capture(out / "beetle" / "capture.mkv",
                                                           ffmpeg, ffprobe, BEETLE_GEOMETRY)
    # a Beetle side asserts the decoded geometry and rate (capture already did) and the
    # core binary SHA-256 against the pin.
    beetle_binary = rc.digest(beetle_so.read_bytes())

    kind = scene_kind(scene)

    options = option_text(core_options)
    options_digest = hashlib.sha256("\n".join(options).encode()).hexdigest()[:16]

    lines = []
    lines.append(
        f"REFDIFF format=1 frontend=retroarch@{FRONTEND_SHORT} duospool={duospool_commit} "
        f"beetle={BEETLE_SHORT} console={console} recorder=ffv1/pcm_s16le/matroska "
        f"options={options_digest} window={window} evidence={EVIDENCE}")
    lines.append(f"REFDIFF_OPTIONS {' '.join(options)} evidence={EVIDENCE}")
    lines.append(
        f"REFDIFF_BINARY duospool={rc.digest(duo_so.read_bytes())} beetle={beetle_binary} "
        f"evidence={EVIDENCE}")
    lines.append(f"REFDIFF_SCENE scene={scene} kind={kind} evidence={EVIDENCE}")
    lines.append(
        f"REFDIFF_INPUT events={len(events)} apply=frame "
        f"quantization=mclk_per_frame={MCLK_PER_FRAME} evidence={EVIDENCE}")

    until = window * MCLK_PER_FRAME
    native_dir = out / "native"
    native_dir.mkdir()
    frontend_mclk = duo_details["frames"] * MCLK_PER_FRAME

    if kind == "probe":
        # The bootable bank probe: one painted field, read from both captures. The
        # divergence is pre-registered, so the class is fixed by the scene, never a lead.
        name, token = PROBE_SCENES[scene]
        run_native(runner, content, until, native_dir)
        native_mclk = read_native_mclk(native_dir / "out" / "time.txt")
        lines.append(
            f"REFDIFF_NATIVE native_mclk={native_mclk} frontend_mclk={frontend_mclk} "
            f"delta_mclk={abs(native_mclk - frontend_mclk)} evidence={EVIDENCE}")
        duo_paint, duo_fraction = paint_of(duo_frames, DUOSPOOL_GEOMETRY)
        beetle_paint, beetle_fraction = paint_of(beetle_frames, BEETLE_GEOMETRY)
        lines.append(
            f"REFDIFF_LEDGER name={name} duo_paint={duo_paint} beet_paint={beetle_paint} "
            f"duo_fraction={duo_fraction:.6f} beet_fraction={beetle_fraction:.6f} "
            f"evidence={EVIDENCE}")
        rc.need(duo_paint == "white" and beetle_paint == "black",
                f"the {name} probe did not confirm the divergence "
                f"(DuoSpool {duo_paint}, Beetle {beetle_paint})")
    elif kind == "io-probe":
        # The fixture paints no field a capture can read, so each bit-6 value carries
        # its own provenance: DuoSpool's is observed natively, Beetle's is source-derived
        # from the pinned input.c. The row never claims a Beetle capture observation.
        native_mclk = run_native_io_probe(runner, content, native_dir)
        lines.append(
            f"REFDIFF_NATIVE native_mclk={native_mclk} frontend_mclk={frontend_mclk} "
            f"delta_mclk={abs(native_mclk - frontend_mclk)} evidence={EVIDENCE}")
        lines.append(
            f"REFDIFF_IO_PROBE duo_bit6=0 duo_source=observed-native "
            f"beet_bit6=0 beet_source=source-derived evidence={EVIDENCE}")
        token = "none"
    else:
        duo_counts = [nonblack_rows(f, DUOSPOOL_GEOMETRY) for f in duo_frames]
        beetle_counts = [nonblack_rows(f, BEETLE_GEOMETRY) for f in beetle_frames]
        frames_compared = min(len(duo_frames), len(beetle_frames))
        # The vacuity guard runs on the real counts before any feature row is printed.
        # This first call uses a placeholder audio count, so it can decide only the empty
        # case; the black/silent decision needs the audio and is made after the anchor
        # attempt below.
        guard = vacuity_code(frames_compared, max(duo_counts, default=0),
                             max(beetle_counts, default=0), 1, 1)
        if guard != "ok":
            emit(f"{guard} scene={scene} evidence={EVIDENCE}")
            return 2
        duo_anchor, duo_scene = anchor_from_counts(duo_counts)
        beetle_anchor, beetle_scene = anchor_from_counts(beetle_counts)
        # The anchor is the first complete non-black frame, or the first sustained audio
        # when either video has no complete non-black frame (a black field with a tone).
        # The audio anchor is applied to both captures, so a black/visible pair still
        # shares one comparison point.
        anchored = "video"
        duo_onset = beetle_onset = -1
        if duo_anchor < 0 or beetle_anchor < 0:
            duo_onset = audio_anchor(duo_pcm, DUOSPOOL_GEOMETRY.sample_rate)
            beetle_onset = audio_anchor(beetle_pcm, BEETLE_GEOMETRY.sample_rate)
            if duo_onset >= 0 and beetle_onset >= 0:
                duo_anchor = frame_of_sample(duo_onset, DUOSPOOL_GEOMETRY)
                beetle_anchor = frame_of_sample(beetle_onset, BEETLE_GEOMETRY)
                duo_scene = beetle_scene = None
                anchored = "audio"
        # Nothing on either axis is the vacuous case: no complete non-black frame and no
        # sustained audio on either side. A visible/silent pair (`bg-basic`) is a valid
        # video comparison and a black/audible pair is a valid audio one, so neither is
        # refused here.
        if duo_anchor < 0 and beetle_anchor < 0 and duo_onset < 0 and beetle_onset < 0:
            emit(f"REFDIFF_VACUOUS scene={scene} evidence={EVIDENCE}")
            return 2
        # --fixed-start N is the on-demand press-anchored mode: both captures were recorded
        # with the same event list and frame counter, so a fixed window is compared even
        # when boot timing differs by more than the +/-1 anchor tolerance. It is a triage
        # aid for a scene whose common point is the injected press, not the first frame.
        if args.get("fixed-start"):
            fixed = int_arg(args, "fixed-start", "0")
            rc.need(fixed >= 0, "fixed_start_negative")
            duo_start = fixed
            beetle_start = fixed
        else:
            rc.need(duo_anchor >= 0 and beetle_anchor >= 0,
                    "one capture has an anchor the other lacks (no common comparison point)")
            rc.need(abs(duo_anchor - beetle_anchor) <= 1,
                    f"anchors differ by more than one frame ({duo_anchor} vs {beetle_anchor})")
            # A material step after the anchor re-anchors the window; the detected scene
            # change is used as the window start, never left as an unused value.
            duo_start = window_start(duo_anchor, duo_scene)
            beetle_start = window_start(beetle_anchor, beetle_scene)
            rc.need(abs(duo_start - beetle_start) <= 1,
                    f"window starts differ by more than one frame ({duo_start} vs {beetle_start})")

        duo_grid, duo_fraction = window_features(duo_frames, DUOSPOOL_GEOMETRY, duo_start, window)
        beetle_grid, beetle_fraction = window_features(beetle_frames, BEETLE_GEOMETRY,
                                                       beetle_start, window)
        grid_d = grid_delta(duo_grid, beetle_grid)

        # The audio window is a duration, sliced by each capture's own native rate, so the
        # two sides compare over the same interval (the 44,100-sample bug is fixed here),
        # and it starts at the window start's time, not at capture sample 0. The duration
        # comes from each capture's own frame rate, asserted against the decode.
        duo_seconds = window / DUOSPOOL_GEOMETRY.frame_rate
        beetle_seconds = window / BEETLE_GEOMETRY.frame_rate
        duo_audio = audio_features(duo_pcm, DUOSPOOL_GEOMETRY, duo_seconds, duo_start)
        beetle_audio = audio_features(beetle_pcm, BEETLE_GEOMETRY, beetle_seconds, beetle_start)
        slower_rate = min(DUOSPOOL_GEOMETRY.sample_rate, BEETLE_GEOMETRY.sample_rate)
        rc.need(abs(duo_audio["samples"] / DUOSPOOL_GEOMETRY.sample_rate
                    - beetle_audio["samples"] / BEETLE_GEOMETRY.sample_rate)
                <= 1.0 / slower_rate,
                "the two audio windows cover different durations")

        # Defense in depth: the primary vacuous decision was made after the audio-anchor
        # attempt. With the corrected rule this second call can fire only when both videos
        # are black and both audio windows carry no crossing at all; a visible/silent pair
        # stays a valid video comparison.
        guard = vacuity_code(frames_compared, max(duo_counts, default=0),
                             max(beetle_counts, default=0),
                             duo_audio["crossings"], beetle_audio["crossings"])
        if guard != "ok":
            emit(f"{guard} scene={scene} evidence={EVIDENCE}")
            return 2

        duo_scene_text = "none" if duo_scene is None else str(duo_scene)
        beetle_scene_text = "none" if beetle_scene is None else str(beetle_scene)
        lines.append(
            f"REFDIFF_WINDOW scene={scene} anchored={anchored} window={window} "
            f"start_a={duo_start} start_b={beetle_start} "
            f"scene_a={duo_scene_text} scene_b={beetle_scene_text} "
            f"common_rows={COMMON_HEIGHT} bands=30 evidence={EVIDENCE}")

        features = {
            "nonblack_fraction": (duo_fraction, beetle_fraction),
            "grid_mean_abs_delta": (0.0, grid_d),
            "rms_db": (duo_audio["rms_db"], beetle_audio["rms_db"]),
            "dc_mean": (duo_audio["mean"], beetle_audio["mean"]),
            "crossings": (float(duo_audio["crossings"]), float(beetle_audio["crossings"])),
            "balance_db": (duo_audio["balance_db"], beetle_audio["balance_db"]),
        }
        token = classify(features)

        # native runner: exact machine time, its own line, never folded into a core comparison
        run_native(runner, content, until, native_dir)
        native_mclk = read_native_mclk(native_dir / "out" / "time.txt")
        lines.append(
            f"REFDIFF_NATIVE native_mclk={native_mclk} frontend_mclk={frontend_mclk} "
            f"delta_mclk={abs(native_mclk - frontend_mclk)} evidence={EVIDENCE}")
        for name, (a, b) in features.items():
            lines.append(
                f"REFDIFF_FEATURE scene={scene} name={name} a={a:.6f} b={b:.6f} "
                f"delta={abs(a - b):.6f} tolerance={TOLERANCE.get(name, 0.0):.6f} "
                f"evidence={EVIDENCE}")
        for side, metrics in (("a", duo_audio), ("b", beetle_audio)):
            lines.append(
                f"REFDIFF_AUDIO side={side} start={metrics['start']} "
                f"samples={metrics['samples']} rms_db={metrics['rms_db']:.3f} "
                f"dc={metrics['mean']:.3f} crossings={metrics['crossings']} "
                f"balance_db={metrics['balance_db']:.3f} evidence={EVIDENCE}")

    lines.append(f"REFDIFF_CLASS class={token} known={is_known(token)} evidence={EVIDENCE}")
    lines.append(f"REFDIFF_COMPLETE classes=1 known={is_known(token)} evidence={EVIDENCE}")

    report = "\n".join(lines) + "\n"
    problems = lint_report(report)
    if problems:
        print(problems, file=sys.stderr, end="")
        print(f"REFDIFF_REFUSED reason=report_lint evidence={EVIDENCE}")
        return 2
    sys.stdout.write(report)
    return 0


def run_native(runner, content, until, out):
    binds = ["io_1000_d6_value=0", "io_1000_d7_value=1", "lines_per_frame=263",
             "psg_tick_divisor=6", "powerup_policy=zero", "content_byte_order=pce",
             "content_copier_header=refuse"]
    command = [str(runner), "--rom", str(content), "--profile", "pce-hucard-2btn:1",
               "--mapper", "plain", "--byte-order", "pce", "--header", "none"]
    for bind in binds:
        command += ["--bind", bind]
    command += ["--until-mclk", str(until), "--verdict", "none", "--expect", "time",
                "--out", str(out / "out")]
    env = {"HOME": str(out), "TMPDIR": str(out), "PATH": "/usr/bin:/bin"}
    result = subprocess.run(command, cwd=out, env=env, capture_output=True, timeout=120,
                            check=False)
    rc.need(result.returncode == 0,
            f"native runner exited {result.returncode}: "
            f"{result.stdout.decode(errors='replace')[-400:]}")


def run_native_io_probe(runner, content, out):
    """Run the io-probe through the native runner and confirm the bit-6-clear path.

    The fixture paints no field a capture can read. The native runner judges its DSV1
    block (id 33, four checks), whose check 1 is the masked bit-6 observe row. The CLI
    does not print the observed byte, so the value is confirmed two ways that are both
    native observations: the complete DSV1 block passes, and the native video artifact
    shows the bit-6-clear path (which programs HSR/HDR, so the display is wide and
    non-black; the bit-6-set path leaves it absent). The required gate case
    io_probe_d6_0 pins the observed byte to 0.
    """
    binds = ["io_1000_d6_value=0", "io_1000_d7_value=1", "lines_per_frame=263",
             "psg_tick_divisor=6", "powerup_policy=zero", "content_byte_order=pce",
             "content_copier_header=refuse"]
    command = [str(runner), "--rom", str(content), "--profile", "pce-hucard-2btn:1",
               "--mapper", "plain", "--byte-order", "pce", "--header", "none"]
    for bind in binds:
        command += ["--bind", bind]
    command += ["--until-mclk", str(2 * 1000 * 1000),
                "--verdict", f"dsv1:{IO_PROBE_ID}:{IO_PROBE_CHECKS}", "--stop-on-verdict",
                "--expect", "time,video", "--out", str(out / "out")]
    env = {"HOME": str(out), "TMPDIR": str(out), "PATH": "/usr/bin:/bin"}
    result = subprocess.run(command, cwd=out, env=env, capture_output=True, timeout=120,
                            check=False)
    text = result.stdout.decode(errors="replace")
    rc.need(result.returncode == 0 and "outcome=pass reason=dsv1_done_all_pass" in text,
            f"the native io-probe DSV1 block did not pass: {text[-400:]}")
    summary = subprocess.run([str(runner), "--summary", str(out / "out")],
                             capture_output=True, timeout=60, check=False)
    stext = summary.stdout.decode(errors="replace")
    rc.need(summary.returncode == 0 and "VIDEO_FIRST_NONBLACK frame=" in stext,
            "the native io-probe video artifact did not show the bit-6-clear path")
    return read_native_mclk(out / "out" / "time.txt")


def read_native_mclk(time_path):
    text = Path(time_path).read_text(encoding="utf-8")
    for line in text.splitlines():
        if line.startswith("machine_time = "):
            return int(line.split("=", 1)[1].strip())
    refuse("native_time_missing")


def main(argv):
    try:
        if "--selftest" in argv:
            return selftest_main(argv)
        return run_main(argv)
    except Refusal as error:
        print(f"REFDIFF_REFUSED reason={error} evidence={EVIDENCE}")
        return 2
    except (ValueError, IndexError, KeyError) as error:
        print(f"REFDIFF_REFUSED reason=bad_argument detail={error} evidence={EVIDENCE}")
        return 2
    except (rc.CaptureError, OSError, subprocess.SubprocessError) as error:
        print(f"HARNESS_ERROR {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
