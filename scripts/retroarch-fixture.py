#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
"""Run the authored input and I/O probes through an isolated RetroArch frontend."""

import argparse
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import time
import tomllib
from pathlib import Path


# libretro.c declares 59.826 fps and an 111862 Hz PCM stream.
WIDTH, HEIGHT, FRAMES, SAMPLE_RATE, FRAME_RATE = 256, 240, 105, 111862, 59.826
FRAME_BYTES = WIDTH * HEIGHT * 3
MODES = {"tg16": ("TurboGrafx-16", "turbografx16", "0"),
         "pce": ("PC Engine", "pc_engine", "1")}
CUES = tuple(bytes.fromhex(x) for x in (
    "92b6db", "ff0000", "00ff00", "0000ff", "00ff00", "0000ff", "00ff00"))
INPUTS = [{"frame": 0, "action": 1, "param_num": 0,
           "param_str": "(0001:0002) DuoSpool Test Pad"}]
BUTTONS = [{"frame": f, "action": a, "param_num": m} for f, a, m in (
    (20, 16, 1), (35, 32, 1), (48, 16, 256), (64, 32, 256),
    (70, 16, 128), (84, 32, 128))]


class ProofError(RuntimeError):
    pass


def need(ok, message):
    if not ok:
        raise ProofError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def file_arg(value, label, executable=False):
    path = Path(value).expanduser().resolve(strict=True)
    need(path.is_file(), f"{label} is not a file: {path}")
    if executable:
        need(os.access(path, os.X_OK), f"{label} is not executable: {path}")
    return path


def manifest_root():
    # Normal use runs this file from scripts/. The public reproduction copies
    # it to /proof beside the /proof/duospool checkout.
    parent = Path(__file__).resolve().parent
    root = parent.parent if parent.name == "scripts" else parent / "duospool"
    path = root / "fixtures" / "manifest"
    need(path.is_dir(), f"tracked fixture manifests are missing: {path}")
    return path


def checked_fixtures(fixtures):
    receipts = {}
    for entry_id, filename in (("consumer_io", "consumer-io.pce"),
                               ("io_probe", "io-probe.pce")):
        manifest = manifest_root() / f"{entry_id}.toml"
        try:
            record = tomllib.loads(manifest.read_text(encoding="utf-8"))
            data_path = (fixtures / filename).resolve(strict=True)
            data = data_path.read_bytes()
        except (OSError, tomllib.TOMLDecodeError) as error:
            raise ProofError(f"cannot read {filename} or its manifest: {error}") from error
        expected_id = entry_id
        need(record.get("id") == expected_id and record.get("kind") == "authored",
             f"{entry_id} manifest is not the expected authored fixture")
        expected_size, expected_hash = record.get("size"), record.get("sha256")
        need(isinstance(expected_size, int) and expected_size > 0,
             f"{entry_id} manifest has no valid size")
        need(isinstance(expected_hash, str) and re.fullmatch(r"[0-9a-f]{64}", expected_hash),
             f"{entry_id} manifest has no valid SHA-256")
        actual_hash = digest(data)
        need(len(data) == expected_size,
             f"{filename} receipt size mismatch: got {len(data)}, expected {expected_size}")
        need(actual_hash == expected_hash,
             f"{filename} receipt SHA-256 mismatch: got {actual_hash}, expected {expected_hash}")
        receipts[entry_id] = data_path
        print(f"RETROARCH_RECEIPT fixture={filename} bytes={len(data)} sha256={actual_hash}", flush=True)
    return receipts


def case_config(case, mode, retroarch, core, ffmpeg, ffprobe, controller, commands=False):
    case.mkdir(parents=False, exist_ok=False)
    (case / "home").mkdir()
    for name in ("config", "data", "cache", "tmp", "saves", "states", "autoconfig"):
        (case / name).mkdir()
    option = case / "core-options.cfg"
    option.write_text(f'duospool_console = "{MODES[mode][0]}"\n', encoding="utf-8")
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
    }
    config = case / "retroarch.cfg"
    config.write_text("".join(f'{k} = "{v}"\n' for k, v in settings.items()), encoding="utf-8")
    env = {
        "PATH": f"{ffmpeg.parent}:{ffprobe.parent}:/usr/bin:/bin", "LC_ALL": "C",
        "SDL_VIDEODRIVER": "dummy", "SDL_AUDIODRIVER": "dummy", "SDL_RENDER_DRIVER": "software",
        "HOME": str(case / "home"), "XDG_CONFIG_HOME": str(case / "config"),
        "XDG_CACHE_HOME": str(case / "cache"), "XDG_DATA_HOME": str(case / "data"),
        "TMPDIR": str(case / "tmp"),
    }
    return [str(retroarch), "--config", str(config), "--verbose", "-L", str(core)], env


def record_args(case):
    record_config = case / "record.cfg"
    record_config.write_text(
        'vcodec = "ffv1"\nacodec = "pcm_s16le"\nformat = "matroska"\npix_fmt = "bgr0"\n',
        encoding="utf-8")
    return ["--record", str(case / "capture.mkv"), "--recordconfig", str(record_config)]


def run_record(case, mode, fixture, retroarch, core, ffmpeg, ffprobe, controller):
    command, env = case_config(case, mode, retroarch, core, ffmpeg, ffprobe, controller)
    log_path = case / "retroarch.log"
    try:
        with log_path.open("wb") as log:
            result = subprocess.run(
                command + [f"--max-frames={FRAMES}"] + record_args(case) + [str(fixture)],
                cwd=case, env=env, stdout=log, stderr=subprocess.STDOUT, timeout=30, check=False)
    except subprocess.TimeoutExpired as error:
        raise ProofError(f"RetroArch {case.name} exceeded 30 seconds") from error
    log = log_path.read_text(encoding="utf-8", errors="replace")
    need(result.returncode == 0, f"RetroArch {case.name} exited {result.returncode}; see {log_path}")
    return log


def verify_binding(log, mode):
    _label, core_name, bit = MODES[mode]
    matches = re.findall(
        rf"duospool: console={core_name} io_1000_d6_value={bit} source=frontend", log)
    need(len(matches) == 1, f"{MODES[mode][0]} effective binding log did not occur once")


def tool_bytes(command, timeout, label):
    try:
        result = subprocess.run(command, capture_output=True, timeout=timeout, check=False)
    except subprocess.TimeoutExpired as error:
        raise ProofError(f"{label} exceeded {timeout}s") from error
    need(result.returncode == 0,
         f"{label} exited {result.returncode}: {result.stderr.decode(errors='replace')[:800]}")
    return result.stdout


def capture(movie, ffmpeg, ffprobe, check_audio):
    result = tool_bytes([str(ffprobe), "-v", "error", "-show_streams", "-of", "json", str(movie)],
                        10, "ffprobe")
    try:
        streams = json.loads(result)["streams"]
    except (json.JSONDecodeError, KeyError, TypeError) as error:
        raise ProofError(f"ffprobe returned malformed metadata for {movie.name}") from error
    video = [x for x in streams if x.get("codec_type") == "video"]
    audio = [x for x in streams if x.get("codec_type") == "audio"]
    need(len(video) == len(audio) == 1, f"{movie.name} needs one video and one audio stream")
    video, audio = video[0], audio[0]
    need((video.get("width"), video.get("height"), video.get("codec_name")) == (WIDTH, HEIGHT, "ffv1"),
         f"{movie.name} is not {WIDTH}x{HEIGHT} FFV1")
    need((audio.get("codec_name"), audio.get("sample_fmt"), audio.get("sample_rate"),
          audio.get("channels")) == ("pcm_s16le", "s16", str(SAMPLE_RATE), 2),
         f"{movie.name} is not stereo signed-16 PCM at {SAMPLE_RATE} Hz")
    raw_video = tool_bytes([
        str(ffmpeg), "-nostdin", "-v", "error", "-i", str(movie), "-map", "0:v:0",
        "-vsync", "0", "-pix_fmt", "rgb24", "-f", "rawvideo", "-"], 30, "FFmpeg full-frame decode")
    need(len(raw_video) > 0 and len(raw_video) % FRAME_BYTES == 0,
         f"{movie.name} video is not aligned to complete RGB24 frames")
    frames = [raw_video[i:i + FRAME_BYTES] for i in range(0, len(raw_video), FRAME_BYTES)]
    pcm = tool_bytes([
        str(ffmpeg), "-nostdin", "-v", "error", "-i", str(movie), "-map", "0:a:0",
        "-f", "s16le", "-acodec", "pcm_s16le", "-"], 30, "FFmpeg stereo PCM decode")
    need(len(pcm) > 40000 and len(pcm) % 4 == 0,
         f"{movie.name} PCM has no complete stereo sample record")
    sample_frames = len(pcm) // 4
    if check_audio:
        expected_samples = FRAMES * SAMPLE_RATE / FRAME_RATE
        need(abs(sample_frames - expected_samples) <= expected_samples * 0.05,
             f"consumer-io PCM duration is outside 5% of {FRAMES} frames at {FRAME_RATE:g} fps")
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


def pixel(frame):
    offset = ((HEIGHT // 2) * WIDTH + WIDTH // 2) * 3
    return frame[offset:offset + 3]


def cues(frames):
    pixels, found, offset = [pixel(x) for x in frames], [], 0
    for cue in CUES:
        start = next((i for i in range(offset, len(pixels) - 3)
                      if pixels[i:i + 4] == [cue] * 4), None)
        need(start is not None, f"missing ordered four-frame input cue {cue.hex()}")
        found.append(start + 1)
        offset = start + 4
    return found


def probe_direction(frames, mode):
    first_nonblack = next((i + 1 for i, frame in enumerate(frames) if any(frame)), None)
    if mode == "pce":
        need(first_nonblack is None,
             f"PC Engine bit-1 probe expected every frame black; frame {first_nonblack} is nonblack")
        return "all-black"
    need(first_nonblack is not None, "TurboGrafx-16 bit-0 probe has no nonblack complete frame")
    return f"nonblack-frame-{first_nonblack}"


def lifecycle(case, mode, fixture, retroarch, core, ffmpeg, ffprobe):
    command, env = case_config(case, mode, retroarch, core, ffmpeg, ffprobe,
                               [{"frame": 8, "action": 16, "param_num": 1},
                                {"frame": 15, "action": 32, "param_num": 1}], commands=True)
    log_path = case / "retroarch.log"
    proc, exit_code = None, None
    try:
        with log_path.open("wb") as log:
            proc = subprocess.Popen(
                command + ["--max-frames=900"] + record_args(case) + [str(fixture)],
                cwd=case, env=env, stdin=subprocess.PIPE, stdout=subprocess.DEVNULL, stderr=log)
            def wait_log(predicate, label, seconds=10):
                end = time.monotonic() + seconds
                while time.monotonic() < end:
                    text = log_path.read_text(encoding="utf-8", errors="replace")
                    if predicate(text):
                        return text
                    if proc.poll() is not None:
                        raise ProofError(f"RetroArch exited {proc.returncode} before {label}")
                    time.sleep(0.05)
                raise ProofError(f"RetroArch did not reach {label} within {seconds}s")
            def send(value):
                need(proc.stdin is not None, "RetroArch stdin command pipe is unavailable")
                proc.stdin.write((value + "\n").encode())
                proc.stdin.flush()

            wait_log(lambda text: "[FFmpeg] Using sample format S16." in text, "recorder startup")
            time.sleep(0.65)
            send("RESET")
            wait_log(lambda text: "[Core] Reset." in text, "reset")
            time.sleep(0.4)
            send("CLOSE_CONTENT")
            wait_log(lambda text: "[Core] Unloading game..." in text and
                     "[Core] Unloading core symbols..." in text, "game and core unload")
            need(proc.poll() is None, "RetroArch exited before the QUIT command")
            send("QUIT")
            exit_code = proc.wait(timeout=5)
    except (subprocess.TimeoutExpired, BrokenPipeError) as error:
        raise ProofError(f"RetroArch lifecycle failed or exceeded its bounded wait in {case.name}") from error
    finally:
        if proc is not None:
            if proc.stdin is not None:
                try:
                    proc.stdin.close()
                except OSError:
                    pass
            if proc.poll() is None:
                proc.kill()
            proc.wait()
    need(exit_code == 0, f"RetroArch lifecycle quit with exit {exit_code}")
    log = log_path.read_text(encoding="utf-8", errors="replace")
    verify_binding(log, mode)
    frames, _pcm, details = capture(case / "capture.mkv", ffmpeg, ffprobe, check_audio=False)
    pixels = [pixel(frame) for frame in frames]
    held = next((i for i, value in enumerate(pixels) if value == CUES[1]), None)
    need(held is not None, "lifecycle capture has no Button I cue")
    released = next((i for i in range(held + 1, len(pixels)) if pixels[i] == CUES[2]), None)
    need(released is not None, "lifecycle capture has no Button I release cue")
    reset = next((i for i in range(released + 1, len(pixels) - 4)
                  if pixels[i:i + 5] == [CUES[0]] * 5), None)
    need(reset is not None and "[Core] Reset." in log,
         "lifecycle did not show neutral frames after release and frontend reset")
    print(f"RETROARCH_LIFECYCLE mode={mode} reset_log=yes release_frame={released + 1} "
          f"neutral_frame={reset + 1} close=game-and-core-unloaded quit=0 "
          f"frames={details['frames']} video_sha256={details['video_sha256']}", flush=True)


def require_refusal(exit_code, log, size, mode):
    if exit_code <= 0:
        raise ProofError(f"{mode} malformed-content process exit was not positive (exit={exit_code})")
    typed = rf"duospool: boot refused status=\d+ \(load\.too_short\) field=\d+ size={size}(?:$|\s|\[)"
    if not re.search(typed, log):
        raise ProofError(f"{mode} refusal lacked load.too_short with size={size}")
    if "Failed to load content" not in log:
        raise ProofError(f"{mode} refusal lacked the frontend Failed to load content diagnostic")


def refusal(case, mode, retroarch, core, ffmpeg, ffprobe):
    command, env = case_config(case, mode, retroarch, core, ffmpeg, ffprobe, [])
    malformed = case / "wrong-size.pce"
    malformed.write_bytes(b"0BSD fixture refusal control\n")
    size = malformed.stat().st_size
    log_path = case / "retroarch.log"
    try:
        with log_path.open("wb") as log:
            result = subprocess.run(command + ["--max-frames=30", str(malformed)], cwd=case, env=env,
                                    stdout=log, stderr=subprocess.STDOUT, timeout=10, check=False)
    except subprocess.TimeoutExpired as error:
        raise ProofError(f"malformed-content refusal {mode} exceeded 10 seconds") from error
    text = log_path.read_text(encoding="utf-8", errors="replace")
    require_refusal(result.returncode, text, size, mode)
    print(f"RETROARCH_REFUSAL mode={mode} bytes={size} typed=load.too_short "
          f"frontend=failed-to-load exit={result.returncode}", flush=True)


def run_mode(mode, out, fixtures, retroarch, core, ffmpeg, ffprobe):
    root = out / mode
    root.mkdir()
    lifecycle(root / "lifecycle", mode, fixtures["consumer_io"], retroarch, core, ffmpeg, ffprobe)

    # This is the fresh reopen after the lifecycle process unloaded and quit.
    reopen = root / "reopen"
    log = run_record(reopen, mode, fixtures["consumer_io"], retroarch, core,
                     ffmpeg, ffprobe, BUTTONS)
    verify_binding(log, mode)
    frames, _pcm, details = capture(reopen / "capture.mkv", ffmpeg, ffprobe, check_audio=True)
    need(details["frames"] == FRAMES, f"reopen expected {FRAMES} complete frames, got {details['frames']}")
    cue_frames = cues(frames)
    print(f"RETROARCH_MEDIA mode={mode} reopened=yes frames={details['frames']} dimensions=256x240 "
          f"audio_rate={SAMPLE_RATE} channels=2 audio_frames={details['samples']} "
          f"cue_frames={','.join(map(str, cue_frames))} video_sha256={details['video_sha256']} "
          f"pcm_sha256={details['pcm_sha256']}", flush=True)

    probe_case = root / "io-probe"
    probe_log = run_record(probe_case, mode, fixtures["io_probe"], retroarch, core,
                           ffmpeg, ffprobe, [])
    verify_binding(probe_log, mode)
    probe_frames, _probe_pcm, probe = capture(probe_case / "capture.mkv", ffmpeg, ffprobe,
                                               check_audio=False)
    need(probe["frames"] == FRAMES, f"io-probe expected {FRAMES} full frames, got {probe['frames']}")
    outcome = probe_direction(probe_frames, mode)
    print(f"RETROARCH_IO_PROBE mode={mode} bit={MODES[mode][2]} outcome={outcome} "
          f"frames={probe['frames']} video_sha256={probe['video_sha256']} "
          f"pcm_sha256={probe['pcm_sha256']} binding=verified", flush=True)

    refusal(root / "refusal", mode, retroarch, core, ffmpeg, ffprobe)
    print(f"RETROARCH_MODE_PASS mode={mode} console={MODES[mode][0]}", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--retroarch", required=True)
    parser.add_argument("--core", required=True)
    parser.add_argument("--fixtures", required=True)
    parser.add_argument("--out", required=True)
    parser.add_argument("--mode", choices=tuple(MODES), help="run one mode; default is both")
    args = parser.parse_args()
    try:
        retroarch = file_arg(args.retroarch, "RetroArch", executable=True)
        core = file_arg(args.core, "DuoSpool core")
        fixtures_dir = Path(args.fixtures).expanduser().resolve(strict=True)
        need(fixtures_dir.is_dir(), f"fixtures path is not a directory: {fixtures_dir}")
        out = Path(args.out).expanduser().resolve(strict=False)
        need(not out.exists() and not out.is_symlink(), f"output directory must be fresh: {out}")
        need(out.parent.is_dir(), f"output parent is missing: {out.parent}")
        ffmpeg = file_arg(shutil.which("ffmpeg") or "", "ffmpeg", executable=True)
        ffprobe = file_arg(shutil.which("ffprobe") or "", "ffprobe", executable=True)
        print(f"RETROARCH_BINARY retroarch_sha256={digest(retroarch.read_bytes())} "
              f"core_sha256={digest(core.read_bytes())}", flush=True)
        fixtures = checked_fixtures(fixtures_dir)
        out.mkdir(exist_ok=False)
        modes = (args.mode,) if args.mode else tuple(MODES)
        for mode in modes:
            run_mode(mode, out, fixtures, retroarch, core, ffmpeg, ffprobe)
        print(f"RETROARCH_FIXTURE_PASS modes={','.join(modes)} out={out}", flush=True)
        return 0
    except (ProofError, OSError, subprocess.SubprocessError) as error:
        print(f"RETROARCH_FIXTURE_FAIL {error}", file=sys.stderr, flush=True)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
