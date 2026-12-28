// SPDX-License-Identifier: Apache-2.0
// SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
// The shared host uses numeric offsets; wasm64 exports take i64 pointers.
export function facade(raw) {
  // The module's own functions, taken before the wrappers below replace them on the module. A host can then wrap a wrapper in turn
  // (`fp run` does, to record statuses) without a wrapper calling itself. Heap views are read live from `raw`: memory can grow.
  const native = { ...raw };
  let lastSamples = 0;
  let hasFrame = false;
  function integer(value, label) {
    if (typeof value === 'bigint') {
      if (value < 0n || value > BigInt(Number.MAX_SAFE_INTEGER)) throw new RangeError(label);
      return Number(value);
    }
    if (!Number.isSafeInteger(value) || value < 0) throw new RangeError(label);
    return value;
  }
  function span(pointer, length, alignment = 1) {
    const p = integer(pointer, 'pointer');
    const n = integer(length, 'length');
    if ((p === 0 && n !== 0) || p % alignment || p > raw.HEAPU8.length || n > raw.HEAPU8.length - p) throw new RangeError('heap span');
    return p;
  }
  function cstring(pointer) {
    const value = integer(pointer, 'pointer');
    if (!value) return 0n;
    const p = span(value, 1);
    if (raw.HEAPU8.indexOf(0, p) < 0) throw new RangeError('unterminated string');
    return BigInt(p);
  }
  function output(pointer, length, alignment = 1) {
    const p = span(pointer, length, alignment);
    if (!p || !length) throw new RangeError('unavailable output');
    return p;
  }
  const wrappers = {
    _malloc: n => integer(native._malloc(BigInt(integer(n, 'allocation size'))), 'allocation result'),
    _free: p => native._free(BigInt(span(p, 0))),
    _lfweb_create: (p, c) => { lastSamples = 0; hasFrame = false; return native._lfweb_create(cstring(p), cstring(c)); },
    _lfweb_destroy: () => { lastSamples = 0; hasFrame = false; return native._lfweb_destroy(); },
    _lfweb_load: (p, n) => { hasFrame = false; lastSamples = 0; return native._lfweb_load(BigInt(span(p, n)), BigInt(integer(n, 'length'))); },
    _lfweb_media_import: (p, n) => native._lfweb_media_import(BigInt(span(p, n)), BigInt(integer(n, 'length'))),
    _lfweb_snapshot_restore: (p, n) => native._lfweb_snapshot_restore(BigInt(span(p, n)), BigInt(integer(n, 'length'))),
    _lfweb_advance: buttons => { const b=integer(buttons, 'buttons'); if (b > 0xffffffff) throw new RangeError('buttons'); lastSamples = native._lfweb_advance(b); hasFrame = lastSamples >= 0; return lastSamples; },
    _lfweb_video: () => { if (!hasFrame) throw new RangeError('unavailable output'); return output(native._lfweb_video(), native._lfweb_width() * native._lfweb_height() * 4); },
    _lfweb_audio: () => output(native._lfweb_audio(), Math.max(0, lastSamples) * 2, 2),
    _lfweb_media: () => { const n = native._lfweb_media_extent(), p = span(native._lfweb_media(), n); if (n && !p) throw new RangeError('null media'); return p; },
    _lfweb_snapshot: () => { const n = native._lfweb_snapshot_extent(), p = span(native._lfweb_snapshot(), n); if (n && !p) throw new RangeError('null snapshot'); return p; },
    UTF8ToString: p => { cstring(p); return native.UTF8ToString(integer(p, 'pointer')); },
    stringToUTF8: (s, p, n) => native.stringToUTF8(s, span(p, n), integer(n, 'length')),
  };
  for (const name of ['core_id', 'core_version', 'build_id', 'profile_id', 'configuration_id', 'media_identity']) {
    wrappers[`_lfweb_${name}`] = () => {
      const p = integer(native[`_lfweb_${name}`](), name);
      cstring(p);
      return p;
    };
  }
  return Object.assign(raw, wrappers);
}
