# Reading schema handles on compact values

GI#789 and GI#263, 13 December 2026. The baseline is the
[compact VM](compact-base-values.md) at ba9354d2. We kept that VM.
Neither change gave a convincing elapsed-time gain while protecting
ordinary execution. Performance acceptance and integration remain open.

## Where the handle is read

A separate diagnostic build counted evaluations of `value_schema` at
each C call site. The typed compiler evaluated it 330,727,025 times
during an uncached rebuild. These counts describe the source. In the
optimised arm64 binary, for example, `same_nominal` loads each schema
pointer once even though the source mentions each twice. Neither
the counts nor the experiment isolate the latency of a pointer load.

| Observation per compiler rebuild | v9 | v10 |
| --- | ---: | ---: |
| Record field reads | 123,268,786 | 123,268,786 |
| Field name comparisons | 202,924,462 | 202,924,462 |
| Schema reads at field access | 0 | 123,268,786 |
| Schema reads at the general variant matcher | 0 | 40,636,890 |
| Schema reads at its non-generic caller | 0 | 34,436,163 |
| Handle comparisons with identical pointers | 0 | 50,854,202 |
| Handle comparisons with distinct pointers | 0 | 160,075 |

Field selection did the same name search in both encodings. The typed
path additionally checked that the record carried a schema. We kept
that check. Ordinary execution evaluated the accessor 833,924 times
in the array summary check. Every one saw a base value.

## Two experiments

* **arm** passed the proof of an exact live handle match into the
  variant matcher. The existing binary branches to a second function
  which reloads the flag and handle. This trial kept the kind, enum
  and arm bounds checks and the fallback for other cases.
* **stamp** compared handles at four runtime validation sites before
  using the traversal workspace. Identical pointers still consumed one
  comparison and respected the exact work limit. Different pointers
  still used the full comparison. The [earlier trial](type-identity-and-live-leaves.md)
  changed the general comparison routine.
* **both** applied both edits to the same schema object.

The control and all three candidates passed the native schema tests.
Each ran four uncached rebuilds with each compiler encoding. Each VM
occupied each position once per encoding and the first encoding alternated.
We used the same executable and output paths, fresh processes and frozen
8cbacad6 inputs. All 32 outputs matched the reference v9 compiler byte
for byte. No timings were replaced or excluded. Desktop activity was
uncontrolled. The binaries differed in code layout as well as logic.

| Compiler | Change | Wall s | CPU s | RSS MiB | Instructions bn | Cycles bn | Paired wall changes s | Paired CPU changes s |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v9 | control | 13.345 | 12.985 | 492.586 | 311.001 | 56.266 | n/a | n/a |
| v9 | arm | 13.340 | 12.990 | 493.227 | 311.530 | 56.371 | -0.770, 0.050, -0.110, 0.280 | -0.790, 0.080, 0.020, 0.160 |
| v9 | stamp | 13.505 | 13.180 | 497.547 | 310.733 | 57.166 | -0.510, 0.100, 0.260, 0.350 | -0.570, 0.150, 0.300, 0.260 |
| v9 | both | 13.490 | 13.165 | 500.852 | 310.930 | 56.963 | -0.760, 0.170, 0.390, 0.320 | -0.760, 0.220, 0.410, 0.200 |
| v10 | control | 14.695 | 14.315 | 496.563 | 344.319 | 62.295 | n/a | n/a |
| v10 | arm | 14.750 | 14.485 | 503.859 | 343.736 | 62.533 | -0.170, 0.040, 0.240, 0.070 | -0.120, 0.060, 0.210, 0.140 |
| v10 | stamp | 14.620 | 14.260 | 503.320 | 342.688 | 61.938 | -0.050, -0.220, 0.050, 0.020 | -0.010, -0.290, -0.040, 0.070 |
| v10 | both | 14.635 | 14.310 | 498.188 | 342.129 | 61.960 | -0.170, -0.020, 0.230, -0.120 | -0.230, -0.070, 0.100, -0.100 |

Times, RSS, instructions and cycles are medians. The final two columns
give candidate minus control in each round. The combined change retired
2.08–2.34 billion fewer instructions on v10. It saved a median paired
0.07 seconds on v10 and added 0.245 seconds on v9. The stamp trial alone
added 0.18 seconds on v9 at the paired median. The arm change alone was
slower in three of four typed pairs. The control paths and desktop noise
limit attribution of small differences. We have no basis for assuming
that the instruction reduction will translate to a consistent speedup.

## Current profile

We repeated the [opcode sampling method](typed-compiler-cycle-profile.md)
on the unmodified compact implementation with separate diagnostic
instrumentation. All four builds matched the reference bytes and the
earlier opcode counts. The main cutoffs excluded 6,248, 6,267, 5,955
and 7,480 intervals out of 569,358, 649,775, 648,241 and 567,723 samples
respectively, including empty intervals.

These are sampled v10 minus v9 differences in billions for two pairs.
Only the first numeric column reports instructions. The remaining columns
estimate cycles using both adjacent control intervals, either one alone,
double the cutoffs or every sample. These are selected operations and
include all the work inside each operation.

| Operation | Instructions | Cycles | Before only | After only | Wider cutoffs | All samples |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Direct call | 18.15/18.38 | 3.38/3.41 | 3.59/3.68 | 3.17/3.13 | 3.26/3.22 | 3.28/3.26 |
| Load | 0.02/0.07 | 4.37/0.74 | 5.74/1.58 | 3.01/-0.10 | 4.01/1.48 | 2.93/1.54 |
| Record construction | 14.26/14.25 | 2.30/2.38 | 2.42/2.56 | 2.19/2.19 | 2.33/2.33 | 2.34/2.36 |
| Return | 7.64/7.92 | 2.13/1.89 | 2.48/2.23 | 1.79/1.55 | 2.08/1.25 | 2.81/1.30 |
| Field access | -0.43/-0.41 | 0.37/1.98 | -0.20/2.92 | 0.93/1.05 | 0.05/1.58 | 1.01/1.63 |
| Variant match | 1.50/1.34 | 0.27/0.26 | 0.73/0.40 | -0.20/0.12 | 0.37/-0.34 | 0.67/-0.22 |

Direct calls and record construction had the largest repeatable
increases across both metrics. The field and load estimates varied
substantially. Direct calls include entering the function and exclude
its body and return. The [earlier breakdown](typed-compiler-cycle-profile.md)
identified call creation as the largest component of entry.

Measure signature resolution and ownership separately next. In
particular, a newly obtained call passes through a frame retain and
an immediate caller release. Distinguish new calls from already live
ones and borrowed closure environments. Check saturation, allocation
failure and suspended cleanup before changing the handover. The
[storage reuse trial](typed-call-storage-trial.md) already explored
recycling allocation blocks.

## Follow-up

The [call entry comparison](compact-call-entry.md) tested reference transfer
and argument checks separately and together. The existing VM remains.

## Local evidence

SHA-256 digests identify the diagnostic files under `/tmp/schema-reads`.
Only the measurements and decision are in the repository.

```text
d8cced8b2fc5a9917adb675468ccae5dd6c2821cb4ac66bad3e6d851c0dae1cb  count.cjs
bfc686f8d8e2c2d02d3aa4bbf919cfd1896e9441b6ef6b143aba50e3a52f28e8  count-run.cjs
858290e4f61b210528bd1c39a3ba14777fd2781f979c51d06b8a79e2ca973bd5  sites.json
7c5f1b9c28b07d951331b3e057873f0c87b26315b7b508d039199234ccb7a4b7  v9.txt
7d224fd98a01ec0fbf33252260a7f1a09bbeac81d47cc50ba688d75ec947d093  v10.txt
1d2d193c7f90c75f121d109dae83e2dfdbe666ed45cecb4a09be24cf91a0a740  baseline
29a032338d8120bed86db92c385783e96df085daefa00e72645cd56d9beb53bb  arm.c
29db8746fe381e6aa6cecb14c8bb02b95eb1cf8fe93581554ebad713eb754204  stamp.c
b7a1d03a2f9178554c1b595ac607d9ff7e41d1691ff90a2795493b9f3c38e279  both.c
776b1227240fadaf1df12bb888502c0e272067193201985c09cbb102581969d6  run.cjs
a4288e8026c9567623ec7d0b1f4b4aa07dd5dc4ac44e1a29c93519abd5901b7c  series/report.json
19d8e97aad0107268bd6d893d68df8ef7edc29cefecea9af3043fdad64bfcca4  summary.cjs
acc31e5a89fce5fbc8411a94d5dd331256ca1921e7e2b27e4f8a13aec4a3e38a  probe.patch
040c1b07d02b1faff67a83b10fcc9f1ff2e9276c08cca0dcc5becc2208748616  cost.cjs
4566480a83a182a48850996a4660d41a8e2b0fd2cab45c3e6608fc17b2b26291  op-cost-counts/build.json
a8f37068beb45935a960ad53d43a1064721049bb2126942c9a6a707df1e9427e  op-cost-counts/report.json
c7ab864926220bc1ff4093161cc56a0919c29ddf5eeb04e4ef5567f751897b22  analyse.cjs
028c6de1231212ea2f7c880d184e49aa69dded08752881c745470bcdbdbabad2  cost.json
```
