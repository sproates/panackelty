# Typed returns and sequential call reuse

GI#789 and GI#263. The [field name trial](packed-schema-field-names.md)
left the compact VM unchanged at bacbee94. We used the frozen 8cbacad6
compiler sources and standard library for all measurements.

## Where return time goes

The [compact VM profile](compact-schema-reads.md#current-profile) attributed
7.64–7.92 billion extra instructions to returns. Each compiler encoding
executed 15,288,823 returns per rebuild. Every v10 return had a typed
call environment. No v9 return had one.

Each entry below is the estimated v10 minus v9 difference in billions
for two independently seeded pairs. The first pair ran v10 first and
the second ran v9 first. The complete interval starts before popping
the result and ends after freeing the frame. It excludes the caller's
resumption. Call release is part of frame cleanup. The samples are
independent estimates and need not sum exactly.

| Interval | Instructions | Cycles | Before only, cycles | After only, cycles | Wider limits, cycles | All samples, cycles |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Pop through cleanup | 7.861 / 7.934 | 1.790 / 1.780 | 1.921 / 1.826 | 1.659 / 1.734 | 1.854 / 1.752 | 1.859 / 1.782 |
| Result check | 2.163 / 2.177 | 0.680 / 0.692 | 0.681 / 0.687 | 0.680 / 0.697 | 0.694 / 0.666 | 0.667 / 0.668 |
| Frame cleanup | 5.704 / 5.758 | 1.450 / 1.383 | 1.525 / 1.401 | 1.375 / 1.365 | 1.468 / 1.322 | 1.432 / 2.701 |
| Call release within cleanup | 3.896 / 3.904 | 1.124 / 1.190 | 1.177 / 1.194 | 1.071 / 1.186 | 1.140 / 1.186 | 1.206 / 1.121 |

The [sampling method](typed-compiler-cycle-profile.md) used a separate
one-in-128 selection for each interval and an empty control, with the
same selection in each pair. The primary cutoffs removed 6,320 and
5,443 of 597,873 samples in the first pair, then 5,640 and 6,220 of
597,262 in the second. Frame cleanup cycles were sensitive to outliers
in the second pair. The ranking of call release above result checking
held with each control.

## What gets released

A separate census counted 19,579,992 releases that left a live call
and 10,997,654 final releases. These include temporary references
outside frame destruction. Final releases dropped 35,388,441 type
references. Of those, 1,808,024 were the last reference. Including
descendants, they freed 1,942,536 handles. Of the final call releases,
23,501 were generic and excluded from reuse.

The VM [already shares live calls](../../../tests/VALIDATION_PROFILE.md#gi789-live-call-contract-sharing-10-december-2026).
We tracked the last 64 released nongeneric contracts for one owner,
removing a contract on its next fresh request. In 3,517,154 cases
the requested contract was first in that list. It was among the first
four in 6,104,327 cases and anywhere in the list in 10,580,752.
These are positions in a simulated list. A fixed table with collisions
achieves fewer hits.

## Diagnostic comparison

The experiment kept one idle environment per function-table position
modulo 64. The final release transferred its reference into the slot,
releasing any displaced environment. A matching request took that
reference back after the normal function, budget closure and arity
checks. The VM still checked actual arguments and results. The
diagnostic used a single process-local table for a single compiler
owner and drained it before program destruction.

Four uncached pairs alternated execution order in one binary with
reuse disabled or enabled. Each process rebuilt the same v9 seed.
Medians use seconds for elapsed and user plus system time, MiB for
peak RSS and billions for instructions and cycles. The final columns
give each paired difference. No warmups or replacements were used.
Desktop activity was uncontrolled.

| Compiler | Change | Wall s | CPU s | RSS MiB | Instructions bn | Cycles bn | Paired wall changes s | Paired CPU changes s |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v10 | control | 14.660 | 14.315 | 500.914 | 344.275 | 62.478 | n/a | n/a |
| v10 | candidate | 14.130 | 13.820 | 502.547 | 333.855 | 60.299 | -0.220, -0.690, -0.440, -0.610 | 0.010, -0.740, -0.430, -0.580 |

Each reuse run made 1,244,374 fresh calls and reused 9,753,280 idle
contracts. This avoided 88.7% of the original allocations for call
environments. The median elapsed time fell by 0.53 seconds (3.6%).
CPU time rose by 0.01 seconds in one pair. Median peak RSS increased
by 1.63 MiB. Reuse affects both entry and exit, including resolution
and the lifetime of shared type handles. The combined saving of
10.1–10.6 billion instructions exceeds the cost of call release alone.

## Space and scope

A separate instrumented executable counted fresh allocations and
hits at five capacities. Peak charge tracks the highest schema budget
usage after each addition. Drained bytes are the reduction on releasing
the remaining idle calls just before program destruction. Neither
measure includes the diagnostic table itself, a fixed 64 pointers.
Drained bytes are a final observation, not a bound on earlier retention.

| Slots | Fresh allocations | Idle hits | Peak charge, bytes | Drained bytes |
| ---: | ---: | ---: | ---: | ---: |
| 0 | 10,997,654 | 0 | 148,585,608 | 0 |
| 1 | 7,949,019 | 3,048,635 | 148,585,672 | 112 |
| 4 | 5,814,574 | 5,183,080 | 148,585,816 | 720 |
| 16 | 2,838,580 | 8,159,074 | 148,586,984 | 1,848 |
| 64 | 1,244,374 | 9,753,280 | 148,592,936 | 9,480 |

Sixteen slots delivered 83.7% of the hits of 64 slots, increasing peak
charge by 1,376 bytes compared with 7,328 bytes for 64 slots. Only the
64-slot table was timed against the control.

All 19 compiler outputs, including the two census runs, matched the
reference v9 seed byte for byte.

## Decision

**Prototype execution-scoped reuse.** The timing result is from a
single diagnostic binary on one typed workload. The table extends
lifetimes and can consume space needed by a later allocation. The
diagnostic also assumes one owner and cannot serve overlapping
executions. It stays outside the product. Performance acceptance
and integration remain open.

The next implementation should scope idle references to verified
execution, keep the public weak lookup and generic calls unchanged,
and release idle entries before they can cause a quota failure.
A count limit alone cannot bound the reachable type graph. Preserve
closed-budget checks, saturation and rollback. Test exact limits,
collisions, shared owners, closures, cancellation and destruction
before comparing both encodings on the wider workloads. Reject a
design that leaves a reference cycle or changes which inputs succeed
at a given budget.

No shipped behaviour or website claim changes.

The [execution-scoped comparison](scoped-call-reuse.md) records the implementation and results.

## Local evidence

SHA-256 digests identify files under `/tmp/return-split`.

```text
c7bfaa6fb607323d2b8a0683b68fe974af5b9d386569032cb7511f4a23026921  gen.cjs
e2401543f29d4d1602a945ea90e5f4a19d9945da235bf2f1872c60aa0bdc9e2b  cost.cjs
ed8e9633df7614f7a337ffaec6e17baf051e7005b7e9b8573226343f42d07e8c  analyse.cjs
f067dae20d3a6f203c7af266d4bbd3409423e64b0509e9483a3d913c950f266c  op-cost-counts/build.json
74403581a971a02f3bd7cdb74142f42284d88bae4a388f97361af6e929699efa  op-cost-counts/report.json
efaf6e74265be5d51aff263a6ca6a575bbde66b59f6510c24df1fe5b9a02e0f8  results.json
90be94d834d1d44dccc57b2551a091864179376858268a067370fa3924a1baae  count.cjs
d24512cf1adde3b755bf4e928292ca12015790d5e112c049c77fabae9c4cf7eb  v9.txt
84ee43136250972f2026c66a2ef5f9a701bb44f78b88b3da3e27aa94a0c646da  v10.txt
5fe0f747e1fa3fb9f26a73eb277c96155c3cc4f290ad9d6081e982e2be0e7f33  trial/gen.cjs
2b45d6dd56d5f9a26b9ab3f2b16e27c4f69ebc20c2d1e2d15fefedaab4075d12  trial/panack-vm
ea76d31166df7549b78ddc9bfef55744290b4b18f68015942cd08746030ab4d0  trial/run.cjs
db4d4a82faacebcc47af030adb38457a420058e5713fb745de1b6bbdfa29e102  trial/series/report.json
133e1602d6761a767ded735b1a587fa93556f285812f89c77bb9469419d5d079  space/build.cjs
8a8f219f968e5acc6bfaccc173eee7b0b74924054b2f2b2c2010d0b1b4da43fa  space/panack-vm
f3df9b9d14be2a05047f2be719be9df3ee32018aa2368601ea99ee2680eadb3f  space/run.cjs
b17a72308e7a1b83c1028491b79261c988149cee21f3bc96a792c1d4791e145a  space/0.txt
424e0b8f66c03fe4945fea4f7ad70711cca96fa31b44807f455ce39220dadc74  space/1.txt
0bbb93475dd899a0641de2a66543eee6416bf950ace4bbacaafb461ffa23abdd  space/4.txt
9fd0d271679c63176499d762d376fdc8a96f33a1b27060ee1b37166f09f8c628  space/16.txt
53d68dec7cb17e4abd87c13174b87e24886a5e2304c96debc6eddf847d900a73  space/64.txt
```
