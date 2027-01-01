# PW1 acceptance ledger

GI#1013, 1 January 2027. The runnable scoped-task implementation and compiler seed
are integrated through core #1033 and #1034. Browser #23 supplies the matching
unpublished consumer. This ledger reconciles the six gates in the
[implementation plan](public-worker-implementation.md#first-runnable-slice-pw1)
against the tests that actually ran. Core #1036 merged as `433bb800` and browser
#24 as `7ee99c1e`, completing the remaining gates below. PW2–PW6 remain
separate; this is not completion or release of the whole public-worker API.

## Evidence reused

- Final core head `14ae8db65800eb702c2707184f96b1d848f12a39` passed focused
  Linux/macOS [run 53182842121](https://github.com/sproates/panackelty/actions/runs/53182842121).
  Browser head `640a6b064142fc20812aa94979ad11dd4bf40bfb` passed its required
  [run 53182911983](https://github.com/sproates/panackelty-browser/actions/runs/53182911983).
  Both merged using that exact-head evidence; publication remained disabled.

- Core #1034 merged into `next` as `d76701ed`. Its exact head,
  `db935bfb518b3144befd9526c5317a979ded3810`, passed focused Linux/macOS
  [run 53175167569](https://github.com/sproates/panackelty/actions/runs/53175167569).
  This includes `tests/worker_foundation.sh`, its 24 public cases, native owner,
  schema, execution and allocation-failure checks, retained v10 adapters, seed
  equality, cache checks and native console regressions.
- The [seed/browser record](public-worker-seed-browser.md) retains the three-stage
  fixed point and exact digests. The seed is encoded as v10 and emits v11 for
  scoped-capability programs. No second worker mode or permanent dual-version
  promise is introduced.
- Browser head `b03ee9ccc273c87b54abddb7fb9f3fc1280c3d40` passed
  [run 53175520276](https://github.com/sproates/panackelty-browser/actions/runs/53175520276):
  deterministic builds, 33 runtime/asset/release contracts, the 145-artifact
  comparison and all 36 Chromium/Firefox/WebKit cases. GitHub required a PR-event
  check before merge; follow-up head `d2ee1c5506e3b6fdd26693516a6f73999f458bf0`
  changes no files and passed required
  [run 53179917192](https://github.com/sproates/panackelty-browser/actions/runs/53179917192).
  Browser #23 merged into `main` as `74ef15c0`. Publication remained disabled.

## Final gate reconciliation

| Planned gate | Final evidence |
| --- | --- |
| 1. Public example, captures, typed failure and schema refusal | Source and source-free saved replay cover the exact example, immutable/generic captures and Isolate recovery. Wrong native schemas and mutated descriptors/operations remain rejected. |
| 2. Dynamic admission and bounded record reuse | Public delegation, captures, active capacity and draining admission; 100 public spawn/join cycles and 512 native cycles, with separate active/outcome limits and reused generations. |
| 3. Join claims and cancellation ordering | Competing public callers consume the result once. Cancelling a waiting claimant releases its claim; both tasks can then be joined as cancelled. Public cancellation after commitment preserves the result. Native one-step tests control both sides of commitment explicitly, alongside self/foreign/duplicate/stale cases. |
| 4. Terminal policies and bounded completion | Public trap and Exit(7) retain distinct fault kinds/status. Fully occupied outcome records still produce an unobserved-failure report. Controlled clocks separately assert DeadlineBeforeStart and Deadline; neither test accepts the other outcome. Body failure, explicit cancellation and both supervision policies retain their existing coverage. |
| 5. Capability containment and teardown | Concrete direct, record, variant, collection, generic-record, Task and closure results reject at the public source call. Generic forwarding fixtures exercise runtime refusal with source-free artifacts. Existing State and nested snapshot/descriptor negatives remain. Retained ordinary data survives owner teardown. |
| 6. Faults, scheduling, compatibility and bootstrap | Instrumented saved public programs progress one owner step at a time through normal return, cancellation, saturated outcomes, trap, exit and each deadline boundary. Seven repetitions each restore the initial live-allocation count and requested bytes. Existing fault sweeps, v10 adapters, v11 cache checks and seed equality pass. |

The final public suite has 46 cases. The controlled clock/allocation fixtures run
in addition to those cases. All are selected by `tests/worker_foundation.sh`;
no full verification is needed. The native owner tests still provide deterministic
internal ordering evidence, while source/saved cases exercise the public wrappers
and continuation path.

### Defect corrected during acceptance

A concrete public `workers.scope` call returning Scope compiled because the
intrinsic check saw only its generic library wrapper. The compiler now checks
canonical public scope/spawn handler results after call-site inference, reusing the
existing recursive containment rule. This covers nested records, collections,
variants, callbacks and State without banning ordinary same-spelled user types.
Unknown generic forwarding remains protected by closed-schema runtime admission
and snapshot checks; this does not introduce a general lifetime checker.

The refreshed seed is
`49b3ba1e084cefa6889987f679ff7024bccac552293581b71f439007d924bca0`.
Stages 2, 3 and 4 agree byte-for-byte; standard-library artifacts and output agree
with the previous `df69369e…` digest. The seed remains encoded as v10 and emits
v11 for scoped programs. Browser acceptance uses this new matched pair and adds
concrete escape diagnostics, rather than relying on the previous seed's result.

## Bounded measurements

Historical baseline at core head `14ae8db6`: Apple M5 Pro, macOS 26.5, normal
native VM built with `-O2`. Later native-layout changes may change byte counts.
Two fixed saved workloads return 42: an empty scope and one echo task plus join.
Three fresh measurement processes each read/decode/verify once, execute once cold,
then execute six times with the verified Program retained. The public scope owner
is created and destroyed on every invocation. Compilation, process startup and
instrumentation are excluded from execution timings; read/decode/verify is separate.
“Cold” means the first invocation in a fresh process, not a flushed filesystem cache.

| Workload | Read/decode/verify range | First invocation range | Warm median (18 observations) | Warm range |
| --- | --- | --- | --- | --- |
| Empty scope | 106–1,045 µs | 42–348 µs | 12 µs | 8–20 µs |
| One spawn/join | 136–145 µs | 57–65 µs | 25 µs | 22–33 µs |

These are small-workload baselines with visible cold-run spread, not throughput,
speedup or multicore claims. No numerical acceptance threshold was invented.

A separate fault-instrumented build counts requested allocations and bytes, with
one owner step per poll. It is not used for timing. At default limits:

- Empty scope: 104 allocations, 1,143,444 peak additional requested bytes.
- One spawn/join: 168 allocations, 1,147,824 peak additional requested bytes.
- Both: zero retained allocations/bytes after every invocation, across seven runs.
- Native owner setup: 873,136 bytes. Of this, 852,064 bytes are the shared traversal
  workspace and its budget object; 21,072 bytes are other owner/task-table setup.
- The public wrapper separately reserves 262,208 bytes for 64 failure previews.

Peak bytes include transient execution, schema and snapshot allocations above the
loaded-program baseline. They are not RSS and do not represent a 16 MiB allocation
merely because that is the retained-snapshot ceiling. Fixed storage dominates this
small workload. Right-sizing defaults or lazy workspace allocation is a possible
later optimisation, not a new open-ended performance gate for PW1.

Reproduce with `sh tests/worker_foundation.sh`. The route prints cold/warm samples,
allocation counts, workspace accounting and retained-state assertions. Hosted
Linux/macOS logs supply platform-specific observations; the local numbers above
are not assumed portable.

## Delivery boundary

The listed lifecycle/escape cases and baseline are complete and integrated,
with final hosted evidence recorded above. GI#1013 stays open for PW2–PW6. Channels,
nested scopes, owner-aware worker host I/O, the developer-tool pool and map
convenience remain later batches. Execution is cooperative within one VM.

No stable installation, release or website publication is included. The existing
future public-worker reference/guide follow-up remains sufficient. The source
contract already forbids capability results, so the compiler correction enforces
that contract rather than changing the documented language semantics.
