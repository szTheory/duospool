# Native macOS fixture pacing

DuoSpool's native worker used to rebase its schedule after every late wake-up.
On five fresh runs this added about 79 ms of host time to a 400 ms steady guest
window. The audio ring continued to underflow after startup. The worker now
keeps its periodic deadline after a small overrun and rebases once it is a full
additional period late. The existing ring capacity and render policy apply.

## Before and after

The comparison alternated five fresh runs per build on arm64 macOS 26.6.2,
with the same proof instrumentation, project-authored 0BSD `consumer_io`
fixture, and `pce-hucard-2btn@1` proof bindings. Startup is the first 100 ms of
guest time. Steady state is the following 400 ms. The table shows median and
range, with counts for pooled intervals and ring samples.

| Measure | Original worker | Anchored worker |
|---|---:|---:|
| Steady window, host ms (5 each) | 478.796 (478.189–481.257) | 401.266 (401.187–401.407) |
| Steady chunk interval, ms (1,315 each) | 1.844 (1.532–2.133) | 1.524 (1.206–1.945) |
| Enqueue to first responsive receipt, ms (5 each) | 38.163 (32.669–39.705) | 28.871 (26.719–30.338) |
| Enqueue to first responsive ordinary draw, ms (5 each) | 43.201 (35.981–44.910) | 31.903 (27.653–36.295) |
| Startup underflow, frames per run | 2,200 (2,200–2,200) | 0 (0–0) |
| Steady underflow, frames per run | 8,805 (8,464–8,975) | 106 (0–151) |
| Steady ring occupancy after push, frames (1,315 each) | 512 (170–1,195) | 719 (170–1,373) |
| Device callback request, frames (223 original, 185 anchored) | 1,193 (1,193–1,194) | 1,193 (1,193–1,194) |
| Device callback interval, HAL ms (218 original, 180 anchored) | 10.667 (10.667–10.669) | 10.667 (10.667–10.670) |

Both builds recorded zero steady guest sink loss, ring overflow and steady
mailbox replacements in these samples. The delayed fixture control did replace
the first responsive image and credited the successor. At the shared input push
clock 884,934 and horizon 10,749,042, the nonempty raw prefixes matched across
builds. The comparison covered 7,853,472 video bytes and 447,880 PCM bytes per
run, with FNV-1a digests `bdf9b83ac17d61f4` and `2e40ec8c011db585`
respectively. Other input clocks are excluded from that equivalence claim.
The fake-clock control checks a small late wake-up and the bound on catch-up.

## Reproduce

```sh
sh consumer/build-macos.sh --proof-local pacing
DUOSPOOL_PACING_RUNS=5 sh consumer/build-macos.sh --proof-local pacing-app
```

Run the second command in a macOS GUI session. Its bounded, non-activating app
run reports the first complete frame with the authored cue, the first responsive
main-queue receipt and the first responsive ordinary AppKit draw separately.
The report identifies an unavailable responsive draw or audio endpoint. The
headless run uses synthetic audio. For deterministic ring counter semantics,
run `sh consumer/build-macos.sh --proof-local media`. The ring cases
use synthetic render requests.

The AppKit draw reaches the app's drawing surface. The render callback observes
device-path buffer requests at HAL times. These are E0 host observations for
one fixture and one operating environment. Physical button-to-screen timing,
audible output, and other content are outside the measurement.
