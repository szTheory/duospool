---
status: testing
phase: 12-native-macos-local-play
source: [12-VERIFICATION.md]
started: 2026-12-09T07:05:03Z
updated: 2026-12-09T07:05:03Z
---

## Current Test

number: 1
name: Rendered system NSOpenPanel selection
expected: |
  The real one-file panel opens and its Cancel/Open/Go-to-Folder controls drive the production completion handler; a supported fixture boots and a malformed/oversized/unsupported image shows the bounded refusal and recovers.
awaiting: user response

## Tests

### 1. Rendered system NSOpenPanel selection
expected: The real one-file panel opens and its Cancel/Open/Go-to-Folder controls drive the production completion handler; a supported fixture boots and a malformed/oversized/unsupported image shows the bounded refusal and recovers.
result: [pending]

### 2. Minimum-window layout and appearance
expected: Status and refusal copy wrap without clipping at 560×420; the guest image is aspect-fitted with nearest-neighbor and a black letterbox; command row and footer re-resolve semantic colors when macOS appearance changes.
result: [pending]

## Summary

total: 2
passed: 0
issues: 0
pending: 2
skipped: 0
blocked: 0

## Gaps
