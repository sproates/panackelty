# PW1 seed and browser acceptance

This records the first seed/browser delivery. The
[final PW1 acceptance ledger](public-worker-pw1-acceptance.md) records the subsequent
compiler escape-check correction, refreshed seed and lifecycle/performance evidence.

GI#1013. Public source integration [PR #1033](https://github.com/sproates/panackelty/pull/1033)
merged into `next` as `4573d174`, reusing focused Linux/macOS run
[53170308750](https://github.com/sproates/panackelty/actions/runs/53170308750).
This follow-up accepts the compiler seed, cache boundary and browser consumer.
It does not publish a toolchain or browser release, or complete later worker batches.

## Compiler and cache

The refreshed seed is `daa67fc4540e6e729c0e9ff5451fcd4e5a4cdc6e39bfda8b2720f9a81d8c4c07`.
Fresh stages 2, 3 and 4 reproduce identical compiler bytes. Their standard-library
artifacts and expected output also agree; the artifact digest is
`df69369eda57f39082deacf91602a670b5ddd738d700a75ad521db041883fb91`.
The existing transactional refresh checks still cover failure preservation,
concurrent edits, publication and idempotence.

The seed itself remains encoded as v10: its own type table contains no scoped
capabilities. It compiles programs containing Scope/Task to v11. This preserves the
already documented transitional writer and filename; it does not introduce an
opt-in worker mode or decide permanent dual-version support. A uniformly v11 writer
and retirement of the v10 reader remain a separate compatibility decision.

The cache audit found a v10-only header predicate. The corrected predicate accepts
v10 and v11, rejects other versions and malformed/truncated headers, and retains
digest and complete-input checks. The profile fingerprint now names both formats.
`tests/public_worker_seed.cjs` checks source and saved execution, cold/warm v11
reuse, edited-source invalidation, corrupted-cache refusal and downgrade rejection.
The focused worker route compares the candidate compiler with the checked-in seed.

## Browser

The portable bundle now includes the scope owner and all scoped-control sources.
Its manifest separately identifies the v10 seed encoding and supported v10/v11
runtime formats. The browser builder requires this matched declaration.

The worker computation already ran in WASI; the exact example exposed the existing
async-console refusal at its final print. WASI console writes now complete through
captured standard streams, preserving stream selection, newlines and the 16 KiB
message bound. They need no native thread. PW1 still refuses console and other host
services *inside* a worker; outside-scope printing does not grant worker I/O.

The browser tests use the exact core example and compare native/WASI v11 bytes.
They check source-free replay, downgrade refusal, typed recovery, cancellation,
unsupported worker I/O, console limits, and stopping/restarting a real browser
worker. Existing supported programs and the 145-artifact VM corpus remain covered.
The browser candidate is prepared separately in `panackelty-browser`; publication
and website changes remain disabled.

## Scope of evidence

Validation is limited to seed fixed point, worker/cache contracts, portable bundle
inventory, native console regressions, browser runtime contracts and real-engine
acceptance. No full verification or stable installation update is included.
The [reconciled PW1 ledger](public-worker-pw1-acceptance.md) identifies the remaining
lifecycle, escape and performance evidence before declaring all of PW1 complete.
Channels, nesting and owner-aware host I/O
remain later batches; no multicore execution claim is made.

Website follow-up remains the public-worker reference and guide at its eventual
release. No live-site change is needed for this development acceptance.

Local evidence: the focused worker route passes all 24 public cases, retained
native/v10 adapters, seed equality and cache tests. Native console contracts and
allocation-failure injection pass. The browser passes 33 runtime/asset/release
contracts, including the full 145-artifact comparison; the new public-worker case
passes in Chromium, Firefox and WebKit. Broader real-engine and hosted results
are retained in the delivery PRs and the reconciled ledger rather than treated as
full-project validation. Core #1034 merged into `next` as `d76701ed`, reusing
successful focused Linux/macOS run
[53175167569](https://github.com/sproates/panackelty/actions/runs/53175167569).
