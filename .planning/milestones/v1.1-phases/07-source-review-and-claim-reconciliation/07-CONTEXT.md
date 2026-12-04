# Phase 7: Source Review and Claim Reconciliation - Context

**Gathered:** 2026-12-03
**Status:** Ready for planning

<domain>
## Phase Boundary

Review the PSG clock and period claim chain for `pce-hucard-2btn@r1`, bounded to `LED-AUD-0001` and `LED-AUD-0006`. Reconcile their wording and limits against the cited HuC6280 PSG and hardware manual pages, record exact source identity and PDF/printed-page mapping, and make unknown source provenance visible. Keep both entries assumed and `psg_tick_divisor` open unless the reviewed source actually establishes more. Do not claim physical pitch, hardware qualification, or a hardware clock measurement.

</domain>

<decisions>
## Implementation Decisions

### Claim set
- Review `LED-AUD-0001` and `LED-AUD-0006`. The owner selected this PSG-period set by saying “follow ur recs” after the alternatives were presented; it feeds Phase 8's independent diagnostic decision.
- Review every clause of `LED-AUD-0006`, including channel, noise, and LFO period relations. A later diagnostic can support only clauses it independently judges.

### Source identity and rights
- Use the HuC6280 Hardware Manual and HuC6280 PSG Manual bytes at MiSTer repository commit `827d45f45799b8ab3a536510847f2108a92e81bd`; the downloaded SHA-256 values match `fixtures/lib/TOOLS.md`.
- Preserve unknown publisher, edition, scan origin, and redistribution rights. Do not add scans or copied manual text to the repository or CI. The community host does not establish permission.
- The selected pages are H8-23 (PDF page 26), P8-9 (PDF page 11), and P8-12 (PDF page 14), using the page offsets already recorded in `fixtures/lib/TOOLS.md`.

### Claim and evidence boundaries
- Keep the claims `assumed`; the manual formulas and the model's agreement with them do not establish the actual console clock or the open profile divisor.
- Leave `psg_tick_divisor` open. No physical capture, profile revision, pitch claim, or timing-accuracy claim is in scope.

### Review record
- Add a compact phase-scoped source-review record that links the two ledger entries to the existing source identity and page-citation records. Record the reviewed page mapping, reconciliation, status decision, reviewer/date, and limitations without reproducing manual pages or text.
- Keep the ledger as the canonical claim/status record; do not create a second profile inventory or new dependency.

### Decided autonomously
- Pin the reviewed manual URLs to the current upstream repository commit while preserving the recorded byte hashes; this is a reversible provenance improvement and keeps the review reproducible.

### the agent's Discretion
- Exact review-record table layout, local link syntax, and narrow wording edits needed to make the existing claims match the page evidence.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `ledger/entries/LED-AUD-0001.toml` and `LED-AUD-0006.toml` are the canonical claims and limits.
- `fixtures/lib/TOOLS.md` records manual URLs, byte counts, hashes, and printed-label/PDF-page offsets; `fixtures/lib/cites.txt` records page-image reads and short facts.
- `tests/conformance/cases/psg_pure_function.toml` and `audio_tone_sel0.toml` cover existing PSG period observations.

### Established Patterns
- Ledger entries distinguish `FACT`, `REPORT`, and `UNKNOWN`, state unresolved disagreements, and include `withheld` limits.
- `scripts/ledger-check` and `scripts/fixture-lint` validate record structure and links, but they do not decide whether a page was interpreted correctly.
- Manual scans are read from scratch storage and excluded from repository and CI inputs.

### Integration Points
- Source identity and page mapping connect the selected ledger entries to `fixtures/lib/TOOLS.md` and `fixtures/lib/cites.txt`.
- The phase review record will be linked from the ledger entries; Phase 8 will use the reviewed formulas only as one input to its independent-verdict assessment.

</code_context>

<specifics>
## Specific Ideas

Keep the distinction explicit between the machine's OSC1 master-clock units and the manual's PSG `fmaster = OSC1/3`. P8-9 gives the channel, noise, and LFO equations; H8-23 identifies CLKP as OSC1/3; P8-12 provides A4 and C1 frequency-table cross-checks at 7.16 MHz.

</specifics>

<deferred>
## Deferred Ideas

Physical oscillator measurement, hardware qualification, closing `psg_tick_divisor`, PSG pitch claims, and any change to profile revision or broader PC Engine support.

</deferred>
