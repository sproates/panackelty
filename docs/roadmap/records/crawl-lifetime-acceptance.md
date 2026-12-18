# Sustained crawl and lifetime acceptance

RM#191 / GI#789, 18 December 2026. Functional completion batch; dedicated speed
optimisation remains paused. The workload counts and resource bounds were fixed
before implementation results. The test API/oracle corrections below preserve
those counts and bounds.

## Workload and acceptance

One process performs eight successive runs of 32 pages, then deterministic failure
cases and another complete 32-page run. Four independently seeded chains each
contain eight pages. The sink admits the next page from an extracted link and
rejects its duplicate. Each response has an exact numbered heading and 4,096
text characters. Parsing and extraction use the public HTML API.

Each successful run must deliver every ID once, with exact heading/text/link
values, 32 acknowledged records, 32 completed page reports, no pending requests,
a closed registry and one successful shared finaliser. The fixture independently
counts HTTP requests and observes overlapping requests. The sink retains only the
32 extracted records, not document handles or response bodies. A checkpoint while
these records remain live tests retained output; returning the run helper releases
its state, registry, callbacks and records before the next checkpoint.

Failure cases run serially for deterministic accounting: handler failure after an
acknowledged item, uncertain sink failure, shared finalisation failure and the
scheduler request cap. Assert delivery, remaining frontier, finalisation count and
retained records, then complete a fresh concurrent run in the same process.
The first three cases use routed registries. The request-cap case uses the
provider-based scheduler: it offers three contexts, fetches two and never dispatches
the third. Routed registries deliberately reject a schedule bound smaller than
their admission bound before execution, so they cannot exercise that runtime path.

Bounds: 32 admitted requests, concurrency four (one for failure cases), one record
per page, 8 KiB response bodies, 5-second fetch/page deadlines and a 30-second run
deadline. No production site receives traffic. The controller has a bounded wait
for every checkpoint and confirms the client is alive before sampling/releasing it.
Source and verified saved-v10 executions must produce the same exact transcript.
A deliberately incorrect expected field must be detected.
Every completed execution must make exactly 296 application fetches, excluding
readiness/reset/statistics requests. Negative-oracle runs happen after that count
is checked. Final exit and negative-oracle waits also have controller deadlines.

## Memory evidence and limits

At explicit stdin-acknowledged checkpoints, record process RSS in KiB before the
first run, while records are retained and after each run helper returns. Repeated
post-release observations show whether resident memory stabilises in this fixed
workload. They do not measure live allocations or prove the absence of leaks:
allocator caches, compiled code and VM high-water storage may remain resident.
Report raw readings, environment and any sustained growth; do not choose a new
threshold after observing them or turn this into another speed investigation.
A new failure to complete within the fixed resource bounds blocks acceptance.
The source launcher waits for a child VM, whereas saved execution replaces the
launcher. Resolve that distinction at the baseline checkpoint, verify the VM
process name and retain the same observed PID throughout each execution. Source
and saved RSS include different compilation/setup lifetimes and must be reported
separately rather than compared as a parser memory improvement.

## Implementation and review corrections

Review corrected the metadata command (`panack --version`, not a VM command),
required the actual source child VM PID, and bounded final-exit/negative-control
waits. Shared finalisation failure preserves acknowledged items but also changes
every page's sink outcome and unset stop reason. The initial oracle wrongly
treated those pages as wholly complete; the public package guide now clarifies
that existing behaviour.

An initial source run passed eight normal cycles and the first three failure
cases, then exposed the routed-registry setup guard described above. Moving the
runtime cap case to the provider API corrected the fixture, not the crawler.
One earlier compiling run was stopped to incorporate review corrections; it is
not counted as passing evidence. No product implementation or resource limit was
changed to obtain a pass.

## Observed result

The complete focused launcher passed in source and verified saved v10, with
identical 41-line transcripts. Each execution completed eight normal cycles, the
four failure/cap cases and a recovery cycle: 296 application fetches, no active
fixture handlers afterwards and peak overlap four. Exact IDs, fields, duplicate
admissions, delivery/frontier reports, finaliser counts and post-checkpoint retained
values passed. Both deliberately wrong record runs were rejected.

After review tightened the negative control to require exit status 1, the saved
negative case was rerun using the unchanged verified artifact. It returned 1
with the expected diagnostic. A marker-then-stalled-process control returned the
watchdog's 124, demonstrating that a message alone cannot establish exit. The
successful application matrix was retained rather than recompiled for this shell
assertion change. Shell syntax, documentation/local links and 15 coverage
manifest/policy integrity checks passed.

### Memory observations

Raw samples are retained in [the checkpoint CSV](crawl-lifetime-memory.csv).
Environment: Darwin arm64; checkout toolchain `panack 0.1.0-alpha.16` with bytecode
10. VM SHA-256: `3d80a8dc6b195270d645e7087f68decbe0c223da6c036ddb8c507c83b0f68aac`.
These are resident-memory snapshots, not peak/live-allocation measurements.

| Execution | Baseline KiB | Normal post-release range KiB | After recovery KiB |
| --- | ---: | ---: | ---: |
| Source | 146,544 | 106,464–149,872 | 106,896 |
| Saved v10 | 15,152 | 20,528–25,088 | 21,568 |

Saved execution ended around 21 MiB after processing all cycles; the observations
do not show unbounded growth across this workload. They also do not establish a
leak-free runtime, a long-duration production soak or memory behaviour for larger
pages/frontiers. Many held/released samples are identical despite the explicit
lifetime boundary, so no immediate RSS-reclamation claim is made. The source
baseline includes compilation; its decline is not attributed to a parser change.

Independent review approved the corrected lifecycle boundaries, exact accounting,
provider cap and bounded-exit design. All requested corrections are addressed.
The new launcher is owned by `tests/worker_dispatch.sh`; this batch ran only that
focused launcher and relevant documentation/policy controls, retaining existing
crawl policy and compiler/runtime evidence. No production implementation changed.

On validated integration this closes the bounded sustained functional acceptance
row. Comparative correctness/usability remains the last functional-completion
row. Performance acceptance and release/publication remain separate and open.
