# Agent notes for tests/triage

This directory is an authored, public-safe fixture set. Never paste an owner title, path, member
size, digest or id from `.local/` or `.planning/` into it. The ids are `t001`..`t007` and the paths
are invented.

When you change a rule in `scripts/lib/triage-rules.awk`, keep its `# RULE:<name>` marker on the
rule's own line: `scripts/check --stage triage-classify-negatives` deletes that line and requires
the matching code from `EXPECT`. Adding a rule without a control leaves a class unguarded; adding a
control without an `EXPECT` row, or with an `EXPECT` code that does not match what the stage
observed, fails the stage. The `expect-oracle` control proves the table is load-bearing. Every
classifier branch now has a marker and a control, including the two loader-reason branches, the
`real_divergence` probe gate, the lead uniqueness check, the size rule and the embedded-hash rule.

Run the two focused stages, not the full gate, while editing here:

```sh
sh scripts/check --stage triage-classify
sh scripts/check --stage triage-classify-negatives
```

The counts output must never carry an id, a path, a size-shaped number or a 64-hex hash. The privacy
linter enforces each, and the privacy controls prove the linter can go red.
