// SPDX-License-Identifier: Apache-2.0
// SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
//
// proof-states.mjs - save states on the built provider module, for what LibFuturo's `fp run` cannot show: both stereo channels (the
// bridge gives mono), guest units and machine time (not exported, so read from the bytes of a capture), a second process, the
// refusals and the cost of a capture. proof.sh runs it on lf_resume, whose picture and sound change every frame. Every result is
// E0 repeatability evidence only.
//
// usage: node proof-states.mjs continue PROVIDER ROM PCM STATE_DIR   PCM is the native `fitcheck --dump-pcm` of ROM
//        node proof-states.mjs resume PROVIDER ROM STATE_DIR         restores what `continue` wrote, in its own process
//        node proof-states.mjs refuse PROVIDER OTHER_PROVIDER ROM OTHER_ROM NATIVE_DIR
//                                     OTHER_PROVIDER is another build; NATIVE_DIR holds `fitcheck --continuation-write` states
//        node proof-states.mjs cost PROVIDER ROM                     times capture and restore; no figure is a threshold
// exit : 0 pass | 1 a check failed, with a `STATES_<NAME> FAIL <reason>` line | 2 usage
// No path is printed.
import { createHash } from 'node:crypto';
import { mkdirSync, readdirSync, readFileSync, writeFileSync } from 'node:fs';
import { arch, cpus, loadavg, platform } from 'node:os';
import { join, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const PROFILE = 'duospool-pce-hucard-2btn-v1';
const DEFAULT = 'duospool-hucard-default';
const PC_ENGINE = 'duospool-hucard-pc-engine';
const CONFIGS = [DEFAULT, PC_ENGINE];
const TARGET = 'wasm64-emscripten';
const SESSION_BOUND = 1000000; // the adapter's DS_LF_MAX_GUEST_UNITS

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

// a copy of a capture with its seal computed again. The seal detects damage and is not authentication.
function reseal(bytes) {
  const out = Buffer.from(bytes);
  createHash('sha256').update(out.subarray(0, out.length - SEAL)).digest().copy(out, out.length - SEAL);
  return out;
}

// a copy of a capture with one zero-padded text field rewritten, resealed
function retagged(bytes, at, length, text) {
  const out = Buffer.from(bytes);
  out.fill(0, at, at + length);
  out.write(text, at, 'latin1');
  return reseal(out);
}

// the capture a fresh module takes after CAPTURE frames
async function stateOf(create, rom, config) {
  const session = await open(create, rom, config);
  run(session, 0, CAPTURE);
  return capture(session);
}

// Offers each [name, bytes, status] to a live session beside a control session that sees none of them. Each must give its status and
// leave the capture of the live session as it was, and the two sessions must then go on alike for 30 frames.
async function refusedInLockstep(create, rom, config, inputs) {
  const live = await open(create, rom, config);
  const control = await open(create, rom, config);
  for (const session of [live, control]) {
    for (let number = 0; number < 10; number++) advance(session, 0x02);
  }
  const held = capture(live);
  let ran = 0;
  for (const [name, bytes, expected] of inputs) {
    const status = restore(live, bytes);
    check(status === expected, `${name} config=${config} status=${status} expected=${expected}`);
    check(capture(live).equals(held), `${name} config=${config} changed the live session`);
    ran++;
  }
  const differ = differences({ frames: run(control, 10, 40) }, { frames: run(live, 10, 40) }, FRAME_FIELDS);
  check(differ.length === 0, `config=${config} after the refusals the sessions differ in ${differ.join(',')}`);
  check(capture(live).equals(capture(control)), `config=${config} after the refusals the captures differ`);
  return { live, control, ran };
}

async function modeRefuse(dir, otherDir, romPath, otherRomPath, nativeDir) {
  section = 'REFUSAL';
  const { create, buildId } = await provider(dir);
  const rom = readFileSync(romPath);
  const good = await stateOf(create, rom, DEFAULT);
  // A whole state of another session, accepted where it belongs: one that is empty or cut short would be refused for that instead.
  const foreign = async (content, config) => {
    const state = await stateOf(create, content, config);
    check(state.length === good.length, `a foreign state has ${state.length} bytes`);
    check(restore(await open(create, content, config), state) === 0, 'a matching instance refused a foreign state');
    return state;
  };
  const otherConsole = await foreign(rom, PC_ENGINE);
  const otherContent = await foreign(readFileSync(otherRomPath), DEFAULT);
  const flipped = at => {
    const out = Buffer.from(good);
    out[at] ^= 1;
    return out;
  };
  const extended = count => Buffer.concat([good, Buffer.alloc(count)]);
  const { live, control, ran } = await refusedInLockstep(create, rom, DEFAULT, [
    ['flip-magic', flipped(0), 1],
    ['flip-format', flipped(8), 1],
    ['flip-total-length', flipped(20), 1],
    ['flip-host-magic', flipped(HEAD), 1],
    ['flip-units', flipped(AT_UNITS), 1],
    ['flip-core-stream', flipped(50000), 1],
    ['flip-seal', flipped(good.length - 1), 1],
    ['short-by-one', good.subarray(0, good.length - 1), 1],
    ['half', good.subarray(0, good.length >> 1), 1],
    ['one-byte', good.subarray(0, 1), 1],
    ['empty', good.subarray(0, 0), 1],
    ['trailing-1', extended(1), 3],
    ['trailing-4096', extended(4096), 3],
    ['over-8-MiB', extended(8 * 1024 * 1024), 3],
    ['other-console', otherConsole, 1],
    ['other-content', otherContent, 1],
  ]);
  check(ran === 16, `cases=${ran}, expected 16`);

  // before a load there is nothing to restore into or to capture
  const unloaded = await open(create, rom, DEFAULT, { load: false });
  check(restore(unloaded, good) === 1, 'before a load a restore was not refused');
  check(unloaded.core._lfweb_snapshot_capture() === 1, 'before a load a capture was not refused');
  check(unloaded.core._lfweb_snapshot_size() === -1, 'before a load a state size was given');

  // the comparisons of the lockstep can fail: the good state does change the live session
  const before = capture(live);
  check(restore(live, good) === 0, 'control: the good state was refused');
  check(!capture(live).equals(before), 'control: the restore left the capture as it was');
  const moved = differences({ frames: run(control, 40, 70) }, { frames: run(live, 40, 70) }, FRAME_FIELDS);
  check(['video', 'left', 'right'].every(field => moved.includes(field)),
    `control: the restored session differs only in ${moved.join(',')}`);
  console.log(`STATES_REFUSAL ok cases=${ran}`);

  // These states pass the core restore; the adapter's check of its host block is what refuses them.
  section = 'OTHER_BUILD';
  const other = await provider(otherDir);
  check(other.buildId !== buildId, 'build identifiers must differ');
  const theirs = await stateOf(other.create, rom, DEFAULT);
  check(facts(theirs).build === other.buildId, 'the other module does not stamp its own identifier');
  await refusedInLockstep(create, rom, DEFAULT, [['other-build', theirs, 1]]);
  await refusedInLockstep(other.create, rom, DEFAULT, [['other-build', good, 1]]);
  // The identifier is the only reason: the state with that field rewritten is accepted, and sealed again unchanged it is refused.
  // This also shows that the seal is not authentication: whoever can edit a state can seal it again.
  for (const [into, state, mine] of [[create, theirs, buildId], [other.create, good, other.buildId]]) {
    check(reseal(state).equals(state), 'control: sealing an unchanged state again changed it');
    check(restore(await open(into, rom, DEFAULT), reseal(state)) === 1, 'control: the unchanged state was accepted');
    check(restore(await open(into, rom, DEFAULT), retagged(state, AT_BUILD, BUILD_BYTES, mine)) === 0,
      'control: the state with the identifier rewritten was refused');
  }
  console.log('STATES_OTHER_BUILD ok');

  section = 'OTHER_TARGET';
  const names = readdirSync(nativeDir);
  const native = CONFIGS.map(config =>
    [config, names.filter(name => name.startsWith(`state-${config}-`) && name.endsWith('.bin')).sort()]);
  const counts = native.map(([, files]) => files.length);
  check(counts.every(count => count === 4), `expected 8 native states, 4 per configuration, found ${counts.join('+')}`);
  let refused = 0;
  for (const [config, files] of native) {
    const states = files.map(name => [name, readFileSync(join(nativeDir, name))]);
    for (const [name, state] of states) {
      const taken = facts(state);
      check(taken.build === buildId, `${name} carries another build identifier`);
      check(taken.target !== '' && taken.target !== TARGET, `${name} does not carry another target`);
    }
    const lockstep = await refusedInLockstep(create, rom, config, states.map(([name, state]) => [name, state, 1]));
    refused += lockstep.ran;
    // A control that the target field is the only reason. It is not a claim that a native state loads in the module.
    for (const [name, state] of states) {
      check(restore(await open(create, rom, config), retagged(state, AT_TARGET, TARGET_BYTES, TARGET)) === 0,
        `control: ${name} was refused with the target rewritten`);
    }
  }
  check(refused === 8, `native states refused=${refused}`);
  console.log(`STATES_OTHER_TARGET ok files=${refused}`);

  // the declared session bound travels with a state: shown on the module with the counter set by hand
  section = 'LIMIT';
  for (const [units, advances] of [[SESSION_BOUND - 1, 1], [SESSION_BOUND - 2, 2]]) {
    const counted = Buffer.from(good);
    counted.writeBigUInt64LE(BigInt(units), AT_UNITS);
    const session = await open(create, rom, DEFAULT);
    check(restore(session, reseal(counted)) === 0, `units=${units} the state was refused`);
    for (let number = 1; number <= advances; number++) {
      check(session.core._lfweb_advance(0) > 0, `units=${units} advance ${number} failed`);
    }
    check(session.core._lfweb_advance(0) === -1, `units=${units} the session went past the bound`);
  }
  console.log(`STATES_LIMIT ok stop=${SESSION_BOUND}`);
}

async function modeCost(dir, romPath) {
  section = 'COST';
  const WARM_UP = 50;
  const SAMPLES = 1000;
  const { create } = await provider(dir);
  const rom = readFileSync(romPath);
  // one timed call that must succeed: the time of a refused call is no cost figure
  const timed = call => {
    const start = performance.now();
    const status = call();
    const milliseconds = performance.now() - start;
    check(status === 0, `a timed call returned ${status}`);
    return milliseconds;
  };
  const session = await open(create, rom, DEFAULT);
  run(session, 0, CAPTURE);
  const state = capture(session);

  // control: on an instance with nothing loaded the same helper must throw, for both calls
  const { core: unloaded } = await open(create, rom, DEFAULT, { load: false });
  const there = put(unloaded, state);
  for (const call of [() => unloaded._lfweb_snapshot_capture(), () => unloaded._lfweb_snapshot_restore(there, state.length)]) {
    let threw = false;
    try {
      timed(call);
    } catch (error) {
      threw = error instanceof CheckFailed;
    }
    check(threw, 'control: a call before a load was timed as a success');
  }

  const { core } = session;
  const at = put(core, state);
  const captures = [];
  const restores = [];
  for (let number = 0; number < WARM_UP + SAMPLES; number++) {
    const capturing = timed(() => core._lfweb_snapshot_capture());
    const restoring = timed(() => core._lfweb_snapshot_restore(at, state.length));
    if (number >= WARM_UP) {
      captures.push(capturing);
      restores.push(restoring);
    }
  }
  const spread = values => {
    const sorted = [...values].sort((a, b) => a - b);
    const rank = q => sorted[Math.ceil(q * sorted.length) - 1].toFixed(3);
    return `min=${sorted[0].toFixed(3)} p50=${rank(0.5)} p95=${rank(0.95)} p99=${rank(0.99)} max=${rank(1)}`;
  };
  console.log(`CAPTURE_COST cpu="${cpus()[0].model}" platform=${platform()} arch=${arch()} node=${process.version} ` +
    `load=${loadavg().map(value => value.toFixed(1)).join(',')} state_bytes=${state.length} n=${captures.length} frames_between=0 ` +
    `capture_ms ${spread(captures)} restore_ms ${spread(restores)}`);
}

const MODES = { continue: [modeContinue, 4], resume: [modeResume, 3], refuse: [modeRefuse, 5], cost: [modeCost, 2] };

const [mode = '', ...args] = process.argv.slice(2);
if (!Object.hasOwn(MODES, mode) || args.length !== MODES[mode][1]) {
  console.error('usage: node proof-states.mjs continue PROVIDER ROM PCM STATE_DIR | resume PROVIDER ROM STATE_DIR | ' +
    'refuse PROVIDER OTHER_PROVIDER ROM OTHER_ROM NATIVE_DIR | cost PROVIDER ROM');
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
