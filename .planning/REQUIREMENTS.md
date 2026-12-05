# Requirements: DuoSpool

## Milestone v1.3: Installed Consumer Input and Raw Video Feasibility

**Goal:** Prove that a separate consumer of the installed C package can submit logical input after execution starts and inspect raw video through minimal, provisional candidate interfaces, using project-authored fixtures and independent expectations.

### Installed consumer boundary

- [x] **PKG-01:** A maintainer can build and run an independent C consumer against the installed package after the source/build trees are unavailable and the install prefix has been relocated.
- [x] **INPUT-01:** A consumer can submit a logical input level after the machine has stepped, with explicit machine-time ordering, and observe the fixture's independently judged guest response.
- [x] **INPUT-02:** A consumer can release held input with a zero mask and can distinguish invalid or late-update refusal from guest failure; a refused update leaves machine state unchanged.
- [x] **VIDEO-01:** A consumer can receive raw, pre-host-conversion video records through caller-owned bounded storage with explicit capacity units and visible loss/refusal behavior.

### Evidence, rights, and repeatability

- [x] **EVID-01:** The authored fixture and independent consumer distinguish correct-input, no-input, and wrong-input outcomes, and check selected raw-video fields against expectations authored outside the core implementation.
- [x] **EVID-02:** A maintainer can reproduce machine-time bounds, fresh-instance behavior, input release, video capacity/loss, and refusal results without relying on hashes alone or runner-private code paths.
- [x] **RIGHTS-01:** Fixture source, generation recipe, identity, license, and use terms are recorded; generated ROM bytes stay in build scratch and no commercial content, firmware, private saves, or unapproved third-party payload enters the repository or package.
- [x] **GATE-01:** The local `sh scripts/check` gate covers the installed-consumer proof and its negative controls, and reports the added stage cost. No new dependency or CI job is added without measured need and a distinct failure class.

## Future requirements

- A native macOS player with file selection, physical input, focus handling, display/audio devices, and host lifecycle.
- Acceptance using a specific owner-selected game image and owner-confirmed action, expected response, declarations, and machine-time bound.
- Stable public API/ABI compatibility promises or a general replay/input-history contract.
- Hardware timing, analog video, broad game compatibility, or physical-hardware qualification claims.
- SuperGrafx, CD-ROM²/Super CD-ROM², Arcade Card, multitap, or additional regional/revision profiles.
- External CI expansion, publication, release, or third-party content distribution.

## Out of scope for v1.3

- A graphical host, device discovery, wall-clock pacing, audio playback, or a claim of interactive responsiveness.
- Stable API/ABI compatibility. Candidate input and video interfaces exist only to evaluate this consumer seam and may be revised or rejected by the evidence.
- Changes to the selected `pce-hucard-2btn@r1` profile or promotion of assumed/open hardware claims.
- Commercial ROMs, firmware/system cards, third-party fixtures without a separate recorded rights decision, hardware capture, publication, or release.
- A new library dependency or recurring CI job without measured evidence that it catches a distinct failure class at acceptable cost.

## Traceability

| Requirement | Phase | Status |
|-------------|-------|--------|
| PKG-01 | Phase 11 | Complete |
| INPUT-01 | Phase 11 | Complete |
| INPUT-02 | Phase 11 | Complete |
| VIDEO-01 | Phase 11 | Complete |
| EVID-01 | Phase 11 | Complete |
| EVID-02 | Phase 11 | Complete |
| RIGHTS-01 | Phase 11 | Complete |
| GATE-01 | Phase 11 | Complete |
