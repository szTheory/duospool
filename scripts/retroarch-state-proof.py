#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
"""Qualify save slots of the shipped libretro module across processes of a pinned, headless RetroArch.

Every claim rests on a core log line or on decoded capture, never on a frontend "succeeded" line or an exit
status. The frontend runs one frame of a fresh boot before it applies a requested load, so a loading process
is compared from its capture frame 2.
"""

import argparse
import hashlib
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

NEUTRAL, RED, GREEN, BLUE = fixture.CUES[:4]
STAMP = "duospool-build id=preview opt=1 test=0"
# the first run after a load still holds boot audio; PCM is compared after this many stereo sample frames
PCM_SKIP = 2000 * 4
# A pad event is seen by the run numbered the event frame plus two. A hotkey is checked before core_run while the
# test driver applies key events inside it, so the save key acts one run later: before that run number plus one.
PRESS_I, SAVE_KEY, RELEASE_I, PRESS_II, RELEASE_II = 20, 30, 31, 60, 75
SLOT_FRAMES = 105
# Auto case: frames of the saving run, and of the loading run after its fresh frame.
AUTO_PRESS_I, AUTO_SAVER_FRAMES, AUTO_LOADER_FRAMES = 10, 40, 70
AUTO_PRESS_II, AUTO_RELEASE_II = 30, 45
REFUSAL_FRAMES, REFUSAL_PRESS_II, REFUSAL_RELEASE_II = 60, 30, 45
F2 = 283
BUTTON_I, BUTTON_II = 1, 256
CONSUMER_STATE = "consumer-io.state"
# The player texts of hosts/libretro/state.inc, written again here.
DAMAGED_TEXT = "DuoSpool: state not loaded: the file is damaged or invalid. Nothing changed."
MESSAGES = {
    "damaged": DAMAGED_TEXT, "length": DAMAGED_TEXT, "invalid": DAMAGED_TEXT,
    "not_state": "DuoSpool: state not loaded: not a DuoSpool state. Nothing changed.",
    "content": "DuoSpool: state not loaded: made with a different game. Nothing changed. Load that game first.",
    "profile": "DuoSpool: state not loaded: made with a different Console setting. Nothing changed. "
               "Set Console back and restart the content.",
}
UNAVAILABLE = (
    "Rewind unavailable because this core lacks serialized save state support",
    "Run-Ahead unavailable because this core lacks deterministic save state support",
)


def need(ok, message):
    if not ok:
        raise RuntimeError(message)


def press(frame, button):
    return {"frame": frame, "action": 16, "param_num": button}


def release(frame, button):
    return {"frame": frame, "action": 32, "param_num": button}


class Proof:
    def __init__(self, out, retroarch, core, info, ffmpeg, ffprobe):
        self.out, self.retroarch, self.ffmpeg, self.ffprobe = out, retroarch, ffmpeg, ffprobe
        for name in ("cores", "info"):
            (out / name).mkdir()
        self.core = out / "cores" / "duospool_libretro.so"
        self.info = out / "info" / "duospool_libretro.info"
        shutil.copyfile(core, self.core)
        shutil.copyfile(info, self.info)
        need(self.info.read_bytes() == info.read_bytes(), "the .info copy differs from the shipped file")

    def run(self, name, content, states, frames, mode="tg16", joypad=(), keys=(), entryslot=False,
            settings=None, record=True, info_dir=None):
        case = self.out / name
        command, env = fixture.case_config(case, mode, self.retroarch, self.core, self.ffmpeg,
                                           self.ffprobe, list(joypad))
        if keys:
            (case / "keyboard.json").write_text(json.dumps(list(keys)) + "\n", encoding="utf-8")
        states.mkdir(parents=True, exist_ok=True)
        replaced = {
            "libretro_directory": self.core.parent, "libretro_info_path": info_dir or self.info.parent,
            "core_info_cache_enable": "false", "savestate_directory": states,
            "sort_savestates_enable": "false", "sort_savestates_by_content_enable": "false",
            **(settings or {}),
        }
        config = case / "retroarch.cfg"
        kept = [line for line in config.read_text(encoding="utf-8").splitlines()
                if line.split("=", 1)[0].strip() not in replaced]
        kept += [f'{key} = "{value}"' for key, value in replaced.items()]
        config.write_text("\n".join(kept) + "\n", encoding="utf-8")
        command += ["--entryslot=0"] if entryslot else []
        command += [f"--max-frames={frames}"]
        command += fixture.record_args(case) if record else []
        log_path = case / "retroarch.log"
        try:
            with log_path.open("wb") as log:
                result = subprocess.run(command + [str(content)], cwd=case, env=env, stdout=log,
                                        stderr=subprocess.STDOUT, timeout=60, check=False)
        except subprocess.TimeoutExpired as error:
            raise RuntimeError(f"RetroArch {name} exceeded 60 seconds") from error
        need(result.returncode == 0, f"RetroArch {name} exited {result.returncode}; see {log_path}")
        log = log_path.read_text(encoding="utf-8", errors="replace")
        fixture.verify_binding(log, mode)
        need(STAMP in log, f"{name} did not load the preview module")
        output = {"name": name, "log": log, "frames": [], "pcm": b"", "details": None}
        if record:
            video, pcm, details = fixture.capture(case / "capture.mkv", self.ffmpeg, self.ffprobe,
                                                  check_audio=False)
            need(details["frames"] == frames, f"{name} captured {details['frames']} frames, expected {frames}")
            output.update(frames=video, pcm=pcm, details=details)
        return output


def state_lines(run, verb):
    return [(int(frame), int(time)) for frame, time in
            re.findall(rf"duospool: state {verb} bytes=\d+ frame=(\d+) time=(\d+)", run["log"])]


def color(run, number):
    """The center pixel of capture frame number, counting from 1."""
    need(1 <= number <= len(run["frames"]), f"{run['name']} has no capture frame {number}")
    return fixture.pixel(run["frames"][number - 1])


def video_resumes(loaded, control):
    tail = loaded["frames"][1:]
    return len(control["frames"]) >= len(tail) > 0 and control["frames"][-len(tail):] == tail


def pcm_resumes(loaded, control):
    tail = loaded["pcm"][PCM_SKIP:]
    return len(tail) > 0 and control["pcm"].endswith(tail)


def require_resume(loaded, control, saved, later_blue):
    name = loaded["name"]
    need(state_lines(loaded, "restored") == [saved],
         f"{name} restored {state_lines(loaded, 'restored')}, expected frame and time {saved}")
    need("load refused" not in loaded["log"], f"{name} refused the state")
    need(color(loaded, 2) == GREEN, f"{name} capture frame 2 is {color(loaded, 2).hex()}, expected green")
    need(video_resumes(loaded, control), f"{name} video does not continue {control['name']}")
    need(pcm_resumes(loaded, control), f"{name} PCM is not a suffix of {control['name']} PCM")
    colors = [fixture.pixel(frame) for frame in loaded["frames"][1:]]
    need(later_blue in colors and colors.index(later_blue) > 0 and colors[-1] == GREEN,
         f"{name} did not respond to the later input inside the compared window")


def require_no_resume(missing, control, label):
    need(state_lines(missing, "restored") == [], f"{missing['name']} restored a state that does not exist")
    need(not video_resumes(missing, control),
         f"{label} control passed the video comparison, so a pass would not show a load")
    need(not pcm_resumes(missing, control),
         f"{label} control passed the PCM comparison, so a pass would not show a load")
    print(f"RETROARCH_STATE_CONTROL ok name={label} pcm=differs", flush=True)


def slot_case(proof, mode, content):
    root = proof.out
    script = [press(PRESS_I, BUTTON_I), release(RELEASE_I, BUTTON_I),
              press(PRESS_II, BUTTON_II), release(RELEASE_II, BUTTON_II)]
    first = proof.run(f"{mode}-repeat-1", content, root / f"{mode}-repeat-states", SLOT_FRAMES, mode, script)
    second = proof.run(f"{mode}-repeat-2", content, root / f"{mode}-repeat-states", SLOT_FRAMES, mode, script)
    for key in ("video_sha256", "pcm_sha256"):
        need(first["details"][key] == second["details"][key], f"{mode} two identical runs differ in {key}")
    print(f"RETROARCH_STATE_REPEAT ok mode={mode} video_sha256={first['details']['video_sha256']} "
          f"pcm_sha256={first['details']['pcm_sha256']}", flush=True)

    states = root / f"{mode}-slot-states"
    keys = [{"frame": SAVE_KEY, "action": 1, "param_num": F2},
            {"frame": SAVE_KEY + 3, "action": 2, "param_num": F2}]
    saver = proof.run(f"{mode}-slot-save", content, states, SLOT_FRAMES, mode, script, keys)
    saves = state_lines(saver, "saved")
    need(len(saves) == 1, f"{mode} expected one save, found {saves}")
    frame, time = saves[0]
    need(color(saver, frame - 1) == RED and color(saver, frame) == GREEN,
         f"{mode} release is not at the save: frame {frame} colors "
         f"{color(saver, frame - 1).hex()},{color(saver, frame).hex()}")
    state = states / f"{content.stem}.state"
    need(state.is_file(), f"{mode} slot file is missing: {state.name}")
    compressed = "yes" if state.read_bytes().startswith(b"#RZIP") else "no"

    shift = frame - 2
    later = [press(PRESS_II - shift, BUTTON_II), release(RELEASE_II - shift, BUTTON_II)]
    frames = SLOT_FRAMES - frame + 2
    loader = proof.run(f"{mode}-slot-load", content, states, frames, mode, later, entryslot=True)
    require_resume(loader, saver, saves[0], BLUE)
    print(f"RETROARCH_STATE_SLOT ok mode={mode} frame={frame} time={time} compressed={compressed} "
          f"compared_frames={frames - 1} compared_samples={(len(loader['pcm']) - PCM_SKIP) // 4} "
          f"video_sha256={loader['details']['video_sha256']} pcm_sha256={loader['details']['pcm_sha256']}",
          flush=True)

    missing = proof.run(f"{mode}-slot-missing", content, root / f"{mode}-empty-states", frames, mode, later,
                        entryslot=True)
    require_no_resume(missing, saver, "no-state-file")


def auto_case(proof, content):
    root = proof.out
    states = root / "auto-states"
    held = [press(AUTO_PRESS_I, BUTTON_I)]
    saver = proof.run("auto-save", content, states, AUTO_SAVER_FRAMES, joypad=held,
                      settings={"savestate_auto_save": "true"})
    saves = state_lines(saver, "saved")
    need(len(saves) == 1, f"expected one auto save, found {saves}")
    frame, time = saves[0]
    auto = states / f"{content.stem}.state.auto"
    need(auto.is_file(), f"auto state file is missing: {auto.name}")
    compressed = "yes" if auto.read_bytes().startswith(b"#RZIP") else "no"

    shift = frame - 2
    later = [press(AUTO_PRESS_II, BUTTON_II), release(AUTO_RELEASE_II, BUTTON_II)]
    uninterrupted = [press(AUTO_PRESS_I, BUTTON_I), release(frame - 2, BUTTON_I),
                     press(AUTO_PRESS_II + shift, BUTTON_II), release(AUTO_RELEASE_II + shift, BUTTON_II)]
    control = proof.run("auto-control", content, root / "auto-control-states", frame + AUTO_LOADER_FRAMES - 1,
                        joypad=uninterrupted)
    need(color(control, frame - 1) == RED and color(control, frame) == GREEN,
         f"auto control release is not at frame {frame}")
    frames = AUTO_LOADER_FRAMES + 1
    load = {"savestate_auto_load": "true", "savestate_auto_save": "false"}
    loader = proof.run("auto-load", content, states, frames, joypad=later, settings=load)
    require_resume(loader, control, saves[0], BLUE)
    print(f"RETROARCH_STATE_AUTO ok frame={frame} time={time} compressed={compressed} "
          f"compared_frames={frames - 1} compared_samples={(len(loader['pcm']) - PCM_SKIP) // 4} "
          f"video_sha256={loader['details']['video_sha256']} pcm_sha256={loader['details']['pcm_sha256']}",
          flush=True)

    missing = proof.run("auto-missing", content, root / "auto-empty-states", frames, joypad=later, settings=load)
    require_no_resume(missing, control, "no-auto-state")


def levels_case(proof, content):
    # with a second instance run-ahead loads the module twice, which would break the one-binding check of every run
    settings = {"rewind_enable": "true", "run_ahead_enabled": "true", "run_ahead_secondary_instance": "false"}
    offered = proof.run("levels-shipped", content, proof.out / "levels-states", 30, settings=settings,
                        record=False)
    for text in UNAVAILABLE:
        need(text in offered["log"], f"the shipped .info did not give: {text}")
    info_dir = proof.out / "info-deterministic"
    info_dir.mkdir()
    shipped = proof.info.read_text(encoding="utf-8")
    line = 'savestate_features = "basic"\n'
    need(shipped.count(line) == 1, "the shipped .info does not declare the basic level once")
    (info_dir / proof.info.name).write_text(
        shipped.replace(line, 'savestate_features = "deterministic"\n'), encoding="utf-8")
    control = proof.run("levels-deterministic", content, proof.out / "levels-control-states", 30,
                        settings=settings, record=False, info_dir=info_dir)
    for text in UNAVAILABLE:
        need(text not in control["log"], f"the deterministic .info copy still gave: {text}")
    print("RETROARCH_STATE_LEVELS ok rewind=unavailable run_ahead=unavailable", flush=True)
    print("RETROARCH_STATE_CONTROL ok name=deterministic-info", flush=True)


def core_state(container):
    """The core bytes inside an uncompressed frontend slot file."""
    start = container.find(b"DSSTATE\x00")
    need(start >= 0, "the slot file holds no DuoSpool state")
    length = int.from_bytes(container[start + 20:start + 24], "little")
    state = container[start:start + length]
    need(len(state) == length > 128, "the slot file is shorter than the state it declares")
    need(hashlib.sha256(state[:-32]).digest() == state[-32:], "the extracted state hash does not match")
    return state


def require_unchanged(refused, control, reason):
    name, log = refused["name"], refused["log"]
    need(f"duospool: state load refused reason={reason} " in log, f"{name} has no core refusal reason={reason}")
    need(f"SET_MESSAGE_EXT: {MESSAGES[reason]}" in log, f"{name} has no on-screen message request for {reason}")
    need(state_lines(refused, "restored") == [], f"{name} restored a refused state")
    need(refused["frames"] == control["frames"], f"{name} video differs from the no-load control")
    need(refused["pcm"] == control["pcm"], f"{name} PCM differs from the no-load control")


def refusal_cases(proof, content):
    root = proof.out
    consumer, probe = content["consumer_io"], content["io_probe"]
    source_states = root / "raw-source-states"
    keys = [{"frame": SAVE_KEY, "action": 1, "param_num": F2},
            {"frame": SAVE_KEY + 3, "action": 2, "param_num": F2}]
    proof.run("raw-source", consumer, source_states, 40, joypad=[press(PRESS_I, BUTTON_I)], keys=keys,
              settings={"savestate_file_compression": "false"})
    state = core_state((source_states / CONSUMER_STATE).read_bytes())

    later = [press(REFUSAL_PRESS_II, BUTTON_II), release(REFUSAL_RELEASE_II, BUTTON_II)]

    def attempt(name, content_path, data, mode="tg16", entryslot=True, settings=None, filename=None):
        states = root / f"{name}-states"
        states.mkdir()
        target = states / (filename or f"{content_path.stem}.state")
        if data is not None:
            target.write_bytes(data)
        run = proof.run(name, content_path, states, REFUSAL_FRAMES, mode, later, entryslot=entryslot,
                        settings=settings)
        run["state_file"] = target
        return run

    controls = {
        key: attempt(f"no-load-{key}", path, None, mode, entryslot=False)
        for key, path, mode in (("consumer-tg16", consumer, "tg16"), ("probe", probe, "tg16"),
                                ("consumer-pce", consumer, "pce"))
    }
    raw = attempt("raw-restore", consumer, state)
    need(len(state_lines(raw, "restored")) == 1, "the unmodified raw bytes did not restore")
    need(color(raw, 2) == GREEN, "the unmodified raw bytes do not show green at capture frame 2")
    need(raw["frames"] != controls["consumer-tg16"]["frames"],
         "a restore does not differ from no load, so the refusal comparisons would prove nothing")
    print("RETROARCH_STATE_CONTROL ok name=raw-restore", flush=True)

    damaged = bytearray(state)
    damaged[96 + 200] ^= 1
    hostile = bytearray(state)
    hostile[92:96] = (1).to_bytes(4, "little")
    hostile[-32:] = hashlib.sha256(hostile[:-32]).digest()
    cases = (
        ("damaged", "damaged", consumer, bytes(damaged), "tg16", "consumer-tg16"),
        ("truncated", "length", consumer, state[:-1], "tg16", "consumer-tg16"),
        ("not-state", "not_state", consumer, b"\x5a" * 190, "tg16", "consumer-tg16"),
        ("hostile", "invalid", consumer, bytes(hostile), "tg16", "consumer-tg16"),
        ("content", "content", probe, state, "tg16", "probe"),
        ("profile", "profile", consumer, state, "pce", "consumer-pce"),
    )
    for name, reason, path, data, mode, control in cases:
        need(data != state or reason in ("content", "profile"), f"{name} did not change the state bytes")
        run = attempt(f"refuse-{name}", path, data, mode)
        require_unchanged(run, controls[control], reason)
        print(f"RETROARCH_STATE_REFUSAL ok name={name} reason={reason}", flush=True)

    auto_file = f"{consumer.stem}.state.auto"
    refused = attempt("refuse-auto", consumer, bytes(damaged), entryslot=False, filename=auto_file,
                      settings={"savestate_auto_load": "true", "savestate_auto_save": "true"})
    require_unchanged(refused, controls["consumer-tg16"], "damaged")
    overwritten = "yes" if refused["state_file"].read_bytes() != bytes(damaged) else "no"
    print(f"RETROARCH_STATE_AUTO_REFUSED overwritten={overwritten}", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--retroarch", required=True)
    parser.add_argument("--core", required=True)
    parser.add_argument("--info", required=True)
    parser.add_argument("--fixtures", required=True)
    parser.add_argument("--out", required=True)
    args = parser.parse_args()
    try:
        retroarch = fixture.file_arg(args.retroarch, "RetroArch", executable=True)
        core = fixture.file_arg(args.core, "DuoSpool module")
        info = fixture.file_arg(args.info, "DuoSpool .info")
        fixture_dir = Path(args.fixtures).expanduser().resolve(strict=True)
        need(fixture_dir.is_dir(), f"fixture directory is missing: {fixture_dir}")
        out = Path(args.out).expanduser()
        need(not out.exists() and not out.is_symlink(), f"output path must be fresh: {out}")
        out = out.resolve(strict=False)
        need(out.parent.is_dir(), f"output parent is missing: {out.parent}")
        ffmpeg = fixture.file_arg(shutil.which("ffmpeg") or "", "ffmpeg", executable=True)
        ffprobe = fixture.file_arg(shutil.which("ffprobe") or "", "ffprobe", executable=True)
        version = fixture.tool_bytes([str(retroarch), "--version"], 5, "RetroArch version")
        need(re.search(rb"^Version: 1\.22\.2 \(Git 69a4f0e[0-9a-f]*\)", version, re.MULTILINE),
             "RetroArch does not report the pinned v1.22.2 build at 69a4f0e")
        print(f"RETROARCH_STATE_BINARY retroarch_sha256={fixture.digest(retroarch.read_bytes())} "
              f"core_sha256={fixture.digest(core.read_bytes())} "
              f"info_sha256={fixture.digest(info.read_bytes())}", flush=True)
        content = fixture.checked_fixtures(fixture_dir)
        out.mkdir(exist_ok=False)
        proof = Proof(out, retroarch, core, info, ffmpeg, ffprobe)
        for mode in fixture.MODES:
            slot_case(proof, mode, content["consumer_io"])
        auto_case(proof, content["consumer_io"])
        levels_case(proof, content["consumer_io"])
        refusal_cases(proof, content)
        print("RETROARCH_STATE_PROOF_PASS", flush=True)
        return 0
    except (RuntimeError, OSError, subprocess.SubprocessError) as error:
        print(f"RETROARCH_STATE_PROOF_FAIL {error}", flush=True)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
