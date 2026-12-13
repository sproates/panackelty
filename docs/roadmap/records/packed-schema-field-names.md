# Copying checked record field names

GI#789 and GI#263, 13 December 2026. The [call entry study](compact-call-entry.md)
suggested counting name copies. The baseline is 8d09ca71 with the compact
VM from ba9354d2.

## Construction counts

One instrumented rebuild of the frozen 8cbacad6 compiler with v10 visited
one schema owner. All the field names in each record occupied consecutive
bytes. The v9 control made no checked constructions. Both rebuilt the
reference seed byte for byte.

| Name | Constructions or visits | Bytes including terminators |
| --- | ---: | ---: |
| Record | 7,415,711 across 93 declarations | 102,661,736 |
| Field | 41,955,423 | 376,271,885 |
| Variant | 9,413,014 across 156 alternatives | 84,244,306 |

All these records had fields. Ten-field records accounted for 2,648,639
constructions. The [packed allocator](packed-named-value-storage.md)
measured each field name twice, once for allocation and once for copying.
A variant has one name and no field names, so its construction stays as it was.

The schema owner copies field names in order into a bounded text area.
A checked record selects a validated slice. Subtracting the first address
from the last and adding the final string length and terminator gives the
exact byte count. Copy that span once and apply the original offsets to
the copy. Empty records skip the span calculation. Ordinary record names
may come from separate allocations and still use individual copies.

For this rebuild the change removes 76,495,135 field length calculations
and 34,539,712 copy calls at source level. The byte count stays the same.
Each value owns its copy in the existing allocation. Schema retention,
child references, snapshot charges and bytecode stay unchanged.

## Uncached rebuilds

The first trial alternated two modes of one executable. Both used the
same temporary list of field pointers. The trial changed how the VM
measured and copied the list. Both modes passed saved typed execution.

| Compiler | Change | Wall s | CPU s | RSS MiB | Instructions bn | Cycles bn | Paired wall changes s | Paired CPU changes s |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v10 | control | 14.600 | 14.295 | 497.117 | 344.016 | 62.417 | n/a | n/a |
| v10 | candidate | 14.415 | 14.130 | 501.625 | 340.383 | 61.689 | -0.270, -0.090, -0.070, -0.520 | -0.170, -0.060, -0.120, -0.430 |

The standalone VM also removes the temporary list. It obtains fields
directly from the owner and declaration. Each binary ran first twice
per encoding, and each encoding ran first twice.

| Compiler | Change | Wall s | CPU s | RSS MiB | Instructions bn | Cycles bn | Paired wall changes s | Paired CPU changes s |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v9 | control | 13.180 | 12.920 | 501.211 | 310.907 | 55.962 | n/a | n/a |
| v9 | candidate | 13.280 | 12.990 | 494.313 | 310.972 | 56.125 | -0.150, 0.080, -0.020, 0.340 | -0.160, 0.030, -0.060, 0.340 |
| v10 | control | 14.735 | 14.345 | 498.008 | 343.972 | 62.058 | n/a | n/a |
| v10 | candidate | 14.530 | 14.255 | 497.797 | 340.119 | 61.777 | -0.240, -0.230, -0.180, 0.000 | -0.100, -0.080, -0.200, 0.040 |

Each process used the same frozen compiler sources and standard library.
All 24 timed outputs matched the reference v9 seed. No warmups, exclusions
or replacements were used. Tables give medians from macOS time -l with
CPU measured as user plus system time. The last two columns show changes
within each pair. Desktop activity was uncontrolled.

The standalone typed VM retired 3.30–4.18 billion fewer instructions in
each pair. The median paired time saving was 0.205 seconds. The v9
median rose 0.100 seconds with two faster and two slower pairs. Neither
series isolates the cost of measuring lengths alone.

## Wider comparison

The [compact layout workloads](compact-base-values.md#measurements)
ran in three rotated rounds. Cold starts with an empty compiler cache,
warm gets a full hit and edited reuses modules after one change.
Times are seconds except startup in milliseconds per launch over batches
of 50. RSS is in MiB and instructions in billions. The last two columns
give medians of paired differences. Other columns give separate medians.

| Workload | Compiler | Wall before → after | CPU before → after | RSS before → after | Instructions before → after | Paired wall change | Paired RSS change |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| uncached | v9 | 13.040 → 13.200 | 12.870 → 13.070 | 493.078 → 487.578 | 311.146 → 311.027 | 0.160 | -5.391 |
| uncached | v10 | 14.230 → 14.130 | 14.150 → 14.090 | 496.031 → 495.188 | 344.072 → 340.029 | -0.100 | -0.844 |
| cold | v9 | 15.190 → 15.140 | 15.140 → 15.020 | 510.313 → 507.781 | 363.628 → 363.622 | 0.080 | 0.109 |
| cold | v10 | 16.710 → 16.600 | 16.620 → 16.520 | 522.766 → 523.672 | 406.055 → 402.141 | -0.100 | -1.344 |
| edited | v9 | 6.080 → 6.130 | 6.050 → 6.110 | 223.969 → 226.656 | 154.262 → 154.310 | 0.070 | 2.688 |
| edited | v10 | 7.090 → 7.060 | 7.040 → 7.030 | 225.156 → 224.359 | 180.007 → 178.424 | 0.010 | -0.563 |
| warm | v9 | 0.040 → 0.040 | 0.040 → 0.040 | 59.859 → 59.844 | 0.686 → 0.687 | 0.000 | -0.016 |
| warm | v10 | 0.050 → 0.050 | 0.040 → 0.040 | 56.828 → 56.922 | 0.772 → 0.772 | 0.000 | 0.094 |
| arrays | v9 | 0.510 → 0.530 | 0.500 → 0.520 | 22.859 → 25.047 | 14.217 → 14.260 | 0.010 | 2.188 |
| arrays | v10 | 0.630 → 0.650 | 0.620 → 0.630 | 22.859 → 23.844 | 17.901 → 17.776 | 0.000 | 0.000 |
| retention | v9 | 1.480 → 1.510 | 1.480 → 1.500 | 50.625 → 50.578 | 38.557 → 38.963 | 0.030 | -0.047 |
| retention | v10 | 1.680 → 1.730 | 1.670 → 1.720 | 58.672 → 58.672 | 45.912 → 46.330 | 0.030 | -0.016 |
| startup | v9 | 2.424 → 2.361 | n/a | n/a | n/a | 0.062 | n/a |
| startup | v10 | 2.511 → 2.414 | n/a | n/a | n/a | -0.097 | n/a |

All 48 compiler outputs matched their original or edited reference.
Cache traces, 12 saved workload transcripts and 600 startup launches
also passed.

## Decision

**Keep the existing allocator.** The wider comparison showed a paired
median saving of 0.10 seconds for typed uncached and cold builds.
Edited typed builds were slower in two of three pairs. The default v9
compiler took longer in eight of nine uncached, cold and edited pairs.
A change in executable layout could contribute to those differences.
The shared allocator also gained extra branches. These short series
cannot distinguish the two effects. There is no convincing benefit
across both encodings.

The candidate passed focused schema, snapshot and saved typed execution
checks. A temporary test changed each copied name in an interior slice
including a multibyte name and checked the original and a second record.
The candidate and test were removed. The sanitizer build was stopped
before completion and full validation was never started. The restored
VM matched the baseline byte for byte and passed schema, allocation
failure, snapshot and saved typed execution checks.

The [profile](compact-schema-reads.md#current-profile) measured about
14 billion extra instructions in typed record construction. Ordinary
records also copy names, so improving that shared work tells us little
about the source of the gap. The [earlier breakdown](typed-compiler-cycle-profile.md)
already separates field resolution and checking. The compact VM profile
also found 7.64–7.92 billion extra instructions in returns. Measure
result validation and frame cleanup separately next, keeping the
ordinary allocator fixed. Performance acceptance remains open.

There is no website impact. This investigation changes no shipped behaviour.

The [typed return measurements](typed-return-cost.md) cover the next step.

## Local evidence

SHA-256 digests identify the local files under `/tmp/packed-name-trial`.

```text
1d2d193c7f90c75f121d109dae83e2dfdbe666ed45cecb4a09be24cf91a0a740  baseline
fa832ec9a2300991c9b18be050a29d0d2d7ec87060da8b2f78247570e2958e13  count.cjs
69490f70f47c4eaba1f816954ebcddb12b0e26566904497b8e972f1b9ed42a51  v9.txt
1fe886470c8f90463de1c546b5a2d29d9091a6ac52a076202afc1518e5ba2d6c  v10.txt
c5c04ba6179f2324eba1fadac1408bd47e282a63c47c920e25f2c53c8987d216  gen.cjs
4843259e42a918859d1ef16abf041921186e0dff5571f23fea9cec5e455c6413  trial/panack-vm
5b4671de9478561b97133240acc584eea2c41cbe354586ecc233d23e9235ef1a  trial/run.cjs
29baedfc7d00ea647fddba9b93d901f9cd065283b39fd4d5513d0ab5f2f9df4a  trial/series/report.json
254d1941ebfa7686e3477b1329811e848a78d1bd8879b86d7793ffa2f79779b7  candidate.patch
407171e8a8138ca58d4c9ecbded9dd184600aa4d12df88c5a500dbe073d23ac5  product/candidate
c1a1a5e411e892df8c9acffc145092d47e0f70eab4556c4921b922019788bc89  product/run.cjs
2d576209553ad74bf340a473293b05d8e78eac5ef6c4b3849a5df85cb1b71342  product/series/report.json
21bba9255a80d4b545ff854d8d7291832e9cd5a981767221c66a818c4b48a139  wider/run.cjs
d873b5332bb358819363a6a0d4bf0affb868e19ffc54b3bef079fcd04e487a73  wider/series/report.json
```
