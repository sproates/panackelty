# Packed storage for named values

12 December 2026 · GI#789 and GI#263 · Follow-up to
[empty-array member specialisation](empty-array-member-specialisation.md).

Before this change, record and variant construction made separate allocations for the
value header, pointer arrays, name and each field name. This trial keeps the same
owned copies and retained children but packs their storage together. The selected
candidate uses one allocation, without increasing Value size or borrowing text
from a program/schema owner. Full product validation and fresh final-executable
measurements pass. The final section records the retained result; performance
acceptance remains open.

## Evidence for the target

Four predeclared interior profiles of validated f7ecd03b alternate ordinary-v9 and
typed-v10 execution against the frozen compiler source. Every sampled process
survives its requested two-second delay and five-second window; all four outputs
match the reference. Allocation/free stacks remain prominent, and named_value
appears under record/variant construction. These are diagnostic wall-clock
windows, not equal-work intervals, whole-program cost attribution or benchmarks.
Two preparation failures (a duplicate JavaScript identifier and an unsorted
manifest comparison) were corrected before any profile execution; logs remain.

A separate instrumented value object runs v10/v9/v10. The typed counters repeat
exactly and all compiler outputs match. Counts are successful-workload constructor
requests, not measured savings or elapsed-time predictions:

| Encoding | Records | Record fields | Copied record text bytes | Variants | Variant payloads | Empty variants |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| v9 | 7,415,711 | 41,955,423 | 548,135,055 | 9,413,014 | 6,303,893 | 4,147,011 |
| v10 | 7,415,893 | 41,955,787 | 478,937,807 | 9,413,560 | 6,304,257 | 4,147,193 |

No named_value closure requests occur in these compiler runs. Ordinary callable
construction still has its own path. Original record construction requests four
allocations plus one per field; variants request three, including the zero-sized
payload-array request. The one-allocation candidate removes those intermediate
requests; there is no global cache, free list or retained allocation pool.

## Ownership and resource rules

The layout checks pointer-count multiplication, alignment padding, string-size
addition and the final header addition before allocation. Child references are
acquired only after allocation succeeds. Names remain independent copies,
including UTF-8 field names. The packed flag fits tag padding: Value remains
80 bytes and all previous member offsets remain unchanged on this macOS arm64
build. An initial prototype placed the flag before existing flags; the ABI check
rejected it before runtime tests or timing. The corrected prototype places it in
unused padding and passes the check.

Packed destruction releases each child and lets the existing iterative drain
free the enclosing allocation once. Separate closure storage retains its existing
cleanup. Typed schema stamps, snapshot reservations, logical snapshot charges,
work limits and bytecode/public contracts are unchanged. No compiler seed,
encoding default, installed tool, website or release changes.

Normal and ASan/UBSan native suites pass for both candidates. Sanitizers disable
leak detection; explicit ownership/live-allocation checks remain. The selected
prototype also passes existing typed/untyped constructor allocation sweeps.
Permanent tests cover independent names, repeated children, nested lifetime,
empty records/variants, ordinary closures, impossible counts, exactly one
allocation and unchanged references/live allocations on failure. Final product
self-review makes the named union initialisation explicit and consolidates
cleanup. The rebuilt product differs from the mixed-object prototype, so final
performance is measured afresh after canonical validation.

The first canonical run stopped after 631 seconds at a console-read fault-test
assertion requiring more than eight allocation sites. Packing legitimately
reduces that count. The corrected test requires an injected failure at every
actual allocation, then one successful run beyond that count, preserving byte
recovery, descriptor and live-allocation assertions. The complete native fault
suite subsequently passes 6,470 injected failures. The failed full log is retained
at /tmp/panack-named-full-first.log; the corrected canonical run passes.

## Prototype measurements

All runs retain exact compiler outputs or saved-workload transcripts. Timing is
separate from profiling, builds and tests. Inputs are pinned; no observations are
replaced, excluded or pooled across series. Desktop activity is uncontrolled,
filesystem pages may be warm, and these few repetitions are descriptive rather
than confidence bounds. RSS is process high-water memory, not logical live bytes.
Tables give median (minimum–maximum), seconds, MiB and billions of instructions.

The first series contains four alternating-order before/two-allocation pairs per
encoding, 16 cells. Format order also alternates. The packed arm owns its header
and combined payload in two allocations:

| Workload/arm | Wall s | CPU s | RSS MiB | Instructions bn |
| --- | ---: | ---: | ---: | ---: |
| v9/before | 14.915 (14.670–15.060) | 14.870 (14.560–14.960) | 589.352 (583.750–592.172) | 344.740 (344.484–345.417) |
| v9/trial | 13.920 (13.760–14.080) | 13.775 (13.610–14.040) | 565.641 (564.375–566.203) | 325.544 (325.275–325.681) |
| v10/before | 18.090 (17.900–18.390) | 18.020 (17.860–18.340) | 562.867 (559.281–564.141) | 410.211 (410.103–410.339) |
| v10/trial | 16.950 (16.760–17.130) | 16.895 (16.670–17.090) | 546.531 (530.906–549.875) | 389.132 (388.830–389.417) |

The second series compares baseline, two allocations (packed) and one allocation
(single) in three position-balanced rotations per encoding, 18 cells. The single
arm has lower wall/CPU medians, but uses roughly 6–7 MiB more peak memory than the
two-allocation arm at the median. Both candidates improve baseline medians.
Memory is not uniformly lower in every individual pair, and this trade-off is
retained explicitly rather than calling the candidates equivalent.

| Workload/arm | Wall s | CPU s | RSS MiB | Instructions bn |
| --- | ---: | ---: | ---: | ---: |
| v9/before | 14.760 (14.540–14.810) | 14.720 (14.490–14.770) | 592.703 (590.938–593.563) | 344.739 (344.568–344.895) |
| v9/packed | 13.750 (13.610–13.810) | 13.720 (13.530–13.750) | 564.688 (561.031–564.984) | 325.390 (325.294–325.496) |
| v9/single | 13.470 (13.370–13.730) | 13.360 (13.340–13.410) | 571.359 (556.141–572.891) | 318.768 (318.323–318.833) |
| v10/before | 18.050 (17.750–18.170) | 17.930 (17.710–18.090) | 561.453 (544.531–567.422) | 410.432 (410.145–410.441) |
| v10/packed | 16.910 (16.760–17.020) | 16.860 (16.700–16.960) | 548.891 (546.438–551.516) | 388.882 (388.657–389.309) |
| v10/single | 16.770 (16.560–16.770) | 16.670 (16.530–16.720) | 555.453 (543.984–561.484) | 382.534 (382.524–383.572) |

Saved tree (10 repetitions) and array (50 repetitions) controls use the original
artifacts and transcripts. Three position-balanced rounds per encoding/workload
produce 36 cells:

| Workload/arm | Wall s | CPU s | RSS MiB | Instructions bn |
| --- | ---: | ---: | ---: | ---: |
| v9/retention/before | 1.650 (1.640–1.710) | 1.640 (1.630–1.700) | 62.594 (62.578–62.594) | 42.469 (42.463–42.538) |
| v9/retention/packed | 1.550 (1.520–1.610) | 1.550 (1.510–1.600) | 58.656 (58.625–58.672) | 40.730 (40.725–40.750) |
| v9/retention/single | 1.510 (1.500–1.600) | 1.490 (1.490–1.560) | 58.578 (58.547–58.578) | 38.733 (38.498–38.871) |
| v9/arrays/before | 0.680 (0.670–0.700) | 0.670 (0.660–0.700) | 27.359 (25.984–31.469) | 19.295 (19.293–19.310) |
| v9/arrays/packed | 0.560 (0.550–0.560) | 0.550 (0.540–0.550) | 25.000 (24.859–25.016) | 15.623 (15.622–15.625) |
| v9/arrays/single | 0.520 (0.520–0.560) | 0.520 (0.510–0.550) | 25.031 (25.016–26.063) | 14.187 (14.185–14.189) |
| v10/retention/before | 2.020 (1.990–2.050) | 2.010 (1.980–2.030) | 62.641 (62.625–62.641) | 54.091 (54.091–54.266) |
| v10/retention/packed | 1.970 (1.930–2.010) | 1.950 (1.920–1.990) | 58.719 (58.688–58.766) | 52.292 (52.278–52.310) |
| v10/retention/single | 1.900 (1.870–1.970) | 1.890 (1.860–1.920) | 58.656 (58.656–58.719) | 50.240 (50.046–50.260) |
| v10/arrays/before | 0.850 (0.850–0.860) | 0.840 (0.840–0.850) | 26.078 (26.078–27.422) | 23.948 (23.934–23.952) |
| v10/arrays/packed | 0.730 (0.710–0.750) | 0.710 (0.710–0.740) | 23.906 (23.859–24.000) | 20.269 (20.262–20.271) |
| v10/arrays/single | 0.700 (0.680–0.720) | 0.690 (0.680–0.710) | 24.000 (23.984–24.984) | 18.856 (18.856–18.859) |

The one-allocation arm improves tree wall medians 8.48%/5.94% and array medians
23.53%/17.65% for v9/v10. It is selected for final validation and fresh product
measurements. The two-allocation alternative remains evidence for a lower-memory
option on compiler builds. Neither prototype settles concurrency performance:
these common VM improvements make both v9 and v10 faster, rather than removing
the typed-validation premium. No worker throughput claim is inferred here.

## Final product result

Full canonical make check passes in 1050 seconds.
unit 664s, bootstrap 98s, functional 273s, release-smoke 11s, quick-start 2s.
The historical timing warning remains; this is not validation-time acceptance.
The final product also passes a complete, consistently rebuilt ASan/UBSan native
module suite (leak detection disabled, explicit ownership checks retained).
Product VM SHA-256: d7092936b16217d0e54f824166ed87e058d13b49b5b2286e839e5c2c87d411b6.
Full log: /tmp/panack-named-full.log, SHA-256 88e79161c1a2286255d8b44c2af8875cc71a74c33873bb38db98d362e7d91cc7.

The final rebuilt executable is measured separately against preserved f7ecd03b,
after validation stops. Four alternating-order pairs per encoding produce 16
compiler cells; all outputs equal the unchanged v9 seed. The same fixed saved
artifacts/transcripts have three alternating pairs each, 24 further cells. No
warmups, replacements, exclusions or pooling with prototype results.

Ordinary-v9 compiler wall/CPU medians improve 8.22%/7.59%; typed-v10 improves 7.41%/7.35%. Peak RSS medians change -3.32% for v9 and -0.30% for v10. Typed compilation still takes 22.94% longer than current v9 in this series.

| Encoding/workload/arm | Wall s | CPU s | RSS MiB | Instructions bn |
| --- | ---: | ---: | ---: | ---: |
| v9/before | 14.840 (14.700–15.040) | 14.695 (14.610–14.860) | 593.539 (593.172–596.484) | 344.741 (344.470–344.773) |
| v9/trial | 13.620 (13.570–13.650) | 13.580 (13.450–13.600) | 573.820 (556.047–575.203) | 318.383 (318.362–318.572) |
| v10/before | 18.085 (18.060–18.210) | 18.025 (18.010–18.150) | 564.148 (560.172–565.281) | 410.269 (410.089–410.327) |
| v10/trial | 16.745 (16.400–16.840) | 16.700 (16.350–16.800) | 562.438 (561.594–565.500) | 382.506 (381.816–383.027) |

| Encoding/workload/arm | Wall s | CPU s | RSS MiB | Instructions bn |
| --- | ---: | ---: | ---: | ---: |
| v9/retention/before | 1.650 (1.630–1.730) | 1.640 (1.620–1.710) | 62.594 (62.578–62.609) | 42.479 (42.464–42.547) |
| v9/retention/trial | 1.510 (1.510–1.530) | 1.500 (1.490–1.520) | 58.547 (58.547–58.578) | 38.519 (38.517–38.697) |
| v9/arrays/before | 0.710 (0.690–0.710) | 0.690 (0.680–0.700) | 29.359 (26.125–32.500) | 19.283 (19.276–19.313) |
| v9/arrays/trial | 0.540 (0.540–0.560) | 0.530 (0.530–0.550) | 27.875 (25.078–29.094) | 14.188 (14.182–14.192) |
| v10/retention/before | 2.020 (1.970–2.050) | 2.010 (1.960–2.040) | 62.672 (62.609–62.688) | 54.084 (54.026–54.205) |
| v10/retention/trial | 1.870 (1.850–1.870) | 1.860 (1.850–1.860) | 58.672 (58.641–58.672) | 50.066 (50.054–50.235) |
| v10/arrays/before | 0.840 (0.840–0.840) | 0.830 (0.830–0.840) | 26.078 (26.047–26.078) | 23.947 (23.945–23.949) |
| v10/arrays/trial | 0.720 (0.700–0.720) | 0.700 (0.690–0.710) | 23.922 (23.891–23.922) | 18.858 (18.856–18.870) |

Retain the one-allocation implementation on the development branch. The
two-allocation prototype remains a lower-memory alternative in the earlier
compiler comparison; the final product result does not erase that trade-off.
These are common-runtime gains, not elimination of the typed premium or a worker
throughput measurement. The provisional programme estimate remains 87% with
unchanged weights. Performance acceptance, integration and default-v10 promotion
remain open. Reprofile the updated runtime before selecting the next typed-cost
experiment. No hosted CI or merge is included.

## Retained evidence

Baseline product: f7ecd03b78ee6c5fd5bede16a718b8cd638dc7e7. Its executable is
preserved at /tmp/panack-named-baseline-vm, SHA-256
150f0ae06ad958624d05329f32f7e7978b3fc59ea7104c58cf6396b23b175454.
Local diagnostics are evidence, not product dependencies.

| Artifact | SHA-256 |
| --- | --- |
| /tmp/panack-empty-array-interior-sample.cjs | 341ce2a29582eaa808a710754750a8534ed8e9cb0fb98a7ed204028214b20e74 |
| /private/tmp/panack-empty-array-interior-samples/report.json | 5a83915fcd31eb4a1576b3a6c9320bc2780b8961d622318dcb1c197995827c66 |
| /tmp/panack-empty-array-interior-sample-analysis.json | 94f5c636f0a852f3a1db042cf0dac95fb11eff965e8111284e0e98e416c081c4 |
| /tmp/panack-named-census.cjs | 7d61385152cde95a7a1d4f962657ab009718c241b156af0f7210b4ccd25f37c5 |
| /private/tmp/panack-named-census/report.json | e0a2b6da8db54e4df13a34ce021e9f02e05285bccfa045b7bbca072d78f920f0 |
| /tmp/panack-packed-names-build-v2.cjs | f7b483d422bbb0ca878841df0f8dbc7ae7ca74b3fe4c68f619b837c3c67ab850 |
| /tmp/panack-packed-names-single-build.cjs | e467992b40c1ff198d56bb475fc53566b66550812b772a4e547506ccdf9c3e45 |
| /private/tmp/panack-packed-names-trial-v2/pairs/report.json | 33c64127588f589f6dbb3ce098d65a850ea08910bb000c50f84eb4d33f9f1c1a |
| /private/tmp/panack-packed-names-single-trial/three-arm-pairs/report.json | 88b8da4c9e2acb871d7a0660d70952f4340be7bcfd87aa72b12ad399ff18a366 |
| /private/tmp/panack-named-saved-controls/report.json | 27af308b3254245c027f38614adc36c115ded960158d67705901efef89b310d9 |
| /tmp/panack-named-product-equivalence.json | 86d877ceb9bc6e88477ffead5155b711fa0e03160b0e653c09c2ff1c0e7a2601 |
| /tmp/panack-named-full-first.log | 46ee43c4f4df52714f24a2fde1b9d93413d4f670f8f3b46a92b64708d8a94ed3 |
| /tmp/panack-named-full.log | 88e79161c1a2286255d8b44c2af8875cc71a74c33873bb38db98d362e7d91cc7 |
| /private/tmp/panack-named-final/build.json | bf0911947b116a50ff3694e6234b62dfc16e6395152ce7db21afb4de86798489 |
| /private/tmp/panack-named-final/pairs/report.json | 18f6fb5b37e01164dcd3a75700fa3a3b9c51375cd584b4bb19d73e435ef184ac |
| /private/tmp/panack-named-final/saved-pairs/report.json | e425901d174acbd118ac7ddca9101537f5d36835d9aa84d1e19339e119f41fa4 |
| /tmp/panack-named-product-sanitize.log | 1b6e5b6ee112597d2d660e620be92e41fe7f0c6c0c9d91ff409b07ea37b31560 |
