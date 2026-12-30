// SPDX-License-Identifier: Apache-2.0
// SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
//
// proof-states.mjs - save states on the built provider module, for what LibFuturo's `fp run` cannot show: both stereo channels (the
// bridge gives mono), guest units and machine time (not exported, so read from the bytes of a capture) and a second process.
// proof.sh runs it on lf_resume, whose picture and sound change every frame. Every result is E0 repeatability evidence only.
//
// usage: node proof-states.mjs continue PROVIDER ROM PCM STATE_DIR   PCM is the native `fitcheck --dump-pcm` of ROM
//        node proof-states.mjs resume PROVIDER ROM STATE_DIR         restores what `continue` wrote, in its own process
// exit : 0 pass | 1 a check failed, with a `STATES_<NAME> FAIL <reason>` line | 2 usage
// No path is printed.
import { createHash } from 'node:crypto';
import { mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const PROFILE = 'duospool-pce-hucard-2btn-v1';
const DEFAULT = 'duospool-hucard-default';
const CONFIGS = [DEFAULT, 'duospool-hucard-pc-engine'];
const TARGET = 'wasm64-emscripten';

// A capture: the 24-byte checkpoint head (src/core/ds_checkpoint.h), the adapter's host block (libfuturo_adapter.c), the core stream,
// then the SHA-256 of every byte before it. Every integer is little-endian.
const HEAD = 24;
const HOST_BYTES = 3240;
const AT_TARGET = HEAD + 12;
const TARGET_BYTES = 32;
const AT_BUILD = HEAD + 44;
const BUILD_BYTES = 128;
const AT_UNITS = HEAD + 172;
const SEAL = 32;

// frames 0 to CAPTURE-1 run before the state is taken; CAPTURE to END-1 are the ones compared
const CAPTURE = 45;
const END = 105;

const FRAME_FIELDS = ['count', 'video', 'left', 'right', 'mono'];
const FIELDS = [...FRAME_FIELDS, 'units', 'time', 'bytes'];

let section = 'USAGE';

class CheckFailed extends Error {}

function check(condition, reason) {
  if (!condition) throw new CheckFailed(reason);
}

const sha = bytes => createHash('sha256').update(bytes).digest('hex');
const sameBytes = (a, b) => a.equals(b);

async function provider(dir) {
  const root = resolve(dir);
  return {
    create: (await import(pathToFileURL(join(root, 'pce-module.mjs')).href)).default,
    buildId: JSON.parse(readFileSync(join(root, 'provider.json'), 'utf8')).buildId,
  };
}

// copy bytes into module memory; the caller frees the result
function put(core, bytes) {
  const at = core._malloc(bytes.length || 1);
  core.HEAPU8.set(bytes, at);
  return at;
}

// a fresh module, with its own memory: the configuration created and, unless load is false, the ROM loaded
async function open(create, rom, config, { load = true } = {}) {
  const core = await create({});
  const names = [PROFILE, config].map(text => put(core, Buffer.from(`${text}\0`)));
  check(core._lfweb_create(...names) === 0, `create failed for ${config}`);
  names.forEach(at => core._free(at));
  if (load) {
    const at = put(core, rom);
    check(core._lfweb_load(at, rom.length) === 0, `load failed for ${config}`);
    core._free(at);
  }
  return { core, staging: null };
}

function averagesTo(batch, mono) {
  for (let i = 0; i < mono.length / 2; i++) {
    if (Math.trunc((batch.readInt16LE(4 * i) + batch.readInt16LE(4 * i + 2)) / 2) !== mono.readInt16LE(2 * i)) return false;
  }
  return true;
}

// bridge.c averages its buffer in place, so its samples [n, 2n) still hold the interleaved left and right of the second half of the
// batch. The adapter's staging buffer, elsewhere in module memory, holds the whole batch: it begins 2n bytes before a copy of that
// residual. Exactly one such place must exist.
function findStaging(heap, bridge, count) {
  const residual = heap.subarray(bridge + 2 * count, bridge + 4 * count);
  const mono = heap.subarray(bridge, bridge + 2 * count);
  const found = [];
  for (let hit = heap.indexOf(residual); hit >= 0 && found.length < 2; hit = heap.indexOf(residual, hit + 1)) {
    const at = hit - 2 * count;
    if (at >= 0 && at !== bridge && averagesTo(heap.subarray(at, at + 4 * count), mono)) found.push(at);
  }
  check(found.length === 1, `the stereo staging buffer has ${found.length ? 'more than one candidate' : 'no candidate'}`);
  return found[0];
}

// one frame: the interleaved stereo batch, and the sample count with the digests of the picture, of each channel and of the mono
function advance(session, buttons) {
  const { core } = session;
  const count = core._lfweb_advance(buttons);
  check(count > 0, `advance returned ${count}`);
  const bridge = core._lfweb_audio();
  const picture = core._lfweb_video();
  const heap = Buffer.from(core.HEAPU8.buffer); // a view, taken anew each frame: module memory can grow
  session.staging ??= findStaging(heap, bridge, count);
  const mono = heap.subarray(bridge, bridge + 2 * count);
  const batch = Buffer.from(heap.subarray(session.staging, session.staging + 4 * count)); // a copy: the next frame overwrites it
  // checked on every frame, so a changed adapter fails here instead of having other bytes compared
  check(averagesTo(batch, mono), 'the stereo staging buffer does not average to the bridge mono');
  const left = Buffer.alloc(2 * count);
  const right = Buffer.alloc(2 * count);
  for (let i = 0; i < count; i++) {
    batch.copy(left, 2 * i, 4 * i, 4 * i + 2);
    batch.copy(right, 2 * i, 4 * i + 2, 4 * i + 4);
  }
  const video = sha(heap.subarray(picture, picture + 256 * 240 * 4));
  return { batch, frame: { count, video, left: sha(left), right: sha(right), mono: sha(mono) } };
}

function capture({ core }) {
  const status = core._lfweb_snapshot_capture();
  check(status === 0, `capture returned ${status}`);
  const at = core._lfweb_snapshot();
  return Buffer.from(core.HEAPU8.slice(at, at + core._lfweb_snapshot_extent()));
}

function restore({ core }, bytes) {
  const at = put(core, bytes);
  const status = core._lfweb_snapshot_restore(at, bytes.length);
  core._free(at);
  return status;
}

// what a capture says about its session: guest units, machine time (the TIME region of the core stream), target and build
function facts(bytes) {
  const text = (at, length) => bytes.toString('latin1', at, at + length).replace(/\0+$/, '');
  const end = bytes.length - SEAL;
  let at = HEAD + HOST_BYTES;
  check(bytes.toString('latin1', at, at + 15) === 'duospool-state\0', 'the capture has no core stream where expected');
  at += 19; // the prefix and the u32 serializer version
  const times = [];
  while (at + 8 <= end) {
    const length = bytes.readUInt32LE(at + 4);
    if (bytes.toString('latin1', at, at + 4) === 'TIME' && length === 8) times.push(bytes.readBigUInt64LE(at + 8));
    at += 8 + length;
  }
  check(at === end && times.length === 1, 'the core stream does not hold exactly one machine time');
  return {
    units: Number(bytes.readBigUInt64LE(AT_UNITS)),
    time: times[0],
    target: text(AT_TARGET, TARGET_BYTES),
    build: text(AT_BUILD, BUILD_BYTES),
  };
}

// the pad by frame number: Button I, then II held across the capture, then I again after it
function pad(number) {
  if (number >= 20 && number <= 39) return 0x01;
  if (number >= 40 && number <= 59) return 0x02;
  if (number >= 70 && number <= 79) return 0x01;
  return 0;
}

// frames first to end-1 under the pad schedule
function run(session, first, end) {
  const frames = [];
  for (let number = first; number < end; number++) frames.push(advance(session, pad(number)).frame);
  return frames;
}

// the frames from the capture point to the end, and what a capture says there
function record(session) {
  const frames = run(session, CAPTURE, END);
  const state = capture(session);
  const { units, time } = facts(state);
  return { frames, units, time, bytes: sha(state) };
}

// the fields in which two recordings differ; a frame field differs when it differs on any frame
function differences(want, got, fields = FIELDS) {
  return fields.filter(field => FRAME_FIELDS.includes(field)
    ? want.frames.length !== got.frames.length || want.frames.some((frame, i) => frame[field] !== got.frames[i][field])
    : want[field] !== got[field]);
}

async function modeContinue(dir, romPath, pcmPath, stateDir) {
  section = 'STEREO';
  const { create, buildId } = await provider(dir);
  const rom = readFileSync(romPath);
  const pcm = readFileSync(pcmPath);
  const stereo = await open(create, rom, DEFAULT);
  const batches = [];
  for (let number = 0; number < 60; number++) batches.push(advance(stereo, 0).batch);
  const module = Buffer.concat(batches);
  check(sameBytes(module, pcm), 'the stereo of the module differs from the native dump');
  const altered = Buffer.from(pcm);
  altered[altered.length >> 1] ^= 1;
  check(!sameBytes(module, altered), 'control: a dump with one byte changed compared equal');
  console.log(`STATES_STEREO ok frames=${batches.length} native=module`);

  mkdirSync(stateDir, { recursive: true });
  for (const config of CONFIGS) {
    section = 'CONTINUE';
    const source = await open(create, rom, config);
    run(source, 0, CAPTURE);
    const state = capture(source);
    const taken = facts(state);
    check(taken.units === CAPTURE, `units=${taken.units} at the capture`);
    check(taken.target === TARGET, 'the capture carries another target');
    check(taken.build === buildId, 'the capture carries another build identifier than provider.json');
    const want = record(source);
    check(want.units === END && want.time > taken.time, `units=${want.units} or machine time did not advance`);
    const fresh = await open(create, rom, config);
    check(restore(fresh, state) === 0, `config=${config} a fresh module refused the state`);
    const differ = differences(want, record(fresh));
    check(differ.length === 0, `config=${config} differs=${differ.join(',')}`);
    console.log(`STATES_CONTINUE ok config=${config} frames=${want.frames.length} units=${want.units} ` +
      `machine_time=${want.time} bytes=${state.length}`);

    // the same comparison with the restore left out: a module that goes on without its state must be told apart
    section = 'CONTROL';
    const cold = await open(create, rom, config);
    const unrestored = differences(want, record(cold));
    check(['video', 'left', 'right', 'mono', 'units', 'time'].every(field => unrestored.includes(field)),
      `config=${config} restore-skipped differs only in ${unrestored.join(',')}`);
    console.log(`STATES_CONTROL ok config=${config} restore-skipped differs=${unrestored.join(',')}`);

    writeFileSync(join(stateDir, `state-${config}.bin`), state);
    writeFileSync(join(stateDir, `expect-${config}.json`), JSON.stringify({ frames: want.frames, end: want.bytes }));
  }
}

async function modeResume(dir, romPath, stateDir) {
  section = 'PROCESS';
  const { create } = await provider(dir);
  const rom = readFileSync(romPath);
  for (const config of CONFIGS) {
    const state = readFileSync(join(stateDir, `state-${config}.bin`));
    const expected = JSON.parse(readFileSync(join(stateDir, `expect-${config}.json`), 'utf8'));
    const session = await open(create, rom, config);
    check(restore(session, state) === 0, `config=${config} the state was refused`);
    const got = record(session);
    const compared = Math.min(got.frames.length, expected.frames.length);
    check(compared === END - CAPTURE, `config=${config} frames compared=${compared}`);
    const differ = differences({ frames: expected.frames, bytes: expected.end }, got, [...FRAME_FIELDS, 'bytes']);
    check(differ.length === 0, `mismatch config=${config} differs=${differ.join(',')}`);
  }
  console.log(`STATES_PROCESS ok configs=${CONFIGS.length} frames=${END - CAPTURE}`);
}

const MODES = { continue: [modeContinue, 4], resume: [modeResume, 3] };

const [mode = '', ...args] = process.argv.slice(2);
if (!Object.hasOwn(MODES, mode) || args.length !== MODES[mode][1]) {
  console.error('usage: node proof-states.mjs continue PROVIDER ROM PCM STATE_DIR | resume PROVIDER ROM STATE_DIR');
  process.exit(2);
}
try {
  await MODES[mode][0](...args);
} catch (error) {
  // no path is printed: a file system error names one in its message, so only its code is shown
  const reason = error instanceof CheckFailed ? error.message
    : `unexpected ${error.code ?? (/[/\\]/.test(error.message) ? error.name : `${error.name}: ${error.message}`)}`;
  console.log(`STATES_${section} FAIL ${reason}`);
  process.exitCode = 1;
}
