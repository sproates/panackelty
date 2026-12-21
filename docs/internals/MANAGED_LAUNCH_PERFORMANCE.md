# Managed launch performance investigation

## Alpha.17 assessment, 21 December 2026

**Recommendation awaiting owner acceptance:** retain permission batching and
accept the current managed-launch cost as a known alpha.17 limitation. Defer
further optimisation until a separately agreed, bounded task. This assessment
does not mark startup accepted or authorise release.

The retained measurements below put a complete tiny named invocation at a
0.41-second median and the asset fixture at 0.52 seconds. The later helper
experiment's unchanged-validator comparison measured 0.49 and 0.91 seconds
respectively in a different run. Keep both sets visible: neither is a latency
promise, and 0.52 seconds is not an upper bound. These measure whole invocations,
including validation and execution, not isolated launcher overhead. They do not
measure HTTP request latency, sustained crawl throughput or compiler speed.

That delay is noticeable for a command which prints one line. It is less
important for a server or a longer-running tool because the startup work occurs
at invocation, rather than for every operation inside the running program.
Repeated short commands remain a poor fit for the present launcher. Alpha.17's
functional installation and recovery acceptance does not erase this limitation.

Source inspection still shows repeated external record reads and size checks in
`manager.sh` and `entry-library.sh`. The existing process trace counted 232
selected utilities per named invocation. It excludes shells, supervisors and VMs;
it identifies an opportunity, but does not quantify the gain from a replacement.
The rejected helper reduced that count to 163 while making dense-registry
validation much slower. Fewer processes alone is therefore insufficient evidence
for another implementation.

Accepting the limitation lets release preparation proceed without introducing
another launcher change after clean-Mac acceptance. The alternative is one new
design for reducing scalar-record process overhead, with tiny, asset-rich and
dense-registry cases included from the outset. That design would need to preserve
byte bounds, newline semantics, metadata checks, integrity verification and
invocation lifetimes, and explain the immutable-bootstrap upgrade boundary.
No new daemon, validation cache, helper restoration or compiler/VM optimisation
is proposed here. Implementation effort is unknown until that design is agreed.

The recommendation is complete when the owner either accepts this alpha.17
limitation or chooses the bounded design. Owner acceptance would resolve this
startup decision only. Final-artifact functional checks, release delivery and
published-version interoperability would still be required. A reproducible
regression against a matched baseline or a concrete repeated-command use case
would justify reopening performance work; unrelated release checks would not.

This assessment reuses the recorded experiments and inspects the current shell
validators. It adds no benchmark run or new performance result. Product code is
unchanged, so documentation checks and review of the evidence are sufficient for
this record.

## Retained investigation

PR #932's permission batching is integrated. The subsequent
[self-hosted record-helper experiment](MANAGED_RECORD_VALIDATION.md) is complete
and rejected: small-launch gains did not justify a substantial dense-registry
regression. Its product changes are removed; the measurements and reproducible
experimental revision are recorded. Startup acceptance remains open.

The joined acceptance recorded approximately 0.5 seconds for a trivial managed
application. This batch separates launch/admission work, revision verification
and VM execution before selecting an optimisation. Baseline product revision:
`6b11f307` (PR #931). No performance acceptance target has been agreed.

Scope is bounded to one diagnostic pass and one evidence-backed change. Preserve
all ownership, generation-integrity, revision-integrity and invocation-lifetime
checks. No cached integrity verdicts, protocol bypass or stable-installation
replacement. Use disposable packaged installations and identical workloads for
before/after samples. If the main cost requires a broader design change, record
that finding and stop implementation at that boundary.

Record phase timings and process counts, then repeat the existing tiny/asset
workloads. Independent review precedes integration. Functional regressions must cover
the behaviour touched by any optimisation, including negative integrity cases.

## Diagnosis and implementation

The diagnostic fixture measures four operations separately: managed `--version`,
whole-application `app-verify`, a complete named invocation, and standalone
manager-generation validation. These are overlapping operations, not an additive
breakdown; subtracting them does not produce exact phase timings.

A separate untimed run wraps selected PATH utilities to count invocations. The
baseline tiny application invoked 272 counted utilities, including 104 `find`,
70 `cat` and 53 `wc` processes. This excludes shells, native supervisors, VMs and
any commands outside the explicit wrapper list. Wrappers are not used for timing.
The initial standalone application verification was 0.02 seconds in five samples;
managed `--version` was 0.19–0.34 seconds. This points to shell coordination as a
substantial contributor without blaming the application verifier.

The change batches permission probes for fixed groups of manager records and
runtime directories. Every path still receives its own regular-file/directory,
non-symlink and ownership tests. One `find` invocation checks group/world-write
permissions across the group with the same expression as before. Failed probes
explicitly refuse validation. All content, size, registry, generation digest,
revision digest and invocation-lifetime checks remain in place.

Newly installed bundles contain matching entry and manager helpers. Existing
immutable bootstrap bundles are not rewritten: older installations retain their
entry-side cost and gain only the runtime-side batching when selecting an updated
runtime. No management protocol, persisted record or bytecode format changes.

## Reproduction and validation

After building the normal installed-acceptance prerequisites:

```sh
PANACK_PROFILE_BASELINE=6b11f307 sh tests/managed_launch_profile.sh
sh tests/managed_launch_profile.sh
PANACK_PROFILE_ASSETS=1 PANACK_PROFILE_BASELINE=6b11f307 sh tests/managed_launch_profile.sh
PANACK_PROFILE_ASSETS=1 sh tests/managed_launch_profile.sh
```

The baseline option replaces only the two changed adapters in disposable package
staging with the named local revision. All other product bytes are the same. It
is diagnostic tooling, not an installer option. Run these serially without other
validation jobs. The asset fixture adds one 8 MiB file and 256 small files to the
same trivial program; five sequential samples are emitted for each operation.
The stable user installation is never changed.

Focused permission cases cover every list position, group/world writability,
missing records, symbolic links, wrong types, empty argument lists and failed
permission probes. Protected entry/recovery, installed shared generations,
migration, installed retention/recovery and toolchain lifecycle tests passed
locally. Independent review found no implementation blocker. Workflow routing,
source/layout and documentation checks accompany the batch. Hosted checks remain
the integration gate.

## Serial results and decision

Apple M5 Pro, macOS 26.5 arm64, 20 December 2026. Measurements use
`/usr/bin/time -p`, warm filesystem caches and five sequential samples. No other
validation jobs ran during the final comparison; ordinary host scheduling remains
uncontrolled. Baseline ran before candidate, so this is directional evidence,
not a randomised experiment or a portable percentage guarantee.

| Operation | Baseline median | Batched median |
| --- | --- | --- |
| Tiny named invocation | 0.65 s | 0.41 s |
| Asset-rich named invocation | 0.70 s | 0.52 s |
| Managed version command, tiny fixture | 0.25 s | 0.18 s |
| Generation validation, tiny fixture | 0.08 s | 0.05 s |
| Tiny revision verification | 0.02 s | 0.02 s |
| Asset-rich revision verification | 0.12 s | 0.12 s |

Raw named-invocation samples, seconds:

- Tiny baseline: 1.07, 0.74, 0.65, 0.47, 0.54.
- Tiny batched: 0.76, 0.40, 0.46, 0.41, 0.41.
- Asset baseline: 0.71, 0.59, 0.66, 0.70, 0.92.
- Asset batched: 0.65, 0.52, 0.54, 0.51, 0.49.

Earlier exploratory samples gave tiny medians of 0.60 and 0.50 seconds before
and after. A further exploratory run overlapped functional validation and is not
used as performance evidence. All observed ranges overlap, so do not describe
these figures as precise speed-up factors. The repeatable structural result is
40 fewer `find` invocations, from 104 to 64, and 272 to 232 counted utilities for
both workloads. No integrity result is cached or skipped.

Keep the small batching change: it reduces known process overhead, retains the
checks and improves observed timings. This ends the bounded implementation batch;
it does not settle startup acceptance. Remaining named-command latency is still
material for tiny tools. A further improvement needs a separate bounded design
for reducing repeated shell record-reading/validation processes, including the
immutable-bootstrap upgrade boundary, rather than weakening integrity checks or
repeatedly tuning individual commands without an agreed goal.
