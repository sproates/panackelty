# Concurrency integration and performance disposition

Proposed development integration, 12 December 2026, for the concurrency foundation
supporting [GI#789](https://github.com/sproates/panackelty/issues/789).
**Owner decision pending.** This record does not accept the previously rejected
performance costs or allocate the work to a release.

## Proposed outcome

Integrate the validated feature branch into `next` as a development checkpoint,
retaining default v9 compilation and the v9 bootstrap seed. Typed v10 execution,
composite transport, disassembly and source maps remain explicitly selected with
`PANACKELTY_EXPERIMENTAL_TYPED=1`. The native-owned cooperative service remains the
selected concurrency boundary. Public worker construction, multicore execution,
HTML parsing and crawling are not delivered by this PR.

The common VM changes also affect ordinary v9 programs. Keeping the typed writer
opt-in does **not** isolate the measured ordinary-runtime overhead. The proposed
permission is to carry that unresolved cost on `next` for continued development,
while keeping release promotion and performance acceptance open.

## Evidence and proposed disposition

The [current decision record](../../NEXT_RELEASE_STATUS.md#what-the-performance-evidence-establishes)
links the pinned workloads, repetitions, comparisons and their limitations. These
figures describe separate experiments; they cannot be combined into a speedup.

| Concern | Retained evidence | Proposed disposition and review trigger |
| --- | --- | --- |
| Ordinary-runtime cost | The same indexed v9 compiler takes 13.29s on the historical runtime and 13.83s on the assessed runtime: +4.06%. Peak RSS rises from 462.891 to 527.156 MiB: +13.88%. | Permit development integration only. Keep this concern open under GI#789 and RM#123. The delivery maintainer must present a matched representative comparison and an explicit accept/remediate recommendation before promoting this runtime to `main` or a release. |
| Typed v10 cost | Assessed compiler-source compilation takes 17.04s versus current-v9 13.83s: +23.21%, with lower RSS in that workload. Typed tree and array workloads also retain time costs. | Keep v10 opt-in and the seed/default writer on v9. The delivery maintainer must bring the retained and any materially changed workload evidence to the owner before default-v10 promotion. No automatic optimisation search is selected. |
| Cooperative worker cost | Fixed serial/W1/W2/W4 composite-workload medians are 10.779/18.637/18.125/21.775 ms, with exact results and ownership accounting. Worker/serial ratios are 1.68–2.02×. | Retain the implementation for its isolation, backpressure and lifecycle semantics. It is one-thread coordination, not multicore scaling. The delivery maintainer must revisit the comparison if the owner model or representative workload changes; admission/copy attribution remains unresolved. |
| Recent writer and mapping changes | Focused unmapped before/after ranges overlap; all compared artifacts match. Latest full local validation and both compiler fixed points pass. | Use these results for this incremental integration, without treating them as a new broad runtime assessment or acceptance of the costs above. |

These are proposals for the owner's decision, not approved exceptions. The
implementation maintainer owns evidence and follow-up; the owner decides whether
the trade-offs are acceptable. Keep the concerns visible in the standing
performance scorecard until resolved or explicitly accepted with their review
triggers. A green correctness pipeline alone cannot make that decision.

## Integration evidence and sequence

The product candidate is `1b548ce1d9016a4a3399dde70c39b5559a2a2333`.
Its base is `4f46d0f7` on `next`, with no intervening base commits at preparation.
The final product tree passed `make check` in 1157 seconds: unit 743s, bootstrap
108s, functional 298s, release smoke 12s and quick start 1s. Both compiler fixed
points and v9/v10-hosted launcher checks pass. The [validation record](../../../tests/VALIDATION_PROFILE.md#gi789-typed-source-map-replay-12-december-2026)
retains the exact hashes, earlier failed run, watchdog correction and focused
performance results. This integration preparation changes informational records
only and reuses that product validation.

Integration self-review checks ancestry, default-v9 selection, the explicit v10
switch, source-free artifact execution, the recorded acceptance boundaries and
unchanged release/workflow configuration. The implementation has incremental
component reviews and validation; this is not a new independent review of every
line in the accumulated branch.

1. Prepare a draft PR into `next` with this proposal and the retained evidence.
   Preserve the existing no-CI development policy while the decision is pending.
2. Obtain the owner's decision on development integration with the disclosed
   costs and permission to run the integration checks.
3. Run the existing `next`-target hosted checks for the exact integration head.
   Their bounded Linux smoke and shared gates are not the full release matrix.
   Address failures and revalidate changed behaviour before proceeding.
4. If the owner accepts the development disposition and required checks pass,
   merge through the PR, verify the resulting branch and record the decision.
   Leave GI#789 open: the wider HTML/crawler programme and final performance
   acceptance are not completed by this integration.

No stable-tool installation, release publication or website change is included.
