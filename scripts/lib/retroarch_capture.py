#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
"""Parameterized capture helpers for the E4 reference differential (plan 60-01).

This module is a parameterized extraction of the v1.18/v1.19 proof helpers in
scripts/retroarch-fixture.py (same authors, Apache-2.0). The three hard-coded
DuoSpool facts in that file are lifted into a Geometry argument, so one recorder
can capture either core:

    WIDTH, HEIGHT, SAMPLE_RATE, FRAME_RATE = 256, 240, 111862, 59.826

A DuoSpool side asserts the effective binding log line; a Beetle side asserts the
decoded capture geometry, rate and the core binary SHA-256 instead (verify_binding
below is the DuoSpool half only). No RetroArch or Beetle code is copied, linked or
vendored: both are built and run as external processes.
"""

import hashlib
import json
import os
import re
import struct
import subprocess
from dataclasses import dataclass
from pathlib import Path


class CaptureError(RuntimeError):
    pass


def need(ok, message):
    if not ok:
        raise CaptureError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


@dataclass(frozen=True)
class Geometry:
    """The recorded geometry and audio rate of one core's capture."""

    width: int
    height: int
    sample_rate: int
    frame_rate: float

    @property
    def frame_bytes(self):
        return self.width * self.height * 3


# The pad identification event the v1.18 proof sends before the scripted buttons.
INPUTS = [{"frame": 0, "action": 1, "param_num": 0,
           "param_str": "(0001:0002) DuoSpool Test Pad"}]


def file_arg(value, label, executable=False):
    path = Path(value).expanduser().resolve(strict=True)
    need(path.is_file(), f"{label} is not a file: {path}")
    if executable:
        need(os.access(path, os.X_OK), f"{label} is not executable: {path}")
    return path


def case_config(case, core_options, retroarch, core, ffmpeg, ffprobe, controller,
                commands=False, info_dir=None):
    """Write one isolated case directory and return (command, env).

    core_options is a dict of effective option values written to core-options.cfg
    (an empty dict leaves the core at its defaults). controller is the list of
    joypad events appended after the pad identification event. When info_dir is
    given, the core directory and the .info directory are pinned in the config so
    RetroArch reads the intended metadata.
    """
    case.mkdir(parents=False, exist_ok=False)
    (case / "home").mkdir()
    for name in ("config", "data", "cache", "tmp", "saves", "states", "autoconfig"):
        (case / name).mkdir()
    option = case / "core-options.cfg"
    option.write_text(
        "".join(f'{key} = "{value}"\n' for key, value in core_options.items()),
        encoding="utf-8")
    joypad = case / "joypad.json"
    joypad.write_text(json.dumps([*INPUTS, *controller]) + "\n", encoding="utf-8")
    keyboard = case / "keyboard.json"
    keyboard.write_text('[{"frame":10000,"action":1,"param_num":0}]\n', encoding="utf-8")
    settings = {
        "video_driver": "sdl2", "menu_driver": "rgui", "audio_driver": "sdl2",
        "input_driver": "test", "input_joypad_driver": "test",
        "test_input_file_joypad": joypad, "test_input_file_general": keyboard,
        "gamemode_enable": "false", "input_player1_b_btn": 0, "input_player1_a_btn": 8,
        "input_player1_right_btn": 7, "input_player1_joypad_index": 0,
        "input_autodetect_enable": "false", "joypad_autoconfig_dir": case / "autoconfig",
        "core_options_path": option, "savefile_directory": case / "saves",
        "savestate_directory": case / "states", "input_remapping_directory": case / "config",
        "config_save_on_exit": "false", "core_options_save_on_exit": "false",
        "content_history_enable": "false", "auto_overrides_enable": "false",
        "auto_remaps_enable": "false", "auto_shaders_enable": "false",
        "network_cmd_enable": "false", "network_remote_enable": "false",
        "stdin_cmd_enable": "true" if commands else "false", "quit_on_close_content": 0,
        "quit_press_twice": "false", "pause_nonactive": "false", "video_gpu_record": "false",
        "core_info_cache_enable": "false",
    }
    if info_dir is not None:
        settings["libretro_directory"] = core.parent
        settings["libretro_info_path"] = info_dir
    config = case / "retroarch.cfg"
    config.write_text("".join(f'{k} = "{v}"\n' for k, v in settings.items()),
                      encoding="utf-8")
    env = {
        "PATH": f"{ffmpeg.parent}:{ffprobe.parent}:/usr/bin:/bin", "LC_ALL": "C",
        "SDL_VIDEODRIVER": "dummy", "SDL_AUDIODRIVER": "dummy", "SDL_RENDER_DRIVER": "software",
        "HOME": str(case / "home"), "XDG_CONFIG_HOME": str(case / "config"),
        "XDG_CACHE_HOME": str(case / "cache"), "XDG_DATA_HOME": str(case / "data"),
        "TMPDIR": str(case / "tmp"),
    }
    return [str(retroarch), "--config", str(config), "--verbose", "-L", str(core)], env


def record_args(case):
    """The one recorder for both cores: lossless video, signed-16 PCM, Matroska.

    sample_rate is deliberately unset so each core's native rate is preserved.
    """
    record_config = case / "record.cfg"
    record_config.write_text(
        'vcodec = "ffv1"\nacodec = "pcm_s16le"\nformat = "matroska"\npix_fmt = "bgr0"\n',
        encoding="utf-8")
    return ["--record", str(case / "capture.mkv"), "--recordconfig", str(record_config)]


def run_record(case, core_options, content, frames, retroarch, core, ffmpeg, ffprobe,
               controller, info_dir=None):
    """Run one bounded capture and return the frontend log text."""
    command, env = case_config(case, core_options, retroarch, core, ffmpeg, ffprobe,
                               controller, info_dir=info_dir)
    log_path = case / "retroarch.log"
    try:
        with log_path.open("wb") as log:
            result = subprocess.run(
                command + [f"--max-frames={frames}"] + record_args(case) + [str(content)],
                cwd=case, env=env, stdout=log, stderr=subprocess.STDOUT, timeout=60,
                check=False)
    except subprocess.TimeoutExpired as error:
        raise CaptureError(f"RetroArch {case.name} exceeded 60 seconds") from error
    text = log_path.read_text(encoding="utf-8", errors="replace")
    need(result.returncode == 0,
         f"RetroArch {case.name} exited {result.returncode}; see {log_path}")
    return text


def verify_binding(log, console_name, bit):
    """Assert the DuoSpool side's effective binding log line occurs exactly once."""
    matches = re.findall(
        rf"duospool: console={re.escape(console_name)} io_1000_d6_value={bit} source=frontend",
        log)
    need(len(matches) == 1, f"{console_name} effective binding log did not occur once")


def tool_bytes(command, timeout, label):
    try:
        result = subprocess.run(command, capture_output=True, timeout=timeout, check=False)
    except subprocess.TimeoutExpired as error:
        raise CaptureError(f"{label} exceeded {timeout}s") from error
    need(result.returncode == 0,
         f"{label} exited {result.returncode}: "
         f"{result.stderr.decode(errors='replace')[:800]}")
    return result.stdout


def probe(movie, ffprobe):
    """Return the (video, audio) ffprobe stream records for one capture."""
    result = tool_bytes([str(ffprobe), "-v", "error", "-show_streams", "-of", "json",
                         str(movie)], 10, "ffprobe")
    try:
        streams = json.loads(result)["streams"]
    except (json.JSONDecodeError, KeyError, TypeError) as error:
        raise CaptureError(f"ffprobe returned malformed metadata for {movie.name}") from error
    video = [x for x in streams if x.get("codec_type") == "video"]
    audio = [x for x in streams if x.get("codec_type") == "audio"]
    need(len(video) == len(audio) == 1, f"{movie.name} needs one video and one audio stream")
    return video[0], audio[0]


def frame_rate_value(text):
    """Parse an ffprobe frame rate ("60000/1001" or "59.826"), or None if unusable."""
    try:
        if "/" in text:
            num, den = text.split("/", 1)
            return float(num) / float(den)
        return float(text)
    except (TypeError, ValueError, ZeroDivisionError):
        return None


def frame_rate_ok(text, expected, tolerance=0.5):
    """True when a decoded frame rate matches the geometry within the tolerance."""
    value = frame_rate_value(text)
    return value is not None and abs(value - expected) <= tolerance


def capture(movie, ffmpeg, ffprobe, geometry, check_audio=False):
    """Decode one capture to RGB24 frames and s16le stereo PCM.

    Returns (frames, pcm, details). The geometry, rate and frame rate are asserted
    against the arguments (the assertion is the vacuity guard). When check_audio is
    true the decoded PCM must be non-silent and vary; a silent scene passes with it
    false.
    """
    video, audio = probe(movie, ffprobe)
    need((video.get("width"), video.get("height"), video.get("codec_name"))
         == (geometry.width, geometry.height, "ffv1"),
         f"{movie.name} is not {geometry.width}x{geometry.height} FFV1")
    need(frame_rate_ok(video.get("r_frame_rate"), geometry.frame_rate)
         or frame_rate_ok(video.get("avg_frame_rate"), geometry.frame_rate),
         f"{movie.name} decoded video frame rate is not {geometry.frame_rate}")
    need((audio.get("codec_name"), audio.get("sample_fmt"), audio.get("sample_rate"),
          audio.get("channels"))
         == ("pcm_s16le", "s16", str(geometry.sample_rate), 2),
         f"{movie.name} is not stereo signed-16 PCM at {geometry.sample_rate} Hz")
    raw_video = tool_bytes([
        str(ffmpeg), "-nostdin", "-v", "error", "-i", str(movie), "-map", "0:v:0",
        "-vsync", "0", "-pix_fmt", "rgb24", "-f", "rawvideo", "-"],
        30, "FFmpeg full-frame decode")
    frame_bytes = geometry.frame_bytes
    need(len(raw_video) > 0 and len(raw_video) % frame_bytes == 0,
         f"{movie.name} video is not aligned to complete RGB24 frames")
    frames = [raw_video[i:i + frame_bytes] for i in range(0, len(raw_video), frame_bytes)]
    pcm = tool_bytes([
        str(ffmpeg), "-nostdin", "-v", "error", "-i", str(movie), "-map", "0:a:0",
        "-f", "s16le", "-acodec", "pcm_s16le", "-"], 30, "FFmpeg stereo PCM decode")
    need(len(pcm) % 4 == 0, f"{movie.name} PCM has no complete stereo sample record")
    sample_frames = len(pcm) // 4
    if check_audio:
        samples = [set(), set()]
        nonzero = [False, False]
        for left, right in struct.iter_unpack("<hh", pcm):
            for channel, value in enumerate((left, right)):
                samples[channel].add(value)
                nonzero[channel] |= value != 0
        for channel, label in enumerate(("left", "right")):
            need(nonzero[channel], f"{label} PCM channel is silent")
            need(len(samples[channel]) > 1, f"{label} PCM channel does not vary")
    details = {
        "frames": len(frames), "samples": sample_frames,
        "video_sha256": digest(raw_video), "pcm_sha256": digest(pcm),
    }
    return frames, pcm, details
