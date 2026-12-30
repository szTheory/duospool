// SPDX-License-Identifier: Apache-2.0
// SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
//
// probe-states.mjs - does a built provider module have save states? LibFuturo decides it with one capture after a load; this probe
// does the same and also restores what it captured. build-provider.sh writes the answer into provider.json and proof.sh asks again.
//
// usage: node probe-states.mjs MODULE_DIR RESULT_FILE
// exit : 0 RESULT_FILE holds true or false | 1 the module did not load or could not be probed | 2 usage
import { writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const [moduleDir, resultFile] = process.argv.slice(2);
if (!moduleDir || !resultFile) {
  console.error('usage: node probe-states.mjs MODULE_DIR RESULT_FILE');
  process.exit(2);
}
// 256 KiB of zeros is a loadable image, so no ROM is needed
const CONTENT_BYTES = 262144;

try {
  const { default: create } = await import(pathToFileURL(join(resolve(moduleDir), 'pce-module.mjs')).href);
  const core = await create({});
  const created = core._lfweb_create(0, 0); // the compile-time profile and configuration
  if (created !== 0) throw new Error(`lfweb_create returned ${created}`);
  const content = core._malloc(CONTENT_BYTES);
  core.HEAPU8.fill(0, content, content + CONTENT_BYTES);
  const loaded = core._lfweb_load(content, CONTENT_BYTES);
  if (loaded !== 0) throw new Error(`lfweb_load returned ${loaded}`);
  core._free(content);
  let supported = core._lfweb_snapshot_size() > 0 && core._lfweb_snapshot_capture() === 0;
  if (supported) {
    // copied out before the next allocation: memory can grow and move the heap
    const at = core._lfweb_snapshot();
    const state = core.HEAPU8.slice(at, at + core._lfweb_snapshot_extent());
    const copy = core._malloc(state.length);
    core.HEAPU8.set(state, copy);
    supported = core._lfweb_snapshot_restore(copy, state.length) === 0;
    core._free(copy);
  }
  writeFileSync(resultFile, String(supported));
} catch (error) {
  console.error(`probe-states: ${error.message}`);
  process.exit(1);
}
