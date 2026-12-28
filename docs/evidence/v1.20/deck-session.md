# Deck session: one verified install on scratch directories

This note records the measurement behind `scripts/deck-session` (SESSION-01, SESSION-02). All evidence is tier E0: repeatability of
one build on scratch directories. The property proved is the script's own verify-then-install policy: it refuses a release that does
not hold exactly the eleven expected assets, whose sums or same-build proof do not hold, or whose module does not name the release;
a real session backs up the old files and state slots, installs both files by a staged rename, restores both after a failed second
rename, and writes a receipt with no path. It is not a Deck install and not a statement about any device or frontend. No hardware
oracle is used, no title is named, and no claim about a game or a frontend is made.

## Identity

| Input or artifact | Identity |
| --- | --- |
| Revision | 71b4c03c9694f885d7a11c8a74a0fb09c9349605 |
| Host | Darwin arm64, macOS 26.6.2 |
| Date | 2026-12-18 |
| C compiler | Apple clang 21.0.0 (clang-2100.1.1.101) |
| cmake | 4.4.3 |
| ninja | 1.13.2 |
| ca65 / ld65 | V2.18 |

## The run

From a checkout at the revision above:

```sh
sh scripts/check --stage deck-session
```

The stage builds a scratch eleven-name release, runs the good path, then the listed refusals, the restore control and the inertness
proof, each on a fresh copy. It ends green:

```
CHECK deck-session PASS
DECK_SESSION_STAGE ok controls=21
```

`controls=21` counts the good path, the positive relative-directory, same-directory and NUL-bearing-log cases, the listed refusals,
the restore control and the inertness proof. The FIFO control is skipped on a host without `mkfifo`, so the count can be one lower.

## The scratch release

The stage builds it under a `mktemp` directory in the release-preview shape: a generated x86-64 ELF module carrying
`duospool-build id=preview opt=1 test=0` and `duospool-release id=v0.0-preview.1+abcdef123456;`, the other eight packed files, a
`REVISION` holding `tag:`, `short:`, `module_sha256:` and both ok lines, an inner `SHA256SUMS` inside the tarball, and an outer
`SHA256SUMS` over the ten non-`SHA256SUMS` names. The module bytes are deterministic, so the module hash is the same on every run:

```
module   026724d605e89702c944cfe2e5453ca88b1c5deee583b3ea505cca08c6757cd8
.info    5d5b1011dee8850950b0105a29251c7a7770f9af550a8888507e67cb99cf3afd
```

## The good path

The stage seeds an old module, an old `.info`, a `core_info.cache` and two named state slots, then runs the session against scratch
directories:

```sh
sh scripts/deck-session --release RELEASE --core-dir CORES --info-dir INFO --backup-dir BACKUP \
    --state SLOT1 --state SLOT2 --log SESSION.LOG
```

The script prints:

```
DECK_SESSION ok release=v0.0-preview.1 module_sha256=026724d605e89702c944cfe2e5453ca88b1c5deee583b3ea505cca08c6757cd8 info_sha256=5d5b1011dee8850950b0105a29251c7a7770f9af550a8888507e67cb99cf3afd states=2 core_info=backed-up evidence=E0
```

The installed module and `.info` hashes equal the release's, and the five backups hold the seeded bytes: `module.old`, `info.old`,
`core_info.cache.old`, `state-1.old` and `state-2.old`. The cache is byte-identical after the session, so it was backed up and not
invalidated. The receipt holds:

```
release: v0.0-preview.1
module_sha256: 026724d605e89702c944cfe2e5453ca88b1c5deee583b3ea505cca08c6757cd8
info_sha256: 5d5b1011dee8850950b0105a29251c7a7770f9af550a8888507e67cb99cf3afd
installed: 2026-12-18T14:41:34Z
core_info: backed-up, not invalidated
state_backups: 2
log: duospool: first frame frame=0 time=0
log: duospool-release id=v0.0-preview.1+abcdef123456;
```

The stage greps the receipt for the scratch root and the `/Users/`, `/home/` and `/tmp/` prefixes, and requires no match. The
script's own guard also refuses any slash, backslash or drive letter in an extracted log line.

## The refusals

Each runs on a fresh copy of the release and stops before the first rename:

| Case | Result |
| --- | --- |
| `LICENSE-APACHE` removed | exit 1, `DECK_SESSION_ASSET` |
| an extra file added | exit 1, `DECK_SESSION_ASSET` |
| one byte appended to the `.info` | exit 1, `DECK_SESSION_SUM` |
| the digest ok line removed | exit 1, `DECK_SESSION_PROOF` |
| the time ok line removed | exit 1, `DECK_SESSION_PROOF` |
| `module_sha256:` one digit off | exit 1, `DECK_SESSION_BINDING` |
| the module without its release id | exit 1, `DECK_SESSION_BINDING` |
| a named state that does not exist | exit 1, `DECK_SESSION_STATE` |
| a log carrying a device directory | exit 1, `DECK_SESSION_LOG_PATH`; the old module and `.info` are untouched |
| a `SHA256SUMS` FIFO | exit 1, `DECK_SESSION_SUM`, without blocking |
| a receipt directory that does not exist | exit 2, `DECK_SESSION_RECEIPT`; the old module is untouched |
| a backup directory that already holds `module.old` | exit 1, `DECK_SESSION_BACKUP`; the first backup is untouched |
| a backup destination pre-created as a symlink | exit 1, `DECK_SESSION_BACKUP`; the symlink target is untouched |
| a missing `--core-dir` | exit 2 |
| no hash tool on `PATH` | exit 2, `DECK_SESSION_NO_HASH_TOOL` |

Three positive cases sit beside the refusals: a NUL-bearing log with a relative `--log` path succeeds and its receipt holds the real
line, never `Binary file ... matches`; relative directory values succeed even when a log line contains the relative name; and
`--core-dir` and `--info-dir` may be the same directory.

## The partial-install restore

A stub `mv`, first on `PATH`, refuses only the staged `.info` rename and delegates every other call to the real `mv`. The good path
then exits 1 with `DECK_SESSION_INSTALL`, and both old files are back with their seeded hashes. The restore copies with `cp`, so
the stub cannot block it. A permission-based failure is not used, because the Linux gate runs as root and writes through a read-only
directory.

## Dry-run inertness

`--dry-run` with `--core-dir`, `--info-dir` and `--backup-dir` pointing at paths that do not exist exits 0 and prints the dry-run ok
line. A listing of a sentinel tree and the release directory with sizes and mtimes, taken with `stat` (`-c` then `-f`), is identical
before and after, and the nonexistent tree is not created.

## No publisher

`grep -nE '^[[:space:]]*(gh|git|docker|curl|wget)([[:space:]]|$)' scripts/deck-session` prints nothing: the script never publishes,
pushes, tags or uses the network.

## Note on the docs check

This note is not in the `scripts/docs-check` scanned list, like the other v1.20 notes. It records 64-hex hashes and no owner path.
