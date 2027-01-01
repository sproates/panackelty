# PW1 acceptance ledger

GI#1013, 1 January 2027. The runnable scoped-task implementation and compiler seed
are integrated through core #1033 and #1034. Browser #23 supplies the matching
unpublished consumer. This ledger reconciles the six gates in the
[implementation plan](public-worker-implementation.md#first-runnable-slice-pw1)
against the tests that actually ran. **PW1 remains verification pending:** the
working example and passing component checks do not establish every planned gate.

## Evidence reused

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

## Gate reconciliation

| Planned gate | Established evidence | Remaining evidence |
| --- | --- | --- |
| 1. Public example, captures, typed failure and schema refusal | Exact example prints 42 from source and source-free saved bytecode. Saved cases cover immutable and generic captures and Isolate recovery. Native admission rejects wrong schemas; descriptor and scoped-operation mutations are rejected. | Run the capture and typed-recovery fixtures through source execution too. The current helper requests source replay only for the exact example. |
| 2. Dynamic admission and bounded record reuse | Public `reuse`, `delegation`, `scope-capture`, `generic-capture`, `active-capacity` and `draining-admission`; native `reuse_and_join` and `limits_and_identity` exercise 512 cycles, distinct active/outcome limits and reused generations. | No additional gate identified in this reconciliation. Retain these checks when changing admission. |
| 3. Join claims and cancellation ordering | Native checks cover self/foreign/duplicate joins, abandoned waiting claims and stale aliases. Public checks cover repeated join and idempotent cancellation. | Explicit competing source callers and controlled cancellation on both sides of terminal commitment. Native claim checks alone do not establish the public continuation path. |
| 4. Terminal policies and bounded completion | Public body failure, explicit cancellation, both supervision policies, unobserved failure, draining and bounded summaries pass. Native tests cover deadline/fault quiescence and outcome exhaustion. | Separate pre-start from running-deadline outcomes (the public test currently accepts either), exercise trap/exit through public scope, and combine saturated outcomes with terminal reporting. Legacy task trap/exit checks are supporting evidence, not this integration proof. |
| 5. Capability containment and teardown | State refusal, invariant Task payloads, opaque construction, runtime scoped snapshot rejection, closed/foreign/consumed handles and retained plain data after owner destruction pass. | Complete the public negative matrix for direct, record, collection, generic and closure return/escape paths, with saved-artifact/indirect-path coverage. The existing State and native snapshot tests do not prove this whole matrix. |
| 6. Faults, scheduling, compatibility and bootstrap | Native allocation-failure sweeps, reusable task/worker regressions, verifier mutations, source-free adapters, cache invalidation/refusal and refreshed seed pass. Browser supports the matched v11 candidate. | Explicit one-event public-owner progression under the terminal conditions above. Reuse the existing native fault and compatibility evidence unless those paths change. |

The supporting assertions are in
[`public_worker_source.cjs`](../../../tests/public_worker_source.cjs),
[`typed_worker_source.cjs`](../../../tests/typed_worker_source.cjs),
[`public_worker_seed.cjs`](../../../tests/public_worker_seed.cjs),
[`worker_scope.c`](../../../tests/unit/vm/worker_scope.c) and
[`tasks.c`](../../../tests/unit/vm/tasks.c). Missing evidence is not a demonstrated
runtime defect; it is also not permission to mark the gate complete.

## Bounded close-out

One focused acceptance batch should cover the remaining source/saved lifecycle and
escape cases above, correcting implementation only if those cases reveal a defect.
Also record the planned empty-scope and one-task timing, allocations and retained
state: fixed workloads, cold/warm observations and repeated-run spread. Record
fixed-table and traversal-workspace costs separately from retained snapshots.
The 512-cycle correctness check is useful evidence of reuse, but is not that
performance baseline. No timing or allocation measurements have yet been accepted
for the public path, and no numerical performance threshold is invented here.

Use the existing focused worker route on Linux/macOS for changed worker paths;
repeat browser checks only if the candidate compiler/runtime or browser contract
changes. Do not restart whole-compiler performance work or full verification.
The implementer owns this close-out; GI#1013 stays open because PW2–PW6 also remain.

Channels, nested scopes, owner-aware worker host I/O, the developer-tool pool and
map convenience belong to those later batches. Execution remains cooperative
within one VM. This record neither claims multicore execution nor authorises a
release, stable installation update or website publication. The existing future
public-worker reference/guide follow-up remains sufficient.
