# Unchanged interactive explain reviews

GI#663 / RM#157, 30 December 2026. This implements the selected slice from the
[alpha.20 investigation](explain-startup-alpha20.md). Reopening an unchanged
successful function review validates its inputs and reuses its presentation
model. First visits and edits still require preparation. Text explain, compiler
checking and VM execution contracts are unchanged. No release is allocated.

## Input and storage contract

The launcher enables a single private, disposable cache entry automatically.
`tools/explain/model.panack` owns the existing presentation records;
`cache_codec.panack` bounds and decodes them; `cache.panack` validates inputs and
publishes atomically. Normal cache failure is an ordinary miss. Failed and partial
reviews are not stored. See the [user controls](../../../tools/explain/README.md#reopening-an-unchanged-function).

The key includes the selected function, resolved entry/project/library roots,
raw root/library spelling used by presentation, exact explorer/compiler/VM paths
and bytes, and every dependency path and source byte. Source text is reread; it
is not restored from the model. The decoder validates UTF-8, counts, field sizes,
EOF, source membership, offsets and actual line/column coordinates. Coordinate
validation scans each referenced source prefix once, not once per decision.

The existing standalone loader resolves imports to exact paths: project imports
under the project root, stdlib imports under the library root, and relative
imports beside their owner. It does not search directories or read package
manifests/locks. Therefore an added unrelated filename cannot shadow an unchanged
import; unchanged source bytes preserve the dependency closure. This is the
resolution contract checked during implementation, refining the investigation's
conditional manifest/directory requirement. Future project-aware resolution must
extend this cache protocol before reuse is allowed.

The implementation uses existing non-following bounded reads and atomic writes.
The source budget is 256 paths and 8 MiB total; model size is at most 8 MiB, with
4096 sections, 20000 total decisions and 64 origins per decision. A cache entry
is at most 9 MiB. Inputs exceeding the supported cache bounds prepare normally.
The launcher requires an owner-only 0700 directory and refuses linked cache paths;
cache roots inside project/library roots are disabled. The envelope checksum
checks corruption; it is not authentication of a cache supplied by someone else.
This is local, user-private storage, following the compilation-cache trust model.

Before publishing, hash the original loaded source snapshot and reread all its
files and the tools. Before replay, validate the inputs, decode the model, then
recheck inputs and tools. A mismatch declines reuse/publication. These are repeated
observations, not an atomic filesystem snapshot during arbitrary concurrent edits.
The write path avoids decoding the same source text again; this removed the
initial prototype's excessive uncached overhead without dropping validation.

## Measurements against the proposed targets

Apple M5 Pro, macOS 26.5 arm64, installed alpha.20 VM/compiler, bytecode v10.
The source workloads and installed tools are the same as the investigation.
Candidate explorer SHA-256:
`b040377404adb775eb4e4cb0531c3de591f30bc7a0e12f3c382f992ac304f297`.
No full verification or competing validation ran during the retained samples.

Three real public-command PTY reopens per workload, measured from spawn to the
first complete footer:

| Workload / selector | Unchanged first screen median (range), seconds | Target |
| --- | --- | --- |
| Dispatch / `handle_request` | 0.106 (0.092–0.117) | No more than 50 ms slower: passes |
| Package tool / `hash_archive_file` | 0.324 (0.317–0.335) | At most 1 second: passes |
| Compiler / `prior_index` | 0.659 (0.645–0.722) | At most 2 seconds: passes |

The same-session public alpha.20 dispatch baseline was 0.185 seconds median
(0.176–0.232). Three repeated uncached candidate dispatch opens were 0.210 seconds
median (0.203–0.215), about 25 ms slower. The very first invocation of the newly
copied candidate bundle took 1.074 seconds; it is retained as a first-bundle
observation, not attributed to a proven cause or hidden in the reopen result.
Single public uncached package/compiler opens took 5.683/14.809 seconds.

The uncached overhead guard uses three paired direct-VM baseline/miss/hit rounds
per large workload, with identical installed VM, source and stdlib paths. Each
session renders, opens statement/detail, then quits. Complete terminal output
matches byte-for-byte across all three modes.

| Workload | Alpha.20 baseline median | Candidate miss median | Difference | Candidate hit median |
| --- | ---: | ---: | ---: | ---: |
| Package tool | 5.59 s | 5.75 s | +2.9% | 0.27 s |
| Compiler | 14.76 s | 15.02 s | +1.8% | 0.62 s |

Both median overheads meet the proposed 5% allowance. Individual rounds vary;
these are three-sample local observations, not a guarantee on every host or run.
The initial implementation exceeded that allowance and was revised before these
measurements. A preliminary round overlapped the end of a local check and is
excluded; the retained rounds are 2, 3 and 4.

| Workload | Baseline samples | Miss samples | Hit samples |
| --- | --- | --- | --- |
| Package tool | 5.59, 5.66, 5.47 | 5.75, 5.43, 5.85 | 0.27, 0.27, 0.29 |
| Compiler | 14.57, 15.50, 14.76 | 15.23, 14.69, 15.02 | 0.62, 0.61, 0.62 |

Peak VM RSS medians for those rounds were baseline/miss/hit **296.7/320.1/55.9
MiB** for the package tool and **737.9/758.3/54.8 MiB** for the compiler. Reuse
reduces memory substantially; preparing and writing a new cache has a modest
additional memory cost. These are process peaks, not steady-state UI memory.

First statement/detail openings in the nine public cache-hit sessions took
0.113–1.160 ms. Replaying the capture example and following its declaration took
0.127, 0.148 and 0.132 ms; the fresh control was 0.151 ms. The observer checks the
actual declaration text. Work was removed from repeat preparation, not deferred
until navigation. This origin timing is for the capture fixture, not every origin
in a large project.

## Focused acceptance and reproduction

`sh tests/explain_review_reuse.sh` builds only the explorer/native prerequisites,
checks workflow routing, runs 172 codec assertions, exercises real cache reuse and
invalidation, and runs the established PTY navigation/restoration suite against
checkout and installed layouts. It also verifies symlink-selected installations,
paths containing spaces and cache-directory permissions. Input checks include
restored timestamps, a dependency-only edit with the selector unchanged, imported
errors, stdlib/tool changes, missing library configuration, corrupt/truncated
entries, linked source/cache files, concurrent writers, relocation and changing
a tool identity after preparation begins. Complete fresh/replayed/disabled
terminal transcripts agree. Hosted acceptance uses only the explicit
`profile.yml` `explain_review_reuse` route on Linux and macOS.

For timing, use the installed alpha.20 VM with its explorer as baseline and the
candidate explorer as comparison. Set the same absolute bootstrap root and
physical stdlib/compiler/VM paths. Set `PANACKELTY_EXPLORER_PATH` to the candidate
and `PANACKELTY_EXPLAIN_CACHE_DIR` to an empty private directory outside the source
roots. Pipe `resize`, `80`, `30`, `open`, `open`, `quit` as separate lines through
`/usr/bin/time -lp`. Delete `review-v1.cache` before the miss; preserve it before
the hit. Enable the trace to assert the intended mode and compare stdout in full.
For public timing, copy the candidate launcher/explorer into a disposable installed
layout with the same alpha.20 VM/compiler/stdlib and select it through a symlink.
Use the existing Expect navigation pattern, `clock microseconds`, and log capture
with `log_file -a`; measure first footer and subsequent navigation separately.
Do not replace the stable installation with a development build.

## Owner acceptance, 30 December 2026

The owner accepted the unchanged-review improvement and requested completion
records. **GI#663 is Done for the agreed unchanged-review scope.** PR #1006 merged
into `next` at `31963d32876dc1518b65742eb9066a2cb6a39e6f`. Focused
[hosted run 52730885554](https://github.com/sproates/panackelty/actions/runs/52730885554)
passed on exact head `aee9fa88`: Linux in 1m41s and macOS in 2m4s. Only the two
focused jobs ran. The superseded earlier run was cancelled, not counted as passed.
Self-review also pinned actual execution to the physical tool paths used for
validation; the corrected installed checks passed locally and on both platforms.

The accepted result retains complete input validation, diagnostics and navigation,
meets the proposed reopen and median uncached-overhead targets, and preserves the
measurement limits above. First visits still prepare normally. Further first-visit
optimisation is an optional future selection, not a reason to keep this accepted
task open. Acceptance does not close RM#157, GI#106 or the broader performance
programme, assign a release, or authorise publication.

This completion update changes documentation only and reuses the implementation's
validation; only documentation checks apply. The website remains
accurate for alpha.20; the [release-time handover](independent-website-publishing.md#website-follow-up-register)
is recorded without publication. No full verification or release publication.
