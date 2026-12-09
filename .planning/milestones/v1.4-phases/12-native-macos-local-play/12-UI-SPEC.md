---
phase: "12"
slug: "native-macos-local-play"
status: draft
shadcn_initialized: false
preset: none
created: "2026-12-05"
---

# Phase 12 — UI Design Contract

> Visual and interaction contract for the native macOS local-play host.

---

## Design System

| Property | Value |
|----------|-------|
| Tool | none — native Objective-C and AppKit |
| Preset | not applicable |
| Component library | AppKit system controls only |
| Icon library | none; use visible native text labels |
| Font | macOS system UI font |

There is no web design system or installed third-party component package in this phase. Use standard AppKit windows, buttons, text fields, progress indicator, menus, and drawing. Add no UI or audio dependency.

---

## Spacing Scale

Declared values are AppKit points:

| Token | Value | Usage |
|-------|-------|-------|
| xs | 4pt | Tight icon-free label gaps |
| sm | 8pt | Gaps between adjacent controls |
| md | 16pt | Window content inset and control-row spacing |
| lg | 24pt | Separation between command row and guest view |
| xl | 32pt | Larger view inset when the window grows |
| 2xl | 48pt | Large breathing space around the idle message |
| 3xl | 64pt | Maximum decorative spacing; not needed in the default window |

Exceptions: none. Let AppKit choose intrinsic control dimensions; do not hand-size controls to imitate web components.

---

## Typography

Use the system UI font at these three sizes and two weights. These are text styles; native buttons and menus keep AppKit's intrinsic font metrics.

| Role | Size | Weight | Line Height |
|------|------|--------|-------------|
| Label and status | 11pt | Regular (400) | 1.4 |
| Body | 14pt | Regular (400) | 1.5 |
| Heading | 18pt | Semibold (600) | 1.2 |

---

## Color

The 60/30/10 split applies to the app chrome. The guest image is unmodified media and is not tinted to fit the shell palette.

| Role | Value | Usage |
|------|-------|-------|
| Dominant (60%) | NSColor.windowBackgroundColor | Window and idle surfaces; follows macOS light or dark appearance |
| Secondary (30%) | NSColor.controlBackgroundColor | Native command row and status area |
| Accent (10%) | NSColor.controlAccentColor | Open's native default emphasis and AppKit keyboard focus indication |
| Destructive | NSColor.systemRed | Refusal text only; pair color with explicit status copy |

Accent reserved for: the Open primary action and native keyboard focus indication. Do not apply accent color to the guest image, general status text, or every control.

The guest presentation canvas is black so letterboxing does not add a colored border to guest pixels. Do not add a custom fixed palette; system semantic colors must adapt to the user's appearance and accent settings.

---

## Native Layout and Interaction

- Create one resizable window titled DuoSpool. Use an initial content size of 800 × 600pt and a minimum of 560 × 420pt.
- Keep the hierarchy to a native command row, one flexible guest presentation view, and a compact status footer. The presentation view receives the available space.
- Put Open HuCard… and Reset Guest in the command row. Put Quit in the standard application menu with the standard ⌘Q shortcut. Use ⌘O for Open HuCard… and ⌘R for Reset Guest.
- Open HuCard… is the primary action. Reset Guest is disabled until a guest is active and while an image is being booted or reread for reset. Quit stays available while work is in progress.
- Open a native asynchronous NSOpenPanel for exactly one file and no directories. Type or extension filters are a convenience only; the normal bounded loader decides whether the selected bytes are accepted. Cancel makes no state change.
- Read the selected file without modifying it. Do not display or log its path, add it to a recent-items list, retain a bookmark, or persist a payload copy. Keep the selected URL only in volatile active-session memory so Reset can reopen the same file. After each successful boot, release the temporary read buffer and scoped file access; the admitted ROM state remains only in volatile machine memory. Discard the URL on quit.
- During selection and boot, keep the AppKit event loop responsive and show the native indeterminate progress indicator with the status “Opening image…”. During reset reread and boot, show “Restarting guest…”. Disable both content actions during either operation; keep Quit available.
- After a successful boot, show the guest's latest complete frame. Preserve its source dimensions and aspect ratio, scale to fit without cropping or stretching, use nearest-neighbor interpolation, and fill unused canvas with black. Present no frame until the complete validated frame is prepared.
- A failed, unsupported, malformed, or oversized selection shows the refusal copy below, clears any guest presentation and queued host output, and leaves no guest running. Keep Open HuCard… available for recovery. Do not show a partially loaded frame or stale audio.
- Reset Guest reopens the active-session file URL with a bounded read-only request and starts a fresh machine through the normal loader. It clears held input, prepared video, and queued audio. If reread or boot is refused, show the bounded refusal and leave no guest running. It requires no confirmation because it affects only volatile session state; the selected source file is never written.
- Quit immediately ends the volatile guest session and releases host-owned resources. It requires no confirmation because this phase has no save state or persistent user data.
- Map arrow keys to directions, Z to Button I, and X to Button II while the guest view is active. When the app or guest view loses focus, submit the zero input mask so all held buttons are released.
- Give Open HuCard… and Reset Guest native accessible names, preserve AppKit keyboard focus behavior, and expose status and refusal changes as accessible text announcements. Refusals must not rely on color alone. Label the presentation view as the guest screen.
- Do not show hardware-accuracy, game-compatibility, analog-output, or hardware-timing claims. The image and status are fixture-bounded software evidence.

---

## Copywriting Contract

| Element | Copy |
|---------|------|
| Primary CTA | Open HuCard… |
| Empty state heading | Ready to play |
| Empty state body | Open a HuCard image to begin. |
| Error state | This image cannot be opened. Choose a supported HuCard image. |
| Destructive confirmation | None. Reset and Quit end only volatile session state; no confirmation is shown. |

Use the concise status strings “Ready to play”, “Opening image…”, “Restarting guest…”, and “Running”. Keep refusal copy bounded and never append the selected path or raw parser text. On idle, display the empty-state heading and body in the guest view; on failure, display the error in the status area and leave the guest view clear.

---

## UI Considerations

Applicable state considerations resolved: 6 covered, 0 backstop, 0 unresolved; 2 dismissed with reason.

| Category | Element(s) | Status | Resolution / Reason |
|----------|------------|--------|---------------------|
| Empty / no data | Guest presentation media | ✅ covered | Idle view shows “Ready to play” and “Open a HuCard image to begin.” from the Copywriting Contract. |
| Loading / in-flight | Open and Reset controls; guest presentation media | ✅ covered | Show an AppKit indeterminate progress indicator and “Opening image…” or “Restarting guest…” during bounded asynchronous boot work; disable both content actions until the result is known, keep Quit available, and never present a partial frame. |
| Error / failure | Open control; guest presentation media; status text | ✅ covered | Use the fixed refusal copy from the Copywriting Contract. A refused selection leaves no guest running, clears presentation and queued output, and leaves Open available. |
| Populated / happy path | Guest presentation media | ✅ covered | Draw only a complete validated frame, aspect-fit without crop or stretch, preserve source dimensions, and use a black letterbox. |
| Partial / incomplete | Form and list surfaces | dismissed | This window has no forms or collections. Incomplete video frames are rejected under Error / failure and are never shown as partial data. |
| Overflow / truncation | Status text | ✅ covered | Status and refusal strings are bounded and wrap without truncation. Never include the unbounded selected path or raw parser text. |
| Zero / one / many | List collection | dismissed | The phase has no list or multi-item collection; one selected file is the whole session input. |
| Long text | Status text and control labels | ✅ covered | Control labels and status copy are fixed and concise; status wraps, and arbitrary file paths and parser text are not displayed. |

---

## Registry Safety

| Registry | Blocks Used | Safety Gate |
|----------|-------------|-------------|
| None — native AppKit | None | Not applicable; no registry or third-party blocks are used |

---

## Native References

These official Apple references guide host integration only; they do not establish PC Engine behavior:

- [NSOpenPanel selection](https://developer.apple.com/documentation/appkit/nsopenpanel/allowsmultipleselection)
- [Accessing files from the macOS App Sandbox](https://developer.apple.com/documentation/Security/accessing-files-from-the-macos-app-sandbox)
- [NSView drawing](https://developer.apple.com/documentation/appkit/nsview/draw%28_%3A%29?changes=latest_major)
- [AVAudioSourceNode render block](https://developer.apple.com/documentation/avfaudio/avaudiosourcenode/init%28renderblock%3A%29?changes=_3_1)

---

## Checker Sign-Off

- [ ] Dimension 1 Copywriting: PASS
- [ ] Dimension 2 Visuals: PASS
- [ ] Dimension 3 Color: PASS
- [ ] Dimension 4 Typography: PASS
- [ ] Dimension 5 Spacing: PASS
- [ ] Dimension 6 Registry Safety: PASS
- [ ] Dimension 7 Inventory Provenance: PASS

**Approval:** pending
