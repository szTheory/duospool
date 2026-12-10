---
status: testing
phase: 12-native-macos-local-play
source: [12-VERIFICATION.md]
started: 2026-12-09T07:05:03Z
updated: 2026-12-09T07:05:03Z
audit_acknowledged:
  milestone: v1.4
  at: 2026-12-09
  gap_snapshot: "testing::scenarios=0"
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
result: skipped
reason: "Deferred follow-up: rendered system NSOpenPanel interaction remains unverified on this host because XCUIAutomation cannot drive its descendants. Owner accepted this platform limitation on 2026-12-09 (WINDOWS.md #6 waived); the production app-side configuration and completion path are proven by the gated seam, and no manual UAT was requested."

### 2. Minimum-window layout and appearance
expected: Status and refusal copy wrap without clipping at 560×420; the guest image is aspect-fitted with nearest-neighbor and a black letterbox; command row and footer re-resolve semantic colors when macOS appearance changes.
result: passed (automated: statusCopyRendersUnclipped in the gated lifecycle refusal path, commit 91187aa; full accessibility value, wrapped-rect height vs live field height, ≤4 lines, 200pt negative control). Dynamic appearance adaptation remains an advisory UI-SPEC warning, not a plan must-have.

## Summary

total: 2
passed: 1
issues: 0
pending: 0
skipped: 1
blocked: 0

## Gaps
