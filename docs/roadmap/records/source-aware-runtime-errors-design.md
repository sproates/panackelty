# Source-aware runtime errors: accepted first delivery

29 December 2026. [GI#136](https://github.com/sproates/panackelty/issues/136)
and RM#50. This reconciles the 28 December assessment in PR #991 with the
implementation delivered by PRs #992, #993 and #994. The original assessment
remains in PR history; its proposed effort and outstanding integration work are
superseded by this acceptance record.

## Outcome and initial rollout

The first delivery is complete on integration of this acceptance record.
`panack run --source-errors` identifies a runtime trap's source expression and
retained call frames for standalone source, saved bytecode and projects.
[The runtime guide](../../guides/RUNTIME_ERRORS.md) documents complete commands,
argument separation, fallback, privacy and cost.

Keep this initial delivery **opt-in**. Ordinary runs retain their existing path.
This is the initial product policy, not a claim that optional diagnostics must
remain optional forever. Source execution prepares a map before running, and a
captured failure requires local compilation-scale validation. The measurements
below do not justify adding those costs to every ordinary invocation.

Default activation and map/cache integration are optional follow-ups, not
unfinished acceptance gates for GI#136's first delivery. Revisit them when a
specific proposal supplies representative cold/warm project and saved-tool costs,
cache identity/invalidation guarantees and a user-visible benefit. No numeric
performance target or optimisation programme is introduced by this acceptance.

No release is allocated. The website should publish the runtime guide's command,
rollout policy and limitations with the release which contains this feature.
The release documentation owner should verify those commands against that release;
this record does not authorise publishing development-only commands today.

## Delivered architecture and boundaries

- The VM retains at most 32 innermost-first instruction coordinates before
  cleanup. Capture keeps no Values, argument strings or pointers into freed
  frames. Missing origins and truncation are explicit.
- The native application runner owns private staging, one application execution
  and failure-only replay. Original stdout/stderr remain streaming; stdin,
  arguments, exit status and native signal identity are preserved.
- An owner-only descriptor carries a versioned record of at most 298 bytes,
  bound to the executed artifact. It becomes close-on-exec before application
  code runs. It contains numeric coordinates, not source paths or read requests.
- Replay validates the exact executable/map/source closure and resolved project
  graph once, then resolves all frames together. The complete batch is rejected
  for invalid coordinates or identity. Rendered context is capped at 32 KiB and
  replay at 60 seconds. The application is never rerun to recover a trace.
- Missing or invalid optional metadata preserves the original failure. Successful
  executions do not replay. Maps contain source text and remain private; normal
  completion and handled termination clean up. SIGKILL cannot run cleanup.

The existing v10 executable format and bytecode verification are unchanged.
A returned `Error` remains an ordinary value. This feature introduces neither
exceptions nor a debugger. Retained await frames are supported; independent
worker/HTTP-handler reports and cross-worker causal history are not. Coordinates
from separately invoked bytecode with unavailable artifact ownership are labelled
unavailable, never resolved using the parent's map. These are explicit first-
delivery limits, not silently completed capabilities.

Portable source identifiers are not guaranteed clickable editor paths. Translating
them through a validated local project root belongs to a separate editor task.
No remote symbol service, variable inspection or coverage-report dependency.

## Acceptance evidence reused

| Delivered boundary | Evidence |
| --- | --- |
| Capture before cleanup, suspended completion, nested ownership, allocation failures and lifetimes | [#992 focused Linux/macOS normal and sanitizer run](https://github.com/sproates/panackelty/actions/runs/52402654079) |
| Project maps, exact artifact/source/dependency identity, relocation and one-pass frame lookup | [#993 focused Linux/macOS run](https://github.com/sproates/panackelty/actions/runs/52405946357) |
| Private transport and source/saved/project execution, imported/generic traps, await, fallback, signals, cleanup and installed layout | [#994 focused Linux/macOS and sanitizer run](https://github.com/sproates/panackelty/actions/runs/52414967976) |

The final implementation head is `072f19b798a14ac960aedaa28ecbd052842807d1`,
merged as `7b8dd6e68cd3e1b104e811a92939e509aa748466` with an identical tree.
#994 includes 12 record-parser assertions, 18 coordinator scenarios, 82 map
assertions and 57 existing CLI checks, plus native descriptor/encoding contracts,
protected-entry regressions and sanitizer coverage of the writer, actual VM
entry and coordinator. Invalid metadata never authorises unchecked bytecode.
The [implementation record](runtime-failure-capture.md) describes the boundaries
and intermediate evidence in detail.

This completion batch changes informational documentation only. It reuses the
implementation evidence, checks the documentation and verifies unchanged product
files against `next`. No full verification or repeat native/compiler suite.

## Bounded cost observations

Measured on this development Mac, arm64, macOS 26.5, using the final local native
VM, coordinator and candidate compiler from #994. Four sequential rounds used
`/usr/bin/time -p`, fresh output paths for compilation, and the same precompiled
artifacts for native execution and replay. Each phase's exit status was checked.
Preparation fixtures were compiled before timing, so **none of these observations
is a cold filesystem/toolchain-cache measurement**. First-round and subsequent
results are retained separately. The initial measurement harness required fixes
to remove existing map outputs and use the documented `locate` argument order;
failed attempts are excluded, not reported as successful observations.

Fixtures: a one-frame empty-list index trap in `main`; a non-tail-recursive
40-level call chain ending in the same trap, capped at 32 retained frames; and
the existing 500,000-call `add` success control. These isolate frame-count and
preparation costs. They do not represent large applications or dependency-heavy
projects; project correctness is covered by the reused integration evidence.

Seconds, median of rounds 2–4:

| Phase | One-frame failure | 32-frame failure | Call-heavy success |
| --- | ---: | ---: | ---: |
| Ordinary compilation | 0.07 | 0.07 | 0.06 |
| Mapped compilation | 0.12 | 0.12 | 0.12 |
| Native execution | <0.01 | <0.01 | 0.08 |
| Validated replay and rendering | 0.13 | 0.13 | Not invoked |
| Source diagnostic end-to-end | 0.29 | 0.30 | 0.21 |
| Saved diagnostic end-to-end | 0.16 | 0.18 | 0.09 |

The native trap readings round to 0.00s; they are not zero-cost claims. Separate
phase measurements and end-to-end observations are not additive accounting.
Raw wall-time samples, first round followed by rounds 2–4:

| Fixture / phase | Samples (seconds) |
| --- | --- |
| One / ordinary compile | 0.07, 0.07, 0.07, 0.08 |
| One / mapped compile | 0.12, 0.12, 0.12, 0.14 |
| One / native | 0.00, 0.00, 0.00, 0.00 |
| One / replay | 0.14, 0.12, 0.13, 0.13 |
| One / source total | 0.46, 0.29, 0.24, 0.31 |
| One / saved total | 0.18, 0.18, 0.12, 0.16 |
| Deep / ordinary compile | 0.08, 0.07, 0.07, 0.08 |
| Deep / mapped compile | 0.12, 0.13, 0.12, 0.12 |
| Deep / native | 0.00, 0.00, 0.00, 0.00 |
| Deep / replay | 0.14, 0.13, 0.14, 0.13 |
| Deep / source total | 0.29, 0.30, 0.30, 0.31 |
| Deep / saved total | 0.16, 0.18, 0.18, 0.18 |
| Success / ordinary compile | 0.07, 0.06, 0.07, 0.06 |
| Success / mapped compile | 0.13, 0.13, 0.12, 0.12 |
| Success / native | 0.10, 0.08, 0.08, 0.08 |
| Success / source total | 0.24, 0.23, 0.21, 0.21 |
| Success / saved total | 0.09, 0.09, 0.09, 0.09 |

The earlier five-round #994 exact-head control measured ordinary/source diagnostic
medians of 0.15/0.21s and ordinary/saved diagnostic medians of 0.08/0.08s. This
repeat's 0.08/0.09s saved comparison illustrates coarse measurement variation;
it is not evidence of a precise percentage regression. The useful conclusion is
that mapping and replay are material costs, and 32 frames do not cause 32 replays.
Existing one-inspection assertions independently establish the latter contract.

The stopping decision is to accept the working explicit mode with these costs
and limits, not to tune it indefinitely or claim default-on performance acceptance.
