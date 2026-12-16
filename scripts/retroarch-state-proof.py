#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
"""Qualify save and resume through a pinned, headless RetroArch slot."""

import argparse
import importlib.util
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path


def load_fixture_runner():
    path = Path(__file__).with_name("retroarch-fixture.py")
    spec = importlib.util.spec_from_file_location("duospool_retroarch_fixture", path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"cannot load shared fixture runner: {path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


fixture = load_fixture_runner()


def need(ok, message):
    if not ok:
        raise RuntimeError(message)


def save_and_resume(case, mode, content, retroarch, core, ffmpeg, ffprobe):
    # Save while the guest is neutral, then distinguish the diverged release
    # cue from the neutral state returned by RetroArch's real slot load.
    # Event frames follow RetroArch's test driver convention, where an event
    # takes effect when the frontend frame counter is greater than its value.
    keyboard = [
        {"frame": 12, "action": 1, "param_num": 283},
        {"frame": 14, "action": 2, "param_num": 283},
        {"frame": 58, "action": 1, "param_num": 285},
        {"frame": 60, "action": 2, "param_num": 285},
    ]
    joypad = [
        {"frame": 24, "action": 16, "param_num": 1},
        {"frame": 35, "action": 32, "param_num": 1},
        {"frame": 74, "action": 16, "param_num": 256},
        {"frame": 90, "action": 32, "param_num": 256},
    ]
    command, env = fixture.case_config(case, mode, retroarch, core, ffmpeg, ffprobe, joypad)
    (case / "keyboard.json").write_text(json.dumps(keyboard) + "\n", encoding="utf-8")
    log_path = case / "retroarch.log"
    try:
        with log_path.open("wb") as log:
            result = subprocess.run(
                command + ["--max-frames=105"] + fixture.record_args(case) + [str(content)],
                cwd=case, env=env, stdout=log, stderr=subprocess.STDOUT,
                timeout=30, check=False)
    except subprocess.TimeoutExpired as error:
        raise RuntimeError("RetroArch exceeded the 30-second slot proof limit") from error

    need(result.returncode == 0, f"RetroArch exited with status {result.returncode}")
    log = log_path.read_text(encoding="utf-8", errors="replace")
    fixture.verify_binding(log, mode)
    need("[State] Saving state" in log, "RetroArch did not invoke core serialization")
    need("[State] Loading state" in log, "RetroArch did not invoke core restoration")
    need("[Core] Reset." not in log, "RetroArch reset the core during the slot proof")
    need("Failed to load content" not in log, "RetroArch reported a failed content load")
    need("Failed to load state" not in log, "RetroArch reported a failed slot load")
    saved = re.search(r'\[State\] Saving state "([^"]+)", (\d+) bytes', log)
    loaded = re.search(r'\[State\] Loading state "([^"]+)", (\d+) bytes', log)
    need(saved is not None and loaded is not None, "frontend did not report state path and size")
    need(saved.groups() == loaded.groups(), "frontend saved and loaded different state slots")

    state_files = [path for path in (case / "states").rglob("*")
                   if path.is_file() and path.stat().st_size > 0]
    need(len(state_files) == 1, f"expected one populated state slot, found {len(state_files)}")
    need(Path(saved.group(1)).resolve(strict=True) == state_files[0].resolve(strict=True),
         "frontend state receipt does not identify the populated slot file")
    frames, _pcm, media = fixture.capture(case / "capture.mkv", ffmpeg, ffprobe, check_audio=False)
    need(media["frames"] == 105, f"capture expected 105 complete frames, got {media['frames']}")
    pixels = [fixture.pixel(frame) for frame in frames]
    neutral = fixture.CUES[0]
    pressed = fixture.CUES[1]
    released = fixture.CUES[2]

    before_save = next((i for i, value in enumerate(pixels[:24]) if value == neutral), None)
    initial_press = next((i for i, value in enumerate(pixels[:35]) if value == pressed), None)
    initial_release = (next((i for i in range(initial_press + 1, min(58, len(pixels)))
                            if pixels[i] == released), None) if initial_press is not None else None)
    resumed_neutral = (next((i for i in range(initial_release + 1, len(pixels))
                            if pixels[i] == neutral), None) if initial_release is not None else None)
    resumed_press = (next((i for i in range(resumed_neutral + 1, min(90, len(pixels)))
                           if pixels[i] == fixture.CUES[3]), None)
                     if resumed_neutral is not None else None)
    resumed_release = (next((i for i in range(resumed_press + 1, len(pixels))
                             if pixels[i] == released), None) if resumed_press is not None else None)
    need(before_save is not None, "guest did not show the neutral save path")
    need(initial_press is not None and initial_release is not None,
         "guest did not advance from the initial press to its release cue")
    need(resumed_neutral is not None and resumed_press is not None and resumed_release is not None,
         "guest did not return to neutral and honor the post-load input")
    need(before_save < initial_press < initial_release < resumed_neutral < resumed_press < resumed_release,
         "decoded cues are not in the expected save, advance, resume, input order")

    print(
        f"RETROARCH_STATE_SLOT mode={mode} file={state_files[0].name} "
        f"bytes={state_files[0].stat().st_size} frontend_state_bytes={saved.group(2)} "
        f"cue_frames={before_save + 1},{initial_press + 1},{initial_release + 1},"
        f"{resumed_neutral + 1},{resumed_press + 1},{resumed_release + 1} frames={media['frames']} "
        f"video_sha256={media['video_sha256']} pcm_sha256={media['pcm_sha256']}", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--retroarch", required=True)
    parser.add_argument("--core", required=True)
    parser.add_argument("--fixtures", required=True)
    parser.add_argument("--out", required=True)
    parser.add_argument("--mode", choices=("tg16", "pce"), default="tg16")
    args = parser.parse_args()
    try:
        retroarch = fixture.file_arg(args.retroarch, "RetroArch", executable=True)
        core = fixture.file_arg(args.core, "DuoSpool proof module")
        fixture_dir = Path(args.fixtures).expanduser().resolve(strict=True)
        requested_output = Path(args.out).expanduser()
        need(not requested_output.exists() and not requested_output.is_symlink(),
             f"output path must be fresh: {requested_output}")
        outputs = requested_output.resolve(strict=False)
        need(fixture_dir.is_dir(), f"fixture directory is missing: {fixture_dir}")
        need(outputs.parent.is_dir(), f"output parent is missing: {outputs.parent}")
        ffmpeg = fixture.file_arg(shutil.which("ffmpeg") or "", "ffmpeg", executable=True)
        ffprobe = fixture.file_arg(shutil.which("ffprobe") or "", "ffprobe", executable=True)
        version = fixture.tool_bytes([str(retroarch), "--version"], 5, "RetroArch version")
        need(re.search(rb"^Version: 1\.22\.2 \(Git 69a4f0e[0-9a-f]*\)", version, re.MULTILINE),
             "RetroArch does not report the pinned v1.22.2 build at 69a4f0e")
        print(f"RETROARCH_STATE_BINARY retroarch_sha256={fixture.digest(retroarch.read_bytes())} "
              f"core_sha256={fixture.digest(core.read_bytes())}", flush=True)
        content = fixture.checked_fixtures(fixture_dir)["consumer_io"]
        outputs.mkdir(exist_ok=False)
        case = outputs / "slot"
        save_and_resume(case, args.mode, content, retroarch, core, ffmpeg, ffprobe)
        print(f"RETROARCH_STATE_PROOF_PASS mode={args.mode} out={outputs}", flush=True)
        return 0
    except (RuntimeError, OSError, subprocess.SubprocessError) as error:
        print(f"RETROARCH_STATE_PROOF_FAIL {error}", file=sys.stderr, flush=True)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
