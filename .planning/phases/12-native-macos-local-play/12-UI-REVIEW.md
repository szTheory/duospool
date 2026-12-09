---
phase: "12"
audited: "2026-12-09"
overall_score: 18
screenshots: none
status: advisory
---

# Phase 12 — UI Review

**Audited:** 2026-12-09
**Baseline:** `12-UI-SPEC.md` (status: draft; checker sign-off pending) — native AppKit contract
**Screenshots:** not captured (no browser target; native AppKit host; no Playwright/Chrome capture attempted)
**Interaction captures:** off (workflow.ui_interaction_capture is false; native XCTest evidence is referenced from the phase summaries, not re-run in this audit)

---

## Pillar Scores

| Pillar | Score | Key Finding |
|--------|-------|-------------|
| 1. Copywriting | 3/4 | All contract strings match exactly, but host/audio failures reuse the image-refusal copy. |
| 2. Visuals | 3/4 | Guest canvas is a clear focal point; Open has no default-button emphasis, so the primary action reads as ordinary. |
| 3. Color | 2/4 | Semantic roles are used, but the declared accent role is effectively absent and layer CGColors do not adapt to appearance changes. |
| 4. Typography | 4/4 | Exactly the declared three sizes and two weights; no undeclared typography. |
| 5. Spacing | 3/4 | 4/8/16/24pt tokens are used correctly; the 32pt adaptive inset is unused and `minSize` is frame, not content, size. |
| 6. Experience Design | 3/4 | Strong state coverage, keyboard, focus-loss and accessibility; the real NSOpenPanel remains unverified and host failures are mislabeled. |

**Overall: 18/24**

---

## Top 3 Priority Fixes

1. **Open HuCard… lacks default/accent emphasis** — The primary action renders as an ordinary gray push button, so the window has no visual primary action and the declared 10% accent role is unused. Fix: after `buildWindow`, set `_window.defaultButtonCell = _openButton.cell` (or `_openButton.keyEquivalent = @"\r"`) while keeping Cmd-O on the File menu item, then verify the accent-tinted default bezel in light and dark appearance. (PlayerApp.m:384-390)

2. **Host/audio failures are reported as image refusals** — `runSelectedURL` sets `failure = "audio_start_failed"` (MachineSession.m:1103-1105) and publishes it through `refusalCode` (MachineSession.m:1303); `publishGeneration` maps any non-NULL code to `DSHostRefusalCopy` (MachineSession.m:775), and PlayerApp displays “This image cannot be opened. Choose a supported HuCard image.” (PlayerApp.m:662-666). The user is told the file is bad when the audio device or host buffers failed, and the UI test enshrines that copy for startup failure (UITests.m:701). Fix: carry a typed host-failure reason separate from `publicBootRefusal`; show a bounded host-error string (for example, “Audio output could not start. Check your output device.”) with Open enabled and announce it; reserve the contract refusal copy for loader/boot refusals.

3. **Semantic chrome colors are frozen at launch appearance** — `commands.layer.backgroundColor` and `footer.layer.backgroundColor` are assigned `NSColor.controlBackgroundColor.CGColor` once (PlayerApp.m:415, 456). CALayer does not re-resolve dynamic `NSColor` values when macOS appearance changes, so the command row and footer keep the launch light/dark color while the rest of the window adapts. Fix: use a small NSView subclass that fills with `NSColor.controlBackgroundColor` in `drawRect:` (resolved per appearance) or override `viewDidChangeEffectiveAppearance`/`updateLayer` to re-resolve the CGColor and mark the layer dirty; verify by toggling light/dark while the app is open.

---

## Detailed Findings

### Pillar 1: Copywriting (3/4)

**Conformance found:**
- Primary CTA, controls, statuses and refusal match the contract exactly: `Open HuCard…` (PlayerApp.m:384, 497), `Reset Guest` (PlayerApp.m:391, 500), `Ready to play` (PlayerApp.m:440, 613; MachineSession.m:774), `Opening image…` (PlayerApp.m:531, 628; MachineSession.m:862), `Restarting guest…` (PlayerApp.m:645; MachineSession.m:881), `Running` (PlayerApp.m:695; MachineSession.m:774), and the refusal string (MachineSession.m:23; PlayerApp.m:666).
- Empty-state heading and body are exactly `Ready to play` and `Open a HuCard image to begin.` (PlayerApp.m:195-201).
- No selected path or raw parser text is displayed; refusal copy is bounded.

**Finding (WARNING):** Host/device failures use the content-refusal copy. `DSHostRefusalCopy` is applied to every non-NULL `refusalCode` (MachineSession.m:775), including `audio_start_failed` (1103-1105, 1303) and host-buffer failures. The status then reads “This image cannot be opened. Choose a supported HuCard image.” even though the image was valid. The UI test at UITests.m:701 asserts this same wrong copy for the proof-only audio-start failure, so the defect is currently locked in by the test.

**Minor finding:** `Audio output could not start.` exists only on the `DSAudioOutput alloc` nil path (PlayerApp.m:334), which is effectively unreachable; the real engine-start failure (HostMedia.m:480-520) is instead surfaced as an image refusal.

**Minor finding:** The Open button's accessible label is `Open HuCard` (PlayerApp.m:390) while the visible title is `Open HuCard…`; accessible names should track the visible label.

### Pillar 2: Visuals (3/4)

**Conformance found:**
- The guest presentation view is the flexible, black focal surface; the idle heading (18pt semibold) is the focal point in the empty state (PlayerApp.m:181-202).
- No icon-only buttons exist; the progress spinner has an accessible label (PlayerApp.m:404).
- Hierarchy is carried by 18/14/11pt type, semantic label colors, and the guest canvas.

**Finding (WARNING):** The primary action has no visual emphasis. `_openButton` uses `NSBezelStyleRounded` with a Cmd-O key equivalent (PlayerApp.m:384-387); there is no `keyEquivalent = @"\r"` and no `_window.defaultButtonCell`. AppKit therefore draws an ordinary gray push button, so Open and Reset have no primary/secondary visual distinction beyond ordering and enablement.

**Finding (minor):** The command-row secondary background only spans the `NSStackView` content width (leading 16, trailing <= -16; PlayerApp.m:406-415), not a full-width row. The “command row” reads as floating buttons rather than the secondary surface the color contract describes.

**Minor observation:** The application menu contains only Quit and File > Open/Reset (PlayerApp.m:485-507). It is functional but omits the standard About/Hide/Services items a fully native app menu normally carries; the contract only requires Quit, so this is not a contract failure.

### Pillar 3: Color (2/4)

**Conformance found:**
- Dominant `NSColor.windowBackgroundColor` for the idle surface (PlayerApp.m:179); black for the guest canvas (PlayerApp.m:175, 205); `NSColor.controlBackgroundColor` for the command row and footer (PlayerApp.m:415, 456); `NSColor.systemRedColor` only for refusal text (PlayerApp.m:335, 738); `labelColor`/`secondaryLabelColor` for text (PlayerApp.m:185, 192, 738). The guest image is not tinted.

**Finding (WARNING, contract partially met):** The declared 10% accent role is effectively absent. The UI-SPEC reserves `NSColor.controlAccentColor` for “Open's native default emphasis and AppKit keyboard focus indication.” Because Open is not the default button, no accent is applied to the primary action; only native focus rings use it. The chrome is therefore closer to a dominant/secondary split with 0% accent.

**Finding (WARNING):** Dynamic semantic colors are snapshotted into layers. `commands.layer.backgroundColor = NSColor.controlBackgroundColor.CGColor` (PlayerApp.m:415) and the same assignment on the footer (PlayerApp.m:456) are resolved once at build time. There is no `viewDidChangeEffectiveAppearance` or `updateLayer` handling anywhere in the host. Switching macOS appearance while the app is open leaves the command row and footer at the old color, violating “system semantic colors must adapt to the user's appearance and accent settings.”

**Minor finding:** The secondary 30% surface is limited to the stack-width command row plus the footer; most of the chrome remains the dominant window background. The 60/30/10 split is only nominally met, though the accent and dynamic-color defects are the substantive issues.

### Pillar 4: Typography (4/4)

**Conformance found:**
- Exactly three sizes and two weights are used: 18pt semibold heading (PlayerApp.m:184), 14pt regular body (PlayerApp.m:191), 11pt regular status (PlayerApp.m:446, 737); regular and semibold are the only weights.
- Line-height multiples are 1.2 (heading), 1.5 (body), and 1.4 (status) at PlayerApp.m:182, 189, 735, matching the declared ratios.
- Native buttons and menus keep AppKit intrinsic metrics; no undeclared font sizes or weights were found.

**Observation:** `lineHeightMultiple` is a multiplier of the font's natural line height rather than an absolute CSS-style line height; this is the native equivalent of the declared ratios and is acceptable. No score deduction.

### Pillar 5: Spacing (3/4)

**Conformance found:**
- Declared tokens are used where their roles apply: 4pt command-row vertical insets and status vertical insets (PlayerApp.m:413, 477-478); 8pt stack spacing and status horizontal insets (PlayerApp.m:412, 475-476); 16pt window/guest/footer insets and footer bottom (PlayerApp.m:463-474); 24pt command-row-to-guest separation (PlayerApp.m:469).
- AppKit intrinsic control dimensions are preserved; no web-style fixed control sizing.

**Finding (WARNING):** The `xl` 32pt “larger view inset when the window grows” token is not implemented. The root, guest and footer insets are fixed at 16pt at every window width (PlayerApp.m:463-473), so a 1440pt-wide window keeps the same 16pt inset rather than expanding to 32pt.

**Finding (minor):** `_window.minSize = NSMakeSize(560.0, 420.0)` (PlayerApp.m:375) sets the **frame** minimum, not the content minimum. The content minimum is therefore roughly 560 × 392pt including the title bar. If the contract's 560 × 420 is intended as content size, use `_window.contentMinSize` or derive `minSize` from content plus title bar.

**Finding (minor):** `_statusField.preferredMaxLayoutWidth = 720.0` (PlayerApp.m:449) is an arbitrary text-layout width not in the spacing scale and does not track the window width. The fixed status/refusal strings still fit, but the value is unexplained and can force early wrapping on wide windows.

**Finding (minor):** The `2xl` 48pt “large breathing space around the idle message” token is not used as a token; the idle block is vertically centered with a fixed 8pt heading/body gap (PlayerApp.m:197-202). Centering provides ample space in practice, so this is low impact.

**Finding (minor):** The command/footer `heightAnchor >= 28` and guest `heightAnchor >= 100` (PlayerApp.m:466, 474, 479) are hand-set minimums not in the spacing scale. They are layout minimums rather than component sizing, so the impact is low.

### Pillar 6: Experience Design (3/4)

**Conformance found:**
- Empty state: `showIdleMessage` draws the contract heading/body and sets the guest view's accessibility value (PlayerApp.m:161-167).
- Loading: the indeterminate spinner is shown with `Opening image…` or `Restarting guest…`, both content actions are disabled, and Quit remains available (PlayerApp.m:531, 645, 749-757; MachineSession.m:862, 881).
- Error/refusal: the fixed refusal copy is shown in red with explicit text, the guest view is cleared, Open is re-enabled, Reset is disabled, and the progress indicator stops (PlayerApp.m:662-676). Refusals do not rely on color alone.
- Populated/running: `Running` status, frame publication, and Reset enablement (PlayerApp.m:677-699).
- Disabled/destructive states: Reset is disabled until a guest is active and during boot/reset; Reset and Quit have no confirmation, as the contract requires (PlayerApp.m:398, 632-647, 953-982).
- Input: arrows map to direction bits, Z/X to Button I/II, chords are preserved, repeats are ignored, and focus loss (window resign-key, app resign-active, guest resign-first-responder) submits a zero mask (PlayerApp.m:43-104, 323-328, 1008-1012).
- Accessibility: native labels for Open/Reset/Guest screen/Host status, a labelled progress indicator, and `NSAccessibilityAnnouncementRequestedNotification` for status and refusal changes (PlayerApp.m:388-405, 421-452, 742-746).
- Quit during work uses `NSTerminateLater` and completes the session stop before replying (PlayerApp.m:953-982).

**Finding (WARNING, verification limitation):** The central real `NSOpenPanel` interaction has no passing automated evidence on this host. `ui-proof.sh` selects only `testAppSidePickerProofSeam` (`--run-app-seam`, ui-proof.sh:248) and `testNativeLocalPlayLifecycle` (`--run-ui`, ui-proof.sh:250). The real-panel test `testPickerStatusRefusalAndUnsupportedRecovery` (UITests.m:779) is not selected by either gate mode and was recorded in the 12-02 summary as `gui_or_automation_unavailable`. The production panel code is a standard asynchronous `beginWithCompletionHandler:` flow (PlayerApp.m:567-572) and looks correct, but rendered-panel interaction is a verification gap, not a pass. This caps the pillar at 3.

**Finding (WARNING):** Host/device failure is presented as image refusal (same root cause as Pillar 1). The state semantics tell the user to choose a different image when the actual failure is audio/device, and Open remains enabled to retry a file that cannot fix the failure.

**Finding (minor):** The “status wraps without truncation” requirement is weakly checked. `statusFitsWindow` (UITests.m:449-462) only asserts that the status field's frame is inside the window and has non-zero size; it does not assert that the attributed text is not clipped. With the fixed short strings and 4-line word wrapping the risk is low, but there is no text-clipping or visual assertion.

**Finding (minor):** The progress indicator's accessibility label is fixed to `Loading image` (PlayerApp.m:404) even when the visible status is `Restarting guest…`. A VoiceOver user hears the wrong operation during reset.

**Finding (minor):** `testPickerStatusRefusalAndUnsupportedRecovery` remains compiled and is the only real-panel test. `ui-proof.sh` leaves the selector empty for the generic `--run` mode, which would run all tests including the known-unavailable real-panel case. No public mode selects `--run`, but the latent all-tests path is a trap; gate it explicitly or remove it from the scheme.

---

## Verification Limitations

- **No screenshots or interaction captures were possible.** This phase is a native Objective-C/AppKit host; there is no browser target and no Playwright/Chrome capture was attempted. Pillars 2, 3, 4 and 5 are code-derived, not pixel-verified. They are scored as findings, not passes.
- **The real NSOpenPanel is unverified.** The gate exercises the production app-side panel configuration and completion path through a proof seam; it does not drive the rendered system panel. This is recorded in the summaries and README.md:132-135.
- **Native XCTest results were not re-run during this audit.** The summaries record passing tracer, fixture, media, UI lifecycle and negative-control stages; this audit did not independently reproduce them. The review therefore separates recorded evidence from code inspection.
- **The UI-SPEC is draft/pending.** Its checker sign-off is pending, so this audit compares against a draft contract; the findings are against that contract as written.
- **The 60/30/10 split is estimated from code, not measured from a render.** No screenshot or color-sampling evidence exists.
- **Status clipping is not proven.** The existing test checks frame containment only; the fixed strings are short enough that clipping is unlikely, but it is not asserted.

**Registry audit:** not applicable — no `components.json`, no shadcn, and the UI-SPEC declares “None — native AppKit” with no third-party registries.

---

## Files Audited

- `.planning/phases/12-native-macos-local-play/12-UI-SPEC.md`
- `.planning/phases/12-native-macos-local-play/12-CONTEXT.md`
- `.planning/phases/12-native-macos-local-play/12-01-PLAN.md` … `12-05-PLAN.md`
- `.planning/phases/12-native-macos-local-play/12-01-SUMMARY.md` … `12-05-SUMMARY.md`
- `consumer/macos/PlayerApp.m` (full read; UI construction, states, copy, drawing, input, accessibility, quit)
- `consumer/macos/PlayerHost.h` (full read)
- `consumer/macos/MachineSession.m` (status/refusal publication, audio start/failure, teardown paths)
- `consumer/macos/HostMedia.m` (audio error strings, letterbox publication)
- `consumer/macos/AudioRender.c`, `consumer/macos/AudioRender.h` (callback boundary)
- `consumer/macos/UITests.m` (lifecycle, picker seam, real-panel test, layout helpers)
- `consumer/macos/FixtureTests.m`, `consumer/macos/MediaTests.m` (referenced for evidence scope)
- `consumer/macos/ui-proof.sh` (XCTest selectors, watchdog, scratch handling)
- `consumer/build-macos.sh` (Info.plist, LSUIElement, app bundle)
- `scripts/consumer-proof`, `scripts/check` (native-host dispatch and gate expectations)
- `README.md` (native local-play section, controls, prerequisites, evidence limits)
- `.planning/ui-reviews/.gitignore` (created by the audit gate)
