# Deferred Items

## GSD progress scope mismatch

- **Found during:** Phase 08 plan completion bookkeeping
- **Issue:** `gsd_run query state.update-progress` declined because `.planning/STATE.md` names milestone `v1.1`, while `.planning/ROADMAP-v1.1.md` has no parser-recognized versioned milestone headings. The existing progress field was left unchanged. The roadmap plan-count update itself succeeded.
- **Suggested resolution:** Reconcile the roadmap heading structure with the `v1.1` state milestone, then rerun `gsd_run query state.update-progress`. The CLI also offers setting the milestone to null, but that would remove the named active milestone and was not chosen here.
- **Reason deferred:** This changes project-level milestone structure and is outside the Phase 08 plan.
